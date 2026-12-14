#include "../../core/models/HuggingFaceCatalog.h"
#include "../../core/models/ModelManager.h"
#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrlQuery>
#include <QDebug>
#include <functional>
#include <stdexcept>

namespace {
class TestCatalog : public HuggingFaceCatalog
{
public:
    using HuggingFaceCatalog::HuggingFaceCatalog;
    ModelMemory::Snapshot memory;
protected:
    ModelMemory::Snapshot memorySnapshot() const override { return memory; }
};

void check(bool value, int line)
{
    if (!value) throw std::runtime_error(QString("check failed at line %1").arg(line).toStdString());
}
#define CHECK(value) check(bool(value), __LINE__)
void wait(const std::function<bool()> &condition, int timeout = 10000)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < timeout)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    CHECK(condition());
}

class Hub : public QTcpServer
{
public:
    QByteArray gguf, lastTarget;
    QString mode;
    QString revision = QString(40, 'a');
    Hub()
    {
        QDataStream out(&gguf, QIODevice::WriteOnly);
        out.setByteOrder(QDataStream::LittleEndian);
        out.writeRawData("GGUF", 4);
        out << quint32(3) << quint64(1) << quint64(0);
        gguf += QByteArray(1024 * 1024, 'x');
        CHECK(listen(QHostAddress::LocalHost));
        connect(this, &QTcpServer::newConnection, this, [this]() {
            while (hasPendingConnections()) {
                QTcpSocket *socket = nextPendingConnection();
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() {
                    const QByteArray bytes = socket->property("request").toByteArray() + socket->readAll();
                    socket->setProperty("request", bytes);
                    if (!bytes.contains("\r\n\r\n") || socket->property("answered").toBool()) return;
                    socket->setProperty("answered", true);
                    lastTarget = bytes.split(' ').value(1);
                    respond(socket, QUrl::fromEncoded(lastTarget));
                });
            }
        });
    }
    QUrl endpoint() const { return QUrl(QString("http://127.0.0.1:%1").arg(serverPort())); }
    void send(QTcpSocket *socket, const QByteArray &body, int status = 200, const QByteArray &headers = {})
    {
        socket->write("HTTP/1.1 " + QByteArray::number(status) + " Reply\r\nConnection: close\r\nContent-Length: "
                      + QByteArray::number(body.size()) + "\r\n" + headers + "\r\n" + body);
        socket->disconnectFromHost();
    }
    void respond(QTcpSocket *socket, const QUrl &url)
    {
        if (url.path() == "/api/models") {
            const QString query = QUrlQuery(url).queryItemValue("search");
            if (query == "slow") return;
            if (query == "error") { send(socket, "{}", 429); return; }
            if (query == "redirect") { send(socket, "{}", 307, "Location: /api/models?search=ok&filter=gguf&limit=30\r\n"); return; }
            if (query == "loop") { send(socket, "{}", 307, "Location: /api/models?search=loop\r\n"); return; }
            if (query == "invalid") { send(socket, "not json"); return; }
            if (query == "large") { send(socket, QByteArray(9 * 1024 * 1024, 'x')); return; }
            CHECK(QUrlQuery(url).queryItemValue("filter") == "gguf");
            CHECK(QUrlQuery(url).queryItemValue("limit") == "30");
            QJsonArray rows;
            rows.append(QJsonObject{{"id", "author/test-GGUF"}, {"downloads", 42}});
            rows.append(QJsonObject{{"id", "../unsafe"}});
            send(socket, QJsonDocument(rows).toJson());
        } else if (url.path().startsWith("/api/models/")) {
            CHECK(QUrlQuery(url).queryItemValue("blobs") == "true");
            const QByteArray payload = mode == "header" ? QByteArray(gguf.size(), 'z') : gguf;
            const QString hash = QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
            QJsonArray files;
            for (const QString &path : QStringList{"nested/model q4.gguf", "model-00001-of-00002.gguf",
                                                    "mmproj-test.gguf", "../bad.gguf", "readme.md"}) {
                files.append(QJsonObject{{"rfilename", path}, {"size", mode == "space" ? 1e15 : double(gguf.size())},
                                         {"lfs", QJsonObject{{"sha256", hash}}}});
            }
            files.append(QJsonObject{{"rfilename", "no-hash.gguf"}, {"size", 512}});
            QJsonObject info{{"id", "author/test-GGUF"}, {"sha", revision}, {"siblings", files},
                             {"cardData", QJsonObject{{"license", "apache-2.0"}}}};
            if (mode == "gated") info.insert("gated", "manual");
            send(socket, QJsonDocument(info).toJson());
        } else if (url.path().contains("/resolve/")) {
            CHECK(url.path().contains(revision));
            CHECK(url.path().endsWith("/nested/model q4.gguf"));
            if (mode == "403") { send(socket, "secret", 403); return; }
            send(socket, "redirect body", 302, "Location: /cdn?signature=secret\r\n");
        } else if (url.path() == "/cdn") {
            if (mode == "redirect") { send(socket, "", 302, "Location: /cdn\r\n"); return; }
            if (mode == "slow") {
                socket->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(gguf.size()) + "\r\n\r\n" + gguf.left(32));
                return;
            }
            QByteArray payload = mode == "header" ? QByteArray(gguf.size(), 'z') : gguf;
            if (mode == "hash") payload[payload.size() - 1] = 'y';
            if (mode == "size") payload.chop(1);
            if (mode == "overflow") payload.append('x');
            send(socket, payload);
        } else send(socket, "", 404);
    }
};
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    try {
        QTemporaryDir root;
        CHECK(root.isValid());
        ModelManager manager(root.path() + "/models");
        if (app.arguments().contains("--live")) {
            HuggingFaceCatalog live(&manager, root.path() + "/downloads", QUrl("https://huggingface.co"));
            live.search("Qwen2.5-0.5B");
            wait([&]() { return !live.loading(); }, 35000);
            if (!live.errorText().isEmpty()) qCritical() << live.errorText();
            CHECK(live.errorText().isEmpty() && !live.repositories().isEmpty());
            live.loadFiles("ggml-org/tiny-llamas");
            wait([&]() { return !live.loading(); }, 35000);
            if (!live.errorText().isEmpty()) qCritical() << live.errorText();
            CHECK(live.errorText().isEmpty() && !live.files().isEmpty());
            CHECK(live.downloadFile("stories260K.gguf"));
            wait([&]() { return !live.downloading(); }, 180000);
            if (!live.downloadError().isEmpty()) qCritical() << live.downloadError();
            CHECK(live.downloadError().isEmpty() && manager.models().size() == 1);
            CHECK(manager.models().first().toMap().value("id")
                  == "047bf46455a544931cff6fef14d7910154c56afbc23ab1c5e56a72e69912c04b");
            qInfo() << "PASS live Hugging Face: GGUF search, metadata, HTTPS/CDN, stories260K SHA-256, import";
            return 0;
        }
        Hub hub;
        const QString downloads = root.path() + "/downloads";
        CHECK(QDir().mkpath(downloads + "/hf-stale"));
        TestCatalog catalog(&manager, downloads, hub.endpoint());
        catalog.memory.total = qint64(8) * 1024 * 1024 * 1024;
        catalog.memory.available = qint64(6) * 1024 * 1024 * 1024;
        CHECK(!QDir(downloads + "/hf-stale").exists());
        const auto clean = [&]() { CHECK(QDir(downloads).entryList({"hf-*"}, QDir::Dirs).isEmpty()); };
        qInfo() << "catalog: search replacement and redirects";
        catalog.search("slow");
        catalog.search("qwen & tiny");
        wait([&]() { return !catalog.loading(); });
        CHECK(catalog.errorText().isEmpty());
        CHECK(catalog.repositories().size() == 1);
        catalog.search("redirect");
        wait([&]() { return !catalog.loading(); });
        CHECK(catalog.errorText().isEmpty() && catalog.repositories().size() == 1);
        for (const QString &query : QStringList{"invalid", "error", "large", "loop"}) {
            qInfo() << "catalog: metadata" << query;
            catalog.search(query);
            wait([&]() { return !catalog.loading(); });
            CHECK(!catalog.errorText().isEmpty());
        }
        catalog.loadFiles("../invalid");
        CHECK(!catalog.errorText().isEmpty());
        hub.mode = "gated";
        catalog.loadFiles("author/test-GGUF");
        wait([&]() { return !catalog.loading(); });
        CHECK(!catalog.errorText().isEmpty() && catalog.files().isEmpty());
        const auto load = [&]() {
            catalog.loadFiles("author/test-GGUF");
            wait([&]() { return !catalog.loading(); });
            CHECK(catalog.errorText().isEmpty());
            CHECK(catalog.files().size() == 1);
            CHECK(catalog.license() == "apache-2.0");
        };
        const QString path = "nested/model q4.gguf";
        qInfo() << "catalog: RAM confirmation, fresh assessment and one-time override";
        hub.mode = "slow";
        load();
        CHECK(catalog.files().first().toMap().value("memory").toMap().value("status") == "fits");
        const ModelMemory::Snapshot normal = catalog.memory;
        catalog.memory.total = qint64(1024) * 1024 * 1024;
        catalog.memory.available = 128 * 1024 * 1024;
        CHECK(catalog.assessFile(path).value("status") == "too_large");
        const QByteArray beforeDownload = hub.lastTarget;
        CHECK(!catalog.downloadFile(path));
        CHECK(!catalog.downloading() && hub.lastTarget == beforeDownload);
        clean();
        CHECK(catalog.downloadFile(path, true));
        wait([&]() { return catalog.progress() > 0; });
        catalog.cancelDownload();
        CHECK(!catalog.downloadFile(path));
        catalog.memory = ModelMemory::Snapshot();
        catalog.refreshMemory();
        CHECK(catalog.assessFile(path).value("status") == "unknown");
        CHECK(!catalog.downloadFile(path));
        CHECK(catalog.downloadFile(path, true));
        catalog.cancelDownload();
        clean();
        catalog.memory = normal;
        for (const QString &mode : QStringList{"space", "hash", "size", "overflow", "403", "redirect", "header"}) {
            qInfo() << "catalog: download" << mode;
            hub.mode = mode;
            load();
            const bool started = catalog.downloadFile(path, mode == "space");
            CHECK(started == (mode != "space"));
            wait([&]() { return !catalog.downloading(); });
            CHECK(!catalog.downloadError().isEmpty());
            CHECK(!catalog.downloadError().contains("signature"));
            CHECK(manager.models().isEmpty());
            clean();
        }
        hub.mode = "slow";
        qInfo() << "catalog: cancel network and import, then retry";
        load();
        CHECK(!catalog.downloadFile("../bad.gguf"));
        CHECK(catalog.downloadFile(path));
        CHECK(!catalog.downloadFile(path));
        wait([&]() { return catalog.progress() > 0; });
        catalog.cancelDownload();
        CHECK(!catalog.downloading() && manager.models().isEmpty());
        clean();
        hub.mode.clear();
        load();
        bool cancelledImport = false;
        const QMetaObject::Connection cancelImport = QObject::connect(&manager, &ModelManager::importChanged, &manager, [&]() {
            if (catalog.installing() && manager.importing()) {
                cancelledImport = true;
                catalog.cancelDownload();
            }
        });
        CHECK(catalog.downloadFile(path));
        wait([&]() { return !catalog.downloading(); });
        QObject::disconnect(cancelImport);
        CHECK(cancelledImport && !manager.importing() && manager.models().isEmpty());
        clean();
        CHECK(catalog.downloadFile(path));
        wait([&]() { return !catalog.downloading(); });
        CHECK(catalog.downloadError().isEmpty());
        CHECK(manager.models().size() == 1);
        CHECK(manager.models().first().toMap().value("sourceName") == "model q4.gguf");
        const QString installedHash = QString::fromLatin1(QCryptographicHash::hash(hub.gguf, QCryptographicHash::Sha256).toHex());
        CHECK(manager.models().first().toMap().value("id") == installedHash);
        CHECK(catalog.files().first().toMap().value("installed").toBool());
        clean();
        CHECK(catalog.downloadFile(path));
        wait([&]() { return !catalog.downloading(); });
        CHECK(!catalog.downloadError().isEmpty() && manager.models().size() == 1);
        CHECK(catalog.files().first().toMap().value("installed").toBool());
        CHECK(manager.removeModel(installedHash));
        CHECK(!catalog.files().first().toMap().value("installed").toBool());
        clean();
        qInfo() << "PASS catalog: search, metadata, filtering, limits, redirects, hash, size, GGUF, cancellation, import, duplicate, cleanup";
        return 0;
    } catch (const std::exception &error) {
        qCritical() << error.what();
        return 1;
    }
}
