#include "../../core/inference/AiClient.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QDebug>
#include <functional>
#include <stdexcept>

namespace {
void check(bool value, const char *expression, int line)
{
    if (!value) throw std::runtime_error(QString("line %1: %2").arg(line).arg(expression).toStdString());
}
#define CHECK(expression) check(bool(expression), #expression, __LINE__)
void wait(const std::function<bool()> &condition)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 5000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    CHECK(condition());
}
QVariantList messages()
{
    return {QVariantMap{{"role", "user"}, {"content", QString::fromUtf8("Вопрос 🌌")}}};
}
QByteArray event(const QString &text, bool stop = false)
{
    return "data: " + QJsonDocument(QJsonObject{{"content", text}, {"stop", stop}})
            .toJson(QJsonDocument::Compact) + "\n\n";
}

// настоящий локальный http-транспорт с управляемыми ответами; llama-server не требуется.
class Server : public QTcpServer
{
public:
    struct Request { QByteArray path, authorization; QJsonObject body; };
    QList<Request> requests;
    std::function<void(QTcpSocket *, const Request &)> handler;
    Server()
    {
        CHECK(listen(QHostAddress::LocalHost, 0));
        connect(this, &QTcpServer::newConnection, this, [this]() {
            while (hasPendingConnections()) {
                QTcpSocket *socket = nextPendingConnection();
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() {
                    QByteArray bytes = socket->property("request").toByteArray() + socket->readAll();
                    socket->setProperty("request", bytes);
                    const int end = bytes.indexOf("\r\n\r\n");
                    if (end < 0 || socket->property("answered").toBool()) return;
                    int length = 0;
                    Request request;
                    request.path = bytes.left(bytes.indexOf("\r\n")).split(' ').value(1);
                    for (const QByteArray &line : bytes.left(end).split('\n')) {
                        if (line.toLower().startsWith("content-length:")) length = line.mid(15).trimmed().toInt();
                        if (line.toLower().startsWith("authorization:")) request.authorization = line.mid(14).trimmed();
                    }
                    if (bytes.size() < end + 4 + length) return;
                    socket->setProperty("answered", true);
                    request.body = QJsonDocument::fromJson(bytes.mid(end + 4, length)).object();
                    requests.append(request);
                    handler(socket, request);
                });
            }
        });
    }
    QUrl endpoint() const { return QUrl(QString("http://127.0.0.1:%1").arg(serverPort())); }
    static void respond(QTcpSocket *socket, const QByteArray &body, int status = 200,
                        const QByteArray &type = "application/json")
    {
        socket->write("HTTP/1.1 " + QByteArray::number(status) + " Test\r\nContent-Type: " + type
                      + "\r\nContent-Length: " + QByteArray::number(body.size())
                      + "\r\nConnection: close\r\n\r\n" + body);
        socket->disconnectFromHost();
    }
    static bool prepare(QTcpSocket *socket, const Request &request)
    {
        if (request.path == "/apply-template") {
            respond(socket, "{\"prompt\":\"formatted prompt\"}");
            return true;
        }
        if (request.path == "/tokenize") {
            respond(socket, "{\"tokens\":[1,2,3]}");
            return true;
        }
        return false;
    }
};

struct Result {
    int finished = 0;
    QString text, status, error;
    explicit Result(AiClient &client)
    {
        QObject::connect(&client, &AiClient::fragment, &client, [this](const QString &part) { text += part; });
        QObject::connect(&client, &AiClient::finished, &client, [this](const QString &s, const QString &e) {
            ++finished; status = s; error = e;
        });
    }
};

void protocolFailures()
{
    struct Case { const char *name; QByteArray path, body; int status; };
    const QList<Case> cases = {
        {"template HTTP error", "/apply-template", "{}", 503},
        {"template malformed JSON", "/apply-template", "{broken", 200},
        {"template missing prompt", "/apply-template", "{}", 200},
        {"tokenizer invalid tokens", "/tokenize", "{\"tokens\":\"invalid\"}", 200},
        {"completion HTTP error", "/completion", "{\"error\":{\"message\":\"unavailable\"}}", 500},
        {"malformed SSE", "/completion", "data: {broken}\n\n", 200},
        {"SSE error event", "/completion", "data: {\"error\":{\"message\":\"failed\"}}\n\n", 200},
        {"stream without stop", "/completion", event("partial"), 200},
        {"unfinished SSE frame", "/completion", "data: {\"content\":\"unfinished", 200},
        {"oversized SSE frame", "/completion", "data: " + QByteArray(1024 * 1024 + 1, 'x'), 200},
        {"oversized generated text", "/completion", event(QString(512 * 1024 + 1, 'x'), true), 200}
    };
    for (const Case &row : cases) {
        qInfo() << "CASE" << row.name;
        Server server;
        server.handler = [&](QTcpSocket *socket, const Server::Request &request) {
            if (request.path == row.path) Server::respond(socket, row.body, row.status);
            else if (!Server::prepare(socket, request)) Server::respond(socket, event("unexpected", true));
        };
        AiClient client;
        Result result(client);
        CHECK(client.generate(server.endpoint(), "qa-key", messages(), true, 128));
        wait([&]() { return !client.busy(); });
        CHECK(result.finished == 1 && result.status == "failed" && !result.error.isEmpty());
        CHECK(!server.requests.isEmpty() && server.requests.last().path == row.path);
        for (const Server::Request &request : server.requests) CHECK(request.authorization == "Bearer qa-key");
        // ошибка не должна мешать следующему запросу того же клиента.
        server.handler = [](QTcpSocket *socket, const Server::Request &request) {
            if (!Server::prepare(socket, request)) Server::respond(socket, event("recovered", true));
        };
        result.text.clear();
        CHECK(client.generate(server.endpoint(), "qa-key", messages(), true, 128));
        wait([&]() { return !client.busy(); });
        CHECK(result.finished == 2 && result.status == "complete" && result.error.isEmpty());
        CHECK(result.text == "recovered");
    }
}

void trimContext()
{
    Server server;
    int tokenizations = 0;
    server.handler = [&](QTcpSocket *socket, const Server::Request &request) {
        if (request.path == "/tokenize") {
            QJsonArray tokens;
            const int count = ++tokenizations == 1 ? 89 : 88; // контекст 128, резерв 32 и 8 служебных.
            for (int i = 0; i < count; ++i) tokens.append(i);
            Server::respond(socket, QJsonDocument(QJsonObject{{"tokens", tokens}}).toJson());
        } else if (!Server::prepare(socket, request)) Server::respond(socket, event("ok", true));
    };
    AiClient client;
    Result result(client);
    const QVariantMap system{{"role", "system"}, {"content", "keep system instructions"}};
    QVariantList history{system, QVariantMap{{"role", "user"}, {"content", "old question"}},
                        QVariantMap{{"role", "assistant"}, {"content", "old answer"}}};
    history.append(messages());
    const QVariantList original = history;
    CHECK(client.generate(server.endpoint(), "qa-key", history, true, 128));
    wait([&]() { return !client.busy(); });
    CHECK(result.finished == 1 && result.status == "complete");
    CHECK(tokenizations == 2 && history == original);
    CHECK(server.requests.size() == 5);
    CHECK(server.requests.at(0).body.value("messages").toArray() == QJsonArray::fromVariantList(original));
    CHECK(server.requests.at(2).path == "/apply-template");
    QVariantList remaining{system};
    remaining.append(messages());
    CHECK(server.requests.at(2).body.value("messages").toArray() == QJsonArray::fromVariantList(remaining));
    const QJsonObject completion = server.requests.last().body;
    CHECK(completion.value("prompt").toArray().size() == 88);
    CHECK(completion.value("n_predict").toInt() == 32 && completion.value("stream").toBool());
}

void rejectOversizedLastMessage()
{
    Server server;
    server.handler = [](QTcpSocket *socket, const Server::Request &request) {
        if (request.path == "/tokenize") {
            QJsonArray tokens;
            for (int i = 0; i < 89; ++i) tokens.append(i);
            Server::respond(socket, QJsonDocument(QJsonObject{{"tokens", tokens}}).toJson());
        } else Server::prepare(socket, request);
    };
    AiClient client;
    Result result(client);
    CHECK(client.generate(server.endpoint(), "qa-key", messages(), true, 128));
    wait([&]() { return !client.busy(); });
    CHECK(result.finished == 1 && result.status == "failed" && !result.error.isEmpty());
    CHECK(server.requests.size() == 2 && server.requests.last().path == "/tokenize");
}

void plainCompletionAndDone()
{
    Server server;
    server.handler = [](QTcpSocket *socket, const Server::Request &request) {
        if (!Server::prepare(socket, request))
            Server::respond(socket, ": keepalive\r\nevent: message\r\n"
                            "data: {\"content\":\"hello\",\r\ndata: \"stop\":false}\r\n\r\n"
                            "data: [DONE]\r\n\r\n", 200, "text/event-stream");
    };
    AiClient client;
    Result result(client);
    QVariantList history = messages();
    history.append(QVariantMap{{"role", "assistant"}, {"content", "answer"}});
    CHECK(client.generate(server.endpoint(), "qa-key", history, false, 2048));
    wait([&]() { return !client.busy(); });
    CHECK(result.finished == 1 && result.status == "complete" && result.text == "hello");
    CHECK(server.requests.size() == 2 && server.requests.first().path == "/tokenize");
    CHECK(server.requests.first().body.value("content").toString() == QString::fromUtf8("Вопрос 🌌\nanswer"));
    CHECK(server.requests.last().body.value("n_predict").toInt() == 512);
}

void cancelThenReuse()
{
    Server server;
    QPointer<QTcpSocket> pending;
    server.handler = [&](QTcpSocket *socket, const Server::Request &) { pending = socket; };
    AiClient client;
    Result result(client);
    CHECK(!client.generate(server.endpoint(), "qa-key", {}, true, 128));
    CHECK(!client.busy() && result.finished == 0);
    CHECK(client.generate(server.endpoint(), "qa-key", messages(), true, 128));
    wait([&]() { return !pending.isNull(); });
    CHECK(!client.generate(server.endpoint(), "qa-key", messages(), true, 128));
    client.cancel();
    CHECK(!client.busy() && result.finished == 1 && result.status == "cancelled");
    client.cancel();
    CHECK(result.finished == 1);
    server.handler = [](QTcpSocket *socket, const Server::Request &request) {
        if (!Server::prepare(socket, request)) Server::respond(socket, event("fresh", true));
    };
    CHECK(client.generate(server.endpoint(), "new-key", messages(), true, 128));
    // старый ответ приходит уже после начала нового запроса.
    if (pending) Server::respond(pending, "{\"prompt\":\"obsolete\"}");
    wait([&]() { return !client.busy(); });
    CHECK(result.finished == 2 && result.status == "complete" && result.text == "fresh");
    CHECK(server.requests.size() == 4);
    for (int i = 1; i < server.requests.size(); ++i)
        CHECK(server.requests.at(i).authorization == "Bearer new-key");
}

void generationParameters()
{
    struct Case { int context, requested, expected; double temperature, expectedTemperature; };
    const QList<Case> cases = {
        {2048, 0, 512, 0.7, 0.7},
        {4096, 0, 512, 0.7, 0.7},
        {128, 0, 32, 0.7, 0.7},
        {2048, 24, 24, 0.0, 0.0},
        {128, 1000, 32, 3.0, 2.0},
        {128, 1, 8, -1.0, 0.0}
    };
    Server server;
    server.handler = [](QTcpSocket *socket, const Server::Request &request) {
        if (!Server::prepare(socket, request)) Server::respond(socket, event("ok", true));
    };
    AiClient client;
    Result result(client);
    for (const Case &row : cases) {
        CHECK(client.generate(server.endpoint(), "qa-key", messages(), true, row.context,
                              row.requested, row.temperature));
        wait([&]() { return !client.busy(); });
        CHECK(result.status == "complete" && result.error.isEmpty());
        const Server::Request request = server.requests.last();
        CHECK(request.path == "/completion");
        CHECK(request.body.value("n_predict").toInt() == row.expected);
        CHECK(request.body.value("temperature").toDouble() == row.expectedTemperature);
        CHECK(request.body.value("stream").toBool() && request.body.value("cache_prompt").toBool());
    }
    CHECK(result.finished == cases.size());
}
}

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    const QList<QPair<const char *, std::function<void()> > > cases = {
        {"protocol errors and retry (11 variants)", protocolFailures},
        {"context trims oldest pair, keeps system, last message and input history", trimContext},
        {"oversized last message never reaches completion", rejectOversizedLastMessage},
        {"plain model, multiline SSE, comments and DONE", plainCompletionAndDone},
        {"empty input, concurrent request, cancellation and late reply", cancelThenReuse},
        {"generation limits, temperature and reuse (5 variants)", generationParameters}
    };
    int failures = 0;
    for (const auto &row : cases) {
        try { row.second(); qInfo() << "PASS" << row.first; }
        catch (const std::exception &error) { ++failures; qCritical() << "FAIL" << row.first << error.what(); }
    }
    qInfo() << "Qt" << qVersion() << "checks:" << cases.size() << "failed:" << failures;
    return failures ? 1 : 0;
}
