#include "../../core/models/ModelManager.h"
#include "../../core/runtime/RuntimeManager.h"
#include "../../core/chat/ChatStore.h"
#include "../../core/chat/ChatSession.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDataStream>
#include <QDebug>
#include <QSettings>
#include <functional>
#include <stdexcept>
#include <cstdlib>
#ifdef Q_OS_LINUX
#include <signal.h>
#include <errno.h>
#endif

namespace {
class LowMemoryRuntime : public LlamaRuntimeManager
{
public:
    using LlamaRuntimeManager::LlamaRuntimeManager;
protected:
    ModelMemory::Snapshot memorySnapshot() const override {
        ModelMemory::Snapshot memory;
        memory.total = qint64(4) * 1024 * 1024 * 1024;
        memory.available = 128 * 1024 * 1024;
        return memory;
    }
};

void check(bool value, const char *expression, int line)
{
    if (!value) throw std::runtime_error(QString("line %1: %2").arg(line).arg(expression).toStdString());
}
#define CHECK(expression) check(bool(expression), #expression, __LINE__)
void wait(const std::function<bool()> &condition, int timeout = 15000)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < timeout) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    CHECK(condition());
}
QByteArray fixture()
{
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("GGUF", 4);
    stream << quint32(3) << quint64(1) << quint64(0);
    bytes.append(QByteArray(4096, 'x'));
    return bytes;
}
QString import(ModelManager &manager, const QString &path)
{
    CHECK(manager.importFile(QUrl::fromLocalFile(path)));
    wait([&]() { return !manager.importing(); });
    CHECK(manager.models().size() == 1);
    return manager.models().first().toMap().value("id").toString();
}
QVariantMap chat(const ChatSession &session, const QString &id)
{
    for (const QVariant &entry : session.snapshot().value("chats").toList())
        if (entry.toMap().value("id").toString() == id) return entry.toMap();
    return QVariantMap();
}

int fakeServer(QCoreApplication &application)
{
    const QStringList args = application.arguments();
    if (args.value(args.indexOf("-m") + 1).endsWith("crash.gguf")) {
        QTimer::singleShot(50, &application, [&application]() { application.exit(9); });
        return application.exec();
    }
    QTcpServer server;
    if (!server.listen(QHostAddress::LocalHost, args.value(args.indexOf("--port") + 1).toUShort())) return 2;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&]() {
        QTcpSocket *socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [socket]() {
            QByteArray bytes = socket->property("request").toByteArray() + socket->readAll();
            socket->setProperty("request", bytes);
            const int end = bytes.indexOf("\r\n\r\n");
            if (end < 0 || socket->property("answered").toBool()) return;
            int length = 0;
            for (const QByteArray &line : bytes.left(end).split('\n'))
                if (line.toLower().startsWith("content-length:")) length = line.mid(15).trimmed().toInt();
            if (bytes.size() < end + 4 + length) return;
            socket->setProperty("answered", true);
            const QByteArray path = bytes.left(bytes.indexOf("\r\n")).split(' ').value(1);
            if (bytes.contains("Authorization: Bearer fail")) {
                socket->write("HTTP/1.1 500 Error\r\nContent-Length: 2\r\nConnection: close\r\n\r\n{}");
                socket->disconnectFromHost();
                return;
            }
            QJsonObject result;
            if (path == "/health") result.insert("status", "ok");
            else if (path == "/props") {
                result.insert("default_generation_settings", QJsonObject{{"n_ctx", 2048}});
                result.insert("chat_template", "test-template");
            } else if (path == "/apply-template") {
                const QJsonObject request = QJsonDocument::fromJson(bytes.mid(end + 4)).object();
                QString prompt;
                for (const QJsonValue &value : request.value("messages").toArray())
                    prompt += value.toObject().value("content").toString();
                result.insert("prompt", prompt);
            } else if (path == "/tokenize") {
                const QString prompt = QJsonDocument::fromJson(bytes.mid(end + 4)).object().value("content").toString();
                QJsonArray tokens;
                for (int i = 0; i < prompt.size() / 4 + 1; ++i) tokens.append(i);
                result.insert("tokens", tokens);
            } else if (path == "/completion") {
                socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nConnection: close\r\n\r\n");
                const QByteArray stream = "data: {\"content\":\"" + QString::fromUtf8("Привет 🌌").toUtf8()
                        + "\",\"stop\":false}\r\n\r\ndata: {\"content\":\"\",\"stop\":true}\n\n";
                for (int i = 0; i < stream.size(); i += 3) {
                    const QByteArray chunk = stream.mid(i, 3);
                    QTimer::singleShot(i * 3, socket, [socket, chunk]() { socket->write(chunk); });
                }
                QTimer::singleShot(stream.size() * 3 + 30, socket, [socket]() { socket->disconnectFromHost(); });
                return;
            } else {
                socket->write("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                socket->disconnectFromHost();
                return;
            }
            const QByteArray response = QJsonDocument(result).toJson(QJsonDocument::Compact);
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: "
                          + QByteArray::number(response.size()) + "\r\nConnection: close\r\n\r\n" + response);
            socket->disconnectFromHost();
        });
    });
    return application.exec();
}

void storage()
{
    QTemporaryDir directory;
    QString first, second;
    {
        ChatStore store(directory.path() + "/chats.sqlite");
        CHECK(store.ready());
        first = store.create("model-a"); second = store.create("model-b");
        CHECK(!first.isEmpty() && !second.isEmpty());
        CHECK(store.saveDraft(second, "draft ' ; DROP TABLE chats;"));
        const QString reply = store.beginReply(first, "Привет");
        CHECK(!reply.isEmpty());
        CHECK(store.updateReply(reply, "часть", "cancelled"));
        CHECK(store.context(first).isEmpty());
        const QString next = store.beginReply(first, "Ещё вопрос");
        CHECK(store.context(first).size() == 1);
        CHECK(store.updateReply(next, "ответ", "complete"));
        CHECK(store.context(first).size() == 2);
        CHECK(store.beginReply(first, "прервано").size() > 0);
    }
    {
        ChatStore store(directory.path() + "/chats.sqlite");
        CHECK(store.ready() && store.chats().size() == 2);
        CHECK(store.chat(second).value("draft").toString().contains("DROP TABLE"));
        CHECK(store.chat(first).value("messages").toList().last().toMap().value("status") == "failed");
        CHECK(store.context(first).size() == 2);
        CHECK(store.removeModel("model-a"));
        CHECK(store.chats().size() == 1 && store.chat(second).value("modelId") == "model-b");
    }
}

void session(const QString &binary, const QString &modelPath, bool real)
{
    QTemporaryDir directory;
    ModelManager models(directory.path() + "/models");
    const QString id = import(models, modelPath);
    LlamaRuntimeManager runtime(binary);
    ChatStore store(directory.path() + "/chats.sqlite");
    ChatSession hub(&models, &runtime, &store);
    const QString first = hub.createChat(id), second = hub.createChat(id);
    CHECK(!first.isEmpty() && !second.isEmpty());
    const QString defaultPrompt = hub.systemPrompt();
    CHECK(!defaultPrompt.trimmed().isEmpty());
    CHECK(hub.saveSystemPrompt(QStringLiteral("Отвечай одной короткой фразой.")));
    const QVariantList context = hub.contextMessages(first);
    CHECK(context.size() == 1);
    CHECK(context.first().toMap().value("role") == "system");
    CHECK(context.first().toMap().value("content") == "Отвечай одной короткой фразой.");
    CHECK(hub.saveSystemPrompt(defaultPrompt));
    LlamaRuntimeManager restoredRuntime(binary);
    ChatSession restored(&models, &restoredRuntime, &store);
    CHECK(restored.systemPrompt() == defaultPrompt);
    CHECK(hub.sendMessage(first, "Once upon a time"));
    CHECK(!hub.sendMessage(first, "second parallel request"));
    wait([&]() { return hub.generatingChatId().isEmpty(); }, real ? 150000 : 15000);
    const QVariantList messages = chat(hub, first).value("messages").toList();
    if (messages.last().toMap().value("status") != "complete") qCritical() << hub.errorText();
    CHECK(messages.size() == 2 && messages.last().toMap().value("status") == "complete");
    CHECK(!messages.last().toMap().value("text").toString().isEmpty());
    if (!real) CHECK(messages.last().toMap().value("text").toString() == QString::fromUtf8("Привет 🌌"));
    CHECK(hub.activeModelId() == id);
    CHECK(chat(hub, second).value("messages").toList().isEmpty());
    CHECK(!hub.removeModel(id));
    CHECK(hub.sendMessage(first, "Please continue"));
    wait([&]() { return hub.generatingChatId().isEmpty(); }, real ? 150000 : 15000);
    const QVariantMap followup = chat(hub, first).value("messages").toList().last().toMap();
    if (followup.value("status") != "complete") qCritical() << "followup:" << hub.errorText();
    CHECK(followup.value("status") == "complete");
    CHECK(hub.sendMessage(second, "Once upon a time"));
    if (!real) {
        bool cancelled = false;
        const auto connection = QObject::connect(&hub, &ChatSession::changed, &hub, [&]() {
            if (cancelled || hub.generatingChatId() != second) return;
            const QVariantList entries = chat(hub, second).value("messages").toList();
            if (!entries.isEmpty() && !entries.last().toMap().value("text").toString().isEmpty()
                    && entries.last().toMap().value("status") == "generating") {
                cancelled = true;
                CHECK(hub.cancelGeneration(second));
            }
        });
        wait([&]() { return hub.generatingChatId().isEmpty(); });
        QObject::disconnect(connection);
        CHECK(cancelled);
        AiClient failure;
        QString status;
        QObject::connect(&failure, &AiClient::finished, &failure,
                         [&](const QString &value, const QString &) { status = value; });
        CHECK(failure.generate(runtime.endpoint(), "fail", store.context(first), true, runtime.contextSize()));
        wait([&]() { return !failure.busy(); });
        CHECK(status == "failed");
        status.clear();
        QVariantList longInput{QVariantMap{{"role", "user"}, {"content", QString(10000, 'x')}}};
        CHECK(failure.generate(runtime.endpoint(), runtime.apiKey(), longInput, true, 256));
        wait([&]() { return !failure.busy(); });
        CHECK(status == "failed");
        status.clear();
        QVariantList longHistory{
            QVariantMap{{"role", "system"}, {"content", "keep system instructions"}},
            QVariantMap{{"role", "user"}, {"content", QString(1000, 'x')}},
            QVariantMap{{"role", "assistant"}, {"content", QString(1000, 'y')}},
            QVariantMap{{"role", "user"}, {"content", "current question"}}
        };
        CHECK(failure.generate(runtime.endpoint(), runtime.apiKey(), longHistory, true, 256));
        wait([&]() { return !failure.busy(); });
        CHECK(status == "complete");
    } else CHECK(hub.cancelGeneration(second));
    CHECK(chat(hub, second).value("messages").toList().last().toMap().value("status") == "cancelled");
    CHECK(hub.stopModel(id));
    wait([&]() { return runtime.state() == "stopped"; });
    CHECK(hub.activeModelId().isEmpty());
    CHECK(hub.removeModel(id));
    CHECK(models.models().isEmpty() && store.chats().isEmpty());
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    if (app.arguments().contains("--port")) return fakeServer(app);
    if (app.arguments().value(1) == "--parent-death-test") {
        LlamaRuntimeManager runtime(app.applicationFilePath());
        QObject::connect(&runtime, &LlamaRuntimeManager::changed, &runtime, [&]() {
            if (runtime.state() == "running") {
                QFile file(app.arguments().value(2));
                if (!file.open(QIODevice::WriteOnly)) std::_Exit(2);
                file.write(QByteArray::number(runtime.processId()));
                file.close();
                std::_Exit(0);
            }
            if (runtime.state() == "error") std::_Exit(3);
        });
        if (!runtime.start("parent-death", app.arguments().value(3))) return 4;
        return app.exec();
    }
    QTemporaryDir settingsDirectory;
    if (!settingsDirectory.isValid()) return 2;
    QCoreApplication::setOrganizationName(QStringLiteral("AuroraAIHubTests"));
    QCoreApplication::setApplicationName(QStringLiteral("local-chat-check"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    int failures = 0;
    auto run = [&](const char *name, const std::function<void()> &test) {
        try { test(); qInfo() << "PASS" << name; }
        catch (const std::exception &error) { ++failures; qCritical() << "FAIL" << name << error.what(); }
    };
    run("SQLite persistence, context isolation, interruption, bound values", storage);
    run("fake process, split UTF-8 SSE, cancellation, model lifecycle", [&]() {
        QTemporaryDir directory;
        const QString path = directory.path() + "/test.gguf";
        QFile file(path); CHECK(file.open(QIODevice::WriteOnly)); file.write(fixture()); file.close();
        session(app.applicationFilePath(), path, false);
    });
    run("missing executable reports error", [&]() {
        LlamaRuntimeManager runtime("/no/such/llama-server");
        CHECK(!runtime.start("model", "/no/model")); CHECK(runtime.state() == "error");
    });
    run("chat auto-start cannot bypass the RAM guard", [&]() {
        QTemporaryDir directory;
        const QString path = directory.path() + "/test.gguf";
        QFile file(path); CHECK(file.open(QIODevice::WriteOnly)); file.write(fixture()); file.close();
        ModelManager models(directory.path() + "/models");
        const QString id = import(models, path);
        ChatStore store(directory.path() + "/chats.sqlite");
        LowMemoryRuntime runtime(app.applicationFilePath());
        ChatSession hub(&models, &runtime, &store);
        const QString chatId = hub.createChat(id);
        CHECK(!chatId.isEmpty() && hub.sendMessage(chatId, "hello"));
        wait([&]() { return hub.generatingChatId().isEmpty(); });
        CHECK(runtime.processId() == 0 && runtime.state() == "error");
        CHECK(!hub.errorText().isEmpty());
        CHECK(chat(hub, chatId).value("messages").toList().last().toMap().value("status") == "failed");
    });
    run("server crash during startup reports error", [&]() {
        QTemporaryDir directory;
        const QString path = directory.path() + "/crash.gguf";
        QFile file(path); CHECK(file.open(QIODevice::WriteOnly)); file.write(fixture()); file.close();
        LlamaRuntimeManager runtime(app.applicationFilePath());
        CHECK(runtime.start("crash", path));
        wait([&]() { return runtime.state() == "error"; });
        CHECK(!runtime.errorText().isEmpty());
    });
#ifdef Q_OS_LINUX
    run("child server dies after parent process exits without destructors", [&]() {
        QTemporaryDir directory;
        const QString path = directory.path() + "/test.gguf", pidFile = directory.path() + "/server.pid";
        QFile model(path); CHECK(model.open(QIODevice::WriteOnly)); model.write(fixture()); model.close();
        QProcess parent;
        parent.start(app.applicationFilePath(), {"--parent-death-test", pidFile, path});
        CHECK(parent.waitForFinished(15000) && parent.exitCode() == 0);
        QFile file(pidFile); CHECK(file.open(QIODevice::ReadOnly));
        const qint64 pid = file.readAll().trimmed().toLongLong(); CHECK(pid > 1);
        wait([&]() {
            if (::kill(pid, 0) < 0 && errno == ESRCH) return true;
            QFile stat(QString("/proc/%1/stat").arg(pid));
            return stat.open(QIODevice::ReadOnly) && stat.readAll().contains(") Z ");
        });
    });
#endif
    const QString binary = QString::fromLocal8Bit(qgetenv("GGUF_TEST_SERVER"));
    if (!binary.isEmpty()) run("real pinned llama-server, import to persisted answer", [&]() {
        session(binary, QString::fromLocal8Bit(qgetenv("GGUF_TEST_MODEL")), true);
    });
    else qInfo() << "SKIP real inference: GGUF_TEST_SERVER is not set";
    qInfo() << "Qt" << qVersion() << "failed" << failures;
    return failures ? 1 : 0;
}
