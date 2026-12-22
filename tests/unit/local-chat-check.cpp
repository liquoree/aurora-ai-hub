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
#include <QSqlQuery>
#include <QDebug>
#include <QSettings>
#include <QThread>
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
#ifdef Q_OS_LINUX
bool processExited(qint64 pid)
{
    if (::kill(pid, 0) < 0) return errno == ESRCH;

    QFile stat(QStringLiteral("/proc/%1/stat").arg(pid));
    if (!stat.open(QIODevice::ReadOnly)) return false;

    const QByteArray contents = stat.readAll();
    const int commandEnd = contents.lastIndexOf(')');
    if (commandEnd < 0) return false;

    // comm is parenthesized and may contain spaces or ')' characters. Fields
    // after its final ')' begin with the process state (field 3).
    const QList<QByteArray> fields = contents.mid(commandEnd + 1).simplified().split(' ');
    return !fields.isEmpty() && (fields.first() == "Z" || fields.first() == "X");
}
#endif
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
    if (args.value(args.indexOf("-c") + 1).toInt() != ModelMemory::ContextTokens
            || args.value(args.indexOf("--reasoning") + 1) != QStringLiteral("off")) return 3;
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
        CHECK(store.removeChat(first));
        CHECK(store.chat(first).isEmpty());
        CHECK(store.chats().size() == 1 && store.chat(second).value("modelId") == "model-b");
        const QString third = store.create("model-c");
        CHECK(!third.isEmpty() && store.removeChat(third));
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
    const QString third = hub.createChat(id);
    CHECK(!third.isEmpty() && hub.sendMessage(third, "remove during generation"));
    CHECK(hub.generatingChatId() == third);
    CHECK(hub.removeChat(third));
    CHECK(hub.generatingChatId().isEmpty() && chat(hub, third).isEmpty());
    CHECK(!hub.removeChat(third));
    CHECK(hub.stopModel(id));
    wait([&]() { return runtime.state() == "stopped"; });
    CHECK(hub.activeModelId().isEmpty());
    CHECK(hub.removeModel(id));
    CHECK(models.models().isEmpty() && store.chats().isEmpty());
}

void systemPromptSettings(const QString &binary)
{
    QTemporaryDir directory;
    const QString source = directory.path() + "/model.gguf";
    QFile file(source); CHECK(file.open(QIODevice::WriteOnly)); file.write(fixture()); file.close();
    ModelManager models(directory.path() + "/models");
    const QString id = import(models, source);
    LlamaRuntimeManager runtime(binary);
    ChatStore store(directory.path() + "/chats.sqlite");
    ChatSession hub(&models, &runtime, &store);
    const QString first = hub.createChat(id), second = hub.createChat(id);
    CHECK(!hub.systemPrompt().isEmpty());
    const QString prompt = QString::fromUtf8("Отвечай кратко 🌌");
    CHECK(hub.saveSystemPrompt(" \n" + prompt + "\t "));
    CHECK(hub.systemPrompt() == prompt);
    const QString reply = store.beginReply(first, "question");
    CHECK(!reply.isEmpty() && store.updateReply(reply, "answer", "complete"));
    const QVariantList history = store.context(first);
    const QVariantList context = hub.contextMessages(first);
    CHECK(context.size() == 3 && context.first().toMap().value("role") == "system");
    CHECK(context.first().toMap().value("content") == prompt);
    CHECK(hub.contextMessages(second).size() == 1);
    CHECK(hub.contextMessages(second).first() == context.first());
    CHECK(hub.saveSystemPrompt(QString(4000, 'x')));
    CHECK(!hub.saveSystemPrompt(QString(4001, 'y')));
    CHECK(!hub.errorText().isEmpty() && hub.systemPrompt() == QString(4000, 'x'));
    {
        ChatSession reopened(&models, &runtime, &store);
        CHECK(reopened.systemPrompt() == QString(4000, 'x'));
    }
    CHECK(hub.saveSystemPrompt(" \n\t "));
    CHECK(hub.systemPrompt().isEmpty() && hub.errorText().isEmpty());
    CHECK(hub.contextMessages(first) == history && hub.contextMessages(second).isEmpty());
    ChatSession cleared(&models, &runtime, &store);
    CHECK(cleared.systemPrompt().isEmpty());
    CHECK(store.context(first) == history);
    CHECK(runtime.state() == "stopped" && runtime.processId() == 0);
}

void storageGuards()
{
    QTemporaryDir directory;
    const QString path = directory.path() + "/chats.sqlite";
    QString id;
    {
        ChatStore first(path);
        CHECK(first.ready());
        id = first.create("model-a");
        CHECK(!id.isEmpty() && first.saveDraft(id, "preserved"));
        {
            ChatStore second(path);
            CHECK(!second.ready() && !second.errorText().isEmpty());
            CHECK(second.create("model-b").isEmpty());
            CHECK(!second.saveDraft(id, "overwritten"));
            CHECK(!second.removeModel("model-a"));
        }
        CHECK(first.chat(id).value("draft") == "preserved");
        CHECK(first.beginReply("missing-chat", "orphan").isEmpty());
        CHECK(first.chat(id).value("messages").toList().isEmpty());
        const QString reply = first.beginReply(id, "valid after rollback");
        CHECK(!reply.isEmpty() && first.updateReply(reply, "answer", "complete"));
    }
    {
        ChatStore reopened(path);
        CHECK(reopened.ready() && reopened.context(id).size() == 2);
    }
    const QString futurePath = directory.path() + "/future.sqlite";
    const QString connection = "qa-future-schema";
    {
        QSqlDatabase database = QSqlDatabase::addDatabase("QSQLITE", connection);
        database.setDatabaseName(futurePath);
        CHECK(database.open());
        QSqlQuery query(database);
        CHECK(query.exec("PRAGMA user_version=2"));
        CHECK(query.exec("CREATE TABLE future_data(value TEXT)"));
        CHECK(query.exec("INSERT INTO future_data VALUES('preserve me')"));
    }
    QSqlDatabase::removeDatabase(connection);
    QFile future(futurePath);
    CHECK(future.open(QIODevice::ReadOnly));
    const QByteArray before = future.readAll();
    future.close();
    {
        ChatStore unsupported(futurePath);
        CHECK(!unsupported.ready() && !unsupported.errorText().isEmpty());
        CHECK(unsupported.create("model-a").isEmpty());
    }
    CHECK(future.open(QIODevice::ReadOnly) && future.readAll() == before);
    const QString corruptPath = directory.path() + "/corrupt.sqlite";
    QFile corrupt(corruptPath);
    CHECK(corrupt.open(QIODevice::WriteOnly));
    const QByteArray invalid("not a SQLite database");
    CHECK(corrupt.write(invalid) == invalid.size());
    corrupt.close();
    {
        ChatStore broken(corruptPath);
        CHECK(!broken.ready() && !broken.errorText().isEmpty());
    }
    CHECK(corrupt.open(QIODevice::ReadOnly) && corrupt.readAll() == invalid);
}

void draftAndInputGuards(const QString &binary)
{
    QTemporaryDir directory;
    const QString source = directory.path() + "/model.gguf";
    QFile file(source); CHECK(file.open(QIODevice::WriteOnly)); file.write(fixture()); file.close();
    ModelManager models(directory.path() + "/models");
    const QString id = import(models, source);
    LlamaRuntimeManager runtime(binary);
    ChatStore store(directory.path() + "/chats.sqlite");
    QString first, second;
    {
        ChatSession hub(&models, &runtime, &store);
        first = hub.createChat(id); second = hub.createChat(id);
        CHECK(!first.isEmpty() && !second.isEmpty());
        CHECK(hub.createChat("unknown-model").isEmpty());
        CHECK(!hub.sendMessage(first, " \n\t ") && !hub.sendMessage("missing-chat", "hello"));
        CHECK(!hub.sendMessage(first, QString(16001, 'x')));
        CHECK(!hub.saveDraft("missing-chat", "hello"));
        CHECK(hub.saveDraft(first, QString(16000, 'a')));
        CHECK(!hub.saveDraft(first, QString(16001, 'b')));
        CHECK(chat(hub, first).value("draft").toString() == QString(16000, 'a'));
        CHECK(hub.saveDraft(second, QString::fromUtf8("Отдельный черновик 🌌")));
        // ждём реальной отложенной записи, а не только снимка для qml.
        wait([&]() { return store.chat(second).value("draft").toString() == QString::fromUtf8("Отдельный черновик 🌌"); });
        CHECK(store.chat(first).value("draft").toString() == QString(16000, 'a'));
        CHECK(hub.saveDraft(first, "saved by destructor"));
        CHECK(chat(hub, first).value("messages").toList().isEmpty());
        CHECK(runtime.state() == "stopped" && runtime.processId() == 0);
    }
    CHECK(store.chat(first).value("draft") == "saved by destructor");
    CHECK(store.chat(second).value("draft").toString() == QString::fromUtf8("Отдельный черновик 🌌"));
    ChatSession reopened(&models, &runtime, &store);
    CHECK(chat(reopened, first).value("draft") == "saved by destructor");
}

void cancelDuringVerification(const QString &binary)
{
    QTemporaryDir directory;
    const QString source = directory.path() + "/model.gguf";
    QFile file(source); CHECK(file.open(QIODevice::WriteOnly)); file.write(fixture()); file.close();
    ModelManager models(directory.path() + "/models");
    const QString id = import(models, source);
    LlamaRuntimeManager runtime(binary);
    ChatStore store(directory.path() + "/chats.sqlite");
    ChatSession hub(&models, &runtime, &store);
    const QString first = hub.createChat(id), second = hub.createChat(id);
    CHECK(hub.sendMessage(first, "cancel before launch"));
    CHECK(models.importing() && runtime.processId() == 0 && hub.activeModelId().isEmpty());
    CHECK(!hub.cancelGeneration(second));
    CHECK(!hub.sendMessage(second, "parallel"));
    CHECK(!hub.removeModel(id));
    CHECK(hub.stopModel(id));
    CHECK(!models.importing() && hub.generatingChatId().isEmpty());
    CHECK(runtime.processId() == 0 && runtime.state() == "stopped");
    CHECK(store.chat(first).value("messages").toList().last().toMap().value("status") == "cancelled");
    CHECK(store.context(first).isEmpty() && store.chat(second).value("messages").toList().isEmpty());
    CHECK(hub.sendMessage(first, "retry after cancellation"));
    wait([&]() { return hub.generatingChatId().isEmpty(); });
    CHECK(store.chat(first).value("messages").toList().last().toMap().value("status") == "complete");
    CHECK(store.context(first).size() == 2);
    CHECK(store.context(first).first().toMap().value("content") == "retry after cancellation");
    CHECK(hub.stopModel(id));
    wait([&]() { return runtime.state() == "stopped"; });
}

void tamperedModelCannotStart(const QString &binary)
{
    QTemporaryDir directory;
    const QString source = directory.path() + "/model.gguf";
    const QByteArray bytes = fixture();
    QFile file(source); CHECK(file.open(QIODevice::WriteOnly)); file.write(bytes); file.close();
    ModelManager models(directory.path() + "/models");
    const QString id = import(models, source);
    const QString storedPath = models.models().first().toMap().value("filePath").toString();
    QFile stored(storedPath);
    CHECK(stored.open(QIODevice::ReadWrite) && stored.seek(100));
    CHECK(stored.write("z", 1) == 1); stored.close();
    LlamaRuntimeManager runtime(binary);
    ChatStore store(directory.path() + "/chats.sqlite");
    ChatSession hub(&models, &runtime, &store);
    const QString idChat = hub.createChat(id);
    CHECK(hub.sendMessage(idChat, "must fail hash verification"));
    wait([&]() { return hub.generatingChatId().isEmpty(); });
    CHECK(runtime.processId() == 0 && hub.activeModelId().isEmpty());
    CHECK(!hub.errorText().isEmpty());
    CHECK(store.chat(idChat).value("messages").toList().last().toMap().value("status") == "failed");
    CHECK(store.context(idChat).isEmpty());
    CHECK(models.importFile(QUrl::fromLocalFile(source)));
    wait([&]() { return !models.importing(); });
    CHECK(models.errorText().isEmpty());
    CHECK(hub.sendMessage(idChat, "after repair"));
    wait([&]() { return hub.generatingChatId().isEmpty(); });
    CHECK(store.chat(idChat).value("messages").toList().last().toMap().value("status") == "complete");
    CHECK(store.context(idChat).size() == 2);
    CHECK(hub.stopModel(id));
    wait([&]() { return runtime.state() == "stopped"; });
}

void modelSwitchAndRemoval(const QString &binary)
{
    QTemporaryDir directory;
    const QString source = directory.path() + "/model.gguf";
    QFile file(source); CHECK(file.open(QIODevice::WriteOnly)); file.write(fixture()); file.close();
    ModelManager models(directory.path() + "/models");
    const QString firstModel = import(models, source);
    QByteArray other = fixture(); other[100] = 'y';
    CHECK(file.open(QIODevice::WriteOnly)); file.write(other); file.close();
    CHECK(models.importFile(QUrl::fromLocalFile(source)));
    wait([&]() { return !models.importing(); });
    CHECK(models.models().size() == 2);
    const QString secondModel = models.models().last().toMap().value("id").toString();
    CHECK(firstModel != secondModel);
    LlamaRuntimeManager runtime(binary);
    ChatStore store(directory.path() + "/chats.sqlite");
    ChatSession hub(&models, &runtime, &store);
    const QString firstChat = hub.createChat(firstModel), secondChat = hub.createChat(secondModel);
    CHECK(hub.saveDraft(secondChat, "other model draft")); hub.flushDrafts();
    CHECK(hub.startModel(firstModel));
    wait([&]() { return runtime.state() == "running"; });
    CHECK(hub.firstResponsePendingModelId() == firstModel);
    CHECK(hub.sendMessage(firstChat, "first response"));
    wait([&]() { return hub.generatingChatId().isEmpty(); });
    CHECK(hub.firstResponsePendingModelId().isEmpty());
    const qint64 pid = runtime.processId();
    const QByteArray key = runtime.apiKey();
    CHECK(pid > 0 && !key.isEmpty() && runtime.endpoint().host() == "127.0.0.1");
    CHECK(hub.startModel(firstModel) && runtime.processId() == pid);
    CHECK(!hub.startModel(secondModel) && !hub.sendMessage(secondChat, "other model"));
    CHECK(hub.activeModelId() == firstModel && runtime.processId() == pid);
    CHECK(store.chat(secondChat).value("messages").toList().isEmpty());
    CHECK(store.chat(secondChat).value("draft") == "other model draft");
    CHECK(!hub.stopModel(secondModel) && !hub.removeModel(firstModel));
    CHECK(hub.stopModel(firstModel));
    wait([&]() { return runtime.state() == "stopped"; });
    CHECK(hub.activeModelId().isEmpty() && runtime.processId() == 0);
    CHECK(hub.startModel(secondModel));
    wait([&]() { return runtime.state() == "running"; });
    CHECK(hub.activeModelId() == secondModel && runtime.apiKey() != key);
    CHECK(hub.removeModel(firstModel));
    CHECK(store.chat(firstChat).isEmpty());
    CHECK(store.chats().size() == 1 && store.chat(secondChat).value("draft") == "other model draft");
    CHECK(hub.stopModel(secondModel));
    wait([&]() { return runtime.state() == "stopped"; });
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
        // настройки одного сценария не должны влиять на следующий.
        QSettings settings;
        settings.clear();
        settings.sync();
        try { test(); qInfo() << "PASS" << name; }
        catch (const std::exception &error) { ++failures; qCritical() << "FAIL" << name << error.what(); }
    };
    run("SQLite persistence, context isolation, interruption, bound values", storage);
    run("system prompt persistence, limits, clearing and context isolation", [&]() { systemPromptSettings(app.applicationFilePath()); });
    run("storage lock, rollback, unsupported schema and corrupt database", storageGuards);
    run("draft limits, delayed save, shutdown flush and invalid input", [&]() { draftAndInputGuards(app.applicationFilePath()); });
    run("cancel during hash verification and retry", [&]() { cancelDuringVerification(app.applicationFilePath()); });
    run("tampered model cannot launch; repaired model replies", [&]() { tamperedModelCannotStart(app.applicationFilePath()); });
    run("single runtime, model switch and isolated removal", [&]() { modelSwitchAndRemoval(app.applicationFilePath()); });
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
        // Use a bounded poll count here: wall-clock jumps on hosted runners
        // can make QElapsedTimer-based waits expire before the child is reaped.
        for (int attempt = 0; attempt < 750 && !processExited(pid); ++attempt) QThread::msleep(20);
        CHECK(processExited(pid));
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
