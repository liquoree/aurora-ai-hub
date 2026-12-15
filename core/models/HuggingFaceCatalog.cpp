#include "HuggingFaceCatalog.h"
#include "ModelManager.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QUrlQuery>
#include <algorithm>

namespace {
bool validRepository(const QString &id)
{
    return QRegularExpression(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]*/[A-Za-z0-9][A-Za-z0-9._-]*$"))
            .match(id).hasMatch() && id.size() <= 200;
}
bool validPath(const QString &path)
{
    if (path.isEmpty() || path.size() > 500 || path.startsWith('/') || path.contains('\\')) return false;
    for (const QString &part : path.split('/'))
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral("..")) return false;
    for (const QChar ch : path)
        if (ch.category() == QChar::Other_Control) return false;
    return true;
}
bool validHash(const QString &hash, int length)
{
    return hash.size() == length && QRegularExpression(QStringLiteral("^[0-9a-f]+$"))
            .match(hash).hasMatch();
}
QString httpError(QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 401 || status == 403)
        return QObject::tr("Модель требует входа или принятия условий на Hugging Face. Выберите публичную модель.");
    if (status == 429) return QObject::tr("Лимит Hugging Face исчерпан. Повторите позже.");
    if (status == 200 && reply->error() != QNetworkReply::NoError)
        return QObject::tr("Соединение прервано до завершения загрузки. Повторите попытку.");
    // адрес ответа может содержать подписанные параметры CDN: в UI его не выводим.
    return status ? QObject::tr("Hugging Face вернул HTTP %1.").arg(status)
                  : QObject::tr("Нет соединения с Hugging Face. Проверьте сеть и сертификаты TLS.");
}
}

HuggingFaceCatalog::HuggingFaceCatalog(ModelManager *manager, QObject *parent)
    : HuggingFaceCatalog(manager, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                        + QStringLiteral("/downloads"), QUrl(QStringLiteral("https://huggingface.co")), parent)
{
}

HuggingFaceCatalog::HuggingFaceCatalog(ModelManager *manager, const QString &downloadRoot,
                                     const QUrl &endpoint, QObject *parent)
    : QObject(parent), m_manager(manager), m_root(downloadRoot), m_endpoint(endpoint)
{
    if (QDir().mkpath(m_root)) {
        m_lock.reset(new QLockFile(QDir(m_root).filePath(QStringLiteral("catalog.lock"))));
        if (m_lock->tryLock(0)) {
            const QDir root(m_root);
            for (const QString &name : root.entryList(QStringList() << QStringLiteral("hf-*"), QDir::Dirs | QDir::NoDotAndDotDot)) {
                const QFileInfo info(root.filePath(name));
                if (!info.isSymLink()) QDir(info.absoluteFilePath()).removeRecursively();
            }
        }
    }
    m_metadataTimer.setSingleShot(true);
    m_metadataTimer.setInterval(30000);
    m_downloadTimer.setSingleShot(true);
    m_downloadTimer.setInterval(120000);
    connect(&m_metadataTimer, &QTimer::timeout, this, [this]() {
        stopMetadata();
        m_error = tr("Hugging Face не ответил за 30 секунд. Повторите запрос.");
        emit catalogChanged();
    });
    connect(&m_downloadTimer, &QTimer::timeout, this, [this]() {
        finishDownload(tr("Загрузка остановлена: нет данных 120 секунд."));
    });
    connect(manager, &ModelManager::importChanged, this, [this]() {
        if (m_installing) emit downloadChanged();
    });
    connect(manager, &ModelManager::modelsChanged, this, [this]() {
        refreshInstalledFiles();
        emit catalogChanged();
    });
    connect(manager, &ModelManager::importFinished, this, [this](bool success, const QString &id) {
        if (!m_installing) return;
        finishDownload(success ? QString() : m_manager->errorText());
        if (success) {
            m_status = tr("Модель добавлена в «Мои модели».");
            emit downloadChanged();
            emit installed(id);
        }
    });
}

HuggingFaceCatalog::~HuggingFaceCatalog()
{
    stopMetadata();
    if (m_installing) m_manager->cancelImport();
    finishDownload();
}

double HuggingFaceCatalog::progress() const
{
    return m_installing ? m_manager->progress()
                        : m_expectedSize > 0 ? double(m_received) / m_expectedSize : 0;
}

bool HuggingFaceCatalog::safeTransport(const QUrl &url) const
{
    if (!url.isValid() || url.host().isEmpty() || !url.userInfo().isEmpty() || url.hasFragment()) return false;
    if (url.scheme() == QStringLiteral("https")) return true;
    // локальный HTTP разрешён только при явном тестовом endpoint из C++.
    return m_endpoint.scheme() == QStringLiteral("http")
            && m_endpoint.host() == QStringLiteral("127.0.0.1")
            && url.scheme() == m_endpoint.scheme() && url.host() == m_endpoint.host()
            && url.port() == m_endpoint.port();
}

void HuggingFaceCatalog::stopMetadata()
{
    m_metadataTimer.stop();
    if (m_metadataReply) {
        QNetworkReply *reply = m_metadataReply;
        m_metadataReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    m_loading = false;
}

void HuggingFaceCatalog::search(const QString &query)
{
    stopMetadata();
    m_repositories.clear();
    QUrl url(m_endpoint);
    url.setPath(QStringLiteral("/api/models"));
    QUrlQuery args;
    args.addQueryItem(QStringLiteral("filter"), QStringLiteral("gguf"));
    args.addQueryItem(QStringLiteral("sort"), QStringLiteral("downloads"));
    args.addQueryItem(QStringLiteral("direction"), QStringLiteral("-1"));
    args.addQueryItem(QStringLiteral("limit"), QStringLiteral("30"));
    args.addQueryItem(QStringLiteral("search"), query.trimmed().left(200));
    url.setQuery(args);
    requestMetadata(url, false);
}

void HuggingFaceCatalog::loadFiles(const QString &repository)
{
    stopMetadata();
    m_files.clear();
    m_revision.clear();
    m_license.clear();
    m_repository = repository;
    if (!validRepository(repository)) {
        m_error = tr("Неверное имя репозитория Hugging Face.");
        emit catalogChanged();
        return;
    }
    QUrl url(m_endpoint);
    url.setPath(QStringLiteral("/api/models/") + repository);
    url.setQuery(QStringLiteral("blobs=true"));
    requestMetadata(url, true);
}

void HuggingFaceCatalog::requestMetadata(const QUrl &url, bool details, int redirects)
{
    m_error.clear();
    m_json.clear();
    m_loading = true;
    QNetworkRequest request(url);
#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
#endif
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("User-Agent", "AuroraAIHub/0.1");
    QNetworkReply *reply = m_network.get(request);
    m_metadataReply = reply;
    reply->setReadBufferSize(256 * 1024);
    m_metadataTimer.start();
    connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
        m_json += reply->readAll();
        if (m_json.size() > 8 * 1024 * 1024) {
            stopMetadata();
            m_error = tr("Ответ каталога слишком большой. Уточните запрос.");
            emit catalogChanged();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, details, redirects]() {
        if (m_metadataReply != reply) return;
        m_metadataTimer.stop();
        m_loading = false;
        m_metadataReply = nullptr;
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QUrl target = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
        if (status >= 300 && status < 400 && !target.isEmpty()) {
            const QUrl next = reply->url().resolved(target);
            if (redirects < 5 && safeTransport(next) && next.host() == m_endpoint.host()
                    && next.path().startsWith(QStringLiteral("/api/models"))) {
                requestMetadata(next, details, redirects + 1);
                return;
            }
            m_error = tr("Недопустимое перенаправление каталога Hugging Face.");
            emit catalogChanged();
            return;
        }
        if (reply->error() != QNetworkReply::NoError || status != 200) {
            m_error = httpError(reply);
            emit catalogChanged();
            return;
        }
        m_json += reply->readAll();
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(m_json, &error);
        m_json.clear();
        if (error.error != QJsonParseError::NoError || (details ? !doc.isObject() : !doc.isArray())) {
            m_error = tr("Некорректный ответ каталога Hugging Face.");
        } else if (!details) {
            for (const QJsonValue &value : doc.array()) {
                const QJsonObject row = value.toObject();
                const QString id = row.value(QStringLiteral("id")).toString();
                if (!validRepository(id) || row.value(QStringLiteral("private")).toBool()) continue;
                QVariantMap item;
                item.insert(QStringLiteral("id"), id);
                item.insert(QStringLiteral("downloads"), row.value(QStringLiteral("downloads")).toDouble());
                m_repositories.append(item);
                if (m_repositories.size() == 30) break;
            }
        } else {
            const QJsonObject info = doc.object();
            const QJsonValue gated = info.value(QStringLiteral("gated"));
            const QString canonicalId = info.value(QStringLiteral("id")).toString();
            m_revision = info.value(QStringLiteral("sha")).toString();
            m_license = info.value(QStringLiteral("cardData")).toObject().value(QStringLiteral("license")).toString();
            if (!validRepository(canonicalId) || !validHash(m_revision, 40)) {
                m_error = tr("Каталог не сообщил ревизию модели.");
            } else if (info.value(QStringLiteral("private")).toBool() || info.value(QStringLiteral("disabled")).toBool()
                       || gated.toBool() || (!gated.toString().isEmpty() && gated.toString() != QStringLiteral("false"))) {
                m_error = tr("Доступ ограничен. Выберите публичную модель без обязательного входа.");
            } else if (!info.value(QStringLiteral("siblings")).isArray()) {
                m_error = tr("Каталог не сообщил список файлов.");
            } else {
                m_repository = canonicalId;
                for (const QJsonValue &value : info.value(QStringLiteral("siblings")).toArray()) {
                    const QJsonObject file = value.toObject();
                    const QString path = file.value(QStringLiteral("rfilename")).toString();
                    if (!validPath(path) || !path.endsWith(QStringLiteral(".gguf"), Qt::CaseInsensitive)) continue;
                    // runtime получает один файл: шарды и mmproj отдельно не устанавливаем.
                    if (QRegularExpression(QStringLiteral("-\\d{5}-of-\\d{5}\\.gguf$"), QRegularExpression::CaseInsensitiveOption)
                            .match(path).hasMatch() || QFileInfo(path).fileName().startsWith(QStringLiteral("mmproj"), Qt::CaseInsensitive)) continue;
                    const QJsonObject lfs = file.value(QStringLiteral("lfs")).toObject();
                    const QString hash = lfs.value(QStringLiteral("sha256")).toString();
                    const double size = file.value(QStringLiteral("size")).toDouble();
                    if (!validHash(hash, 64) || size <= 24 || size > 1e15 || qint64(size) != size) continue;
                    QVariantMap item;
                    item.insert(QStringLiteral("path"), path);
                    item.insert(QStringLiteral("sizeBytes"), QString::number(qint64(size)));
                    item.insert(QStringLiteral("size"), tr("%1 МБ").arg(size / 1048576.0, 0, 'f', 1));
                    item.insert(QStringLiteral("sha256"), hash);
                    m_files.append(item);
                }
                std::sort(m_files.begin(), m_files.end(), [](const QVariant &a, const QVariant &b) {
                    return a.toMap().value(QStringLiteral("sizeBytes")).toString().toLongLong()
                            < b.toMap().value(QStringLiteral("sizeBytes")).toString().toLongLong();
                });
            }
        }
        refreshMemory();
    });
    emit catalogChanged();
}

ModelMemory::Snapshot HuggingFaceCatalog::memorySnapshot() const
{
    return ModelMemory::systemMemory();
}

void HuggingFaceCatalog::refreshInstalledFiles()
{
    const QVariantList installed = m_manager->models();
    for (QVariant &value : m_files) {
        QVariantMap file = value.toMap();
        const QString hash = file.value(QStringLiteral("sha256")).toString();
        bool present = false;
        for (const QVariant &entry : installed) {
            if (entry.toMap().value(QStringLiteral("id")).toString().compare(hash, Qt::CaseInsensitive) == 0) {
                present = true;
                break;
            }
        }
        file.insert(QStringLiteral("installed"), present);
        value = file;
    }
}

void HuggingFaceCatalog::refreshMemory()
{
    m_memory = memorySnapshot();
    refreshInstalledFiles();
    for (QVariant &value : m_files) {
        QVariantMap file = value.toMap();
        file.insert(QStringLiteral("memory"), ModelMemory::assess(file.value(QStringLiteral("sizeBytes")).toString().toLongLong(), m_memory));
        value = file;
    }
    emit catalogChanged();
}

QVariantMap HuggingFaceCatalog::assessFile(const QString &path) const
{
    for (const QVariant &value : m_files) {
        const QVariantMap file = value.toMap();
        if (file.value(QStringLiteral("path")).toString() == path)
            return ModelMemory::assess(file.value(QStringLiteral("sizeBytes")).toString().toLongLong(), memorySnapshot());
    }
    return QVariantMap();
}

bool HuggingFaceCatalog::downloadFile(const QString &path, bool confirmMemoryRisk)
{
    if (downloading()) return false;
    m_downloadError.clear();
    m_status.clear();
    if (!m_lock || !m_lock->isLocked() || m_manager->importing() || m_manager->recoveryNeeded()) {
        m_downloadError = tr("Хранилище занято или требует восстановления. Проверьте страницу импорта.");
        emit downloadChanged();
        return false;
    }
    QVariantMap selected;
    for (const QVariant &file : m_files)
        if (file.toMap().value(QStringLiteral("path")).toString() == path) selected = file.toMap();
    if (selected.isEmpty() || m_loading || !m_error.isEmpty() || !validHash(m_revision, 40)) return false;
    const QString selectedHash = selected.value(QStringLiteral("sha256")).toString();
    for (const QVariant &entry : m_manager->models()) {
        if (entry.toMap().value(QStringLiteral("id")).toString().compare(selectedHash, Qt::CaseInsensitive) == 0) {
            m_downloadError = tr("Эта модель уже есть на устройстве.");
            emit downloadChanged();
            return false;
        }
    }
    const QVariantMap assessment = assessFile(path);
    if (assessment.value(QStringLiteral("requiresConfirmation")).toBool() && !confirmMemoryRisk) {
        m_downloadError = assessment.value(QStringLiteral("description")).toString()
                + tr(" Подтвердите скачивание с риском нехватки памяти.");
        emit downloadChanged();
        return false;
    }
    m_expectedSize = selected.value(QStringLiteral("sizeBytes")).toString().toLongLong();
    const QStorageInfo storage(m_root);
    if (!storage.isValid() || !storage.isReady() || storage.bytesAvailable() < 2 * m_expectedSize + 1024 * 1024) {
        m_downloadError = tr("Недостаточно места: для загрузки и импорта нужны два размера файла и ещё 1 МБ.");
        emit downloadChanged();
        return false;
    }
    m_temp.reset(new QTemporaryDir(QDir(m_root).filePath(QStringLiteral("hf-XXXXXX"))));
    m_file.setFileName(QDir(m_temp->path()).filePath(QFileInfo(path).fileName()));
    if (!m_temp->isValid() || !m_file.open(QIODevice::WriteOnly)) {
        finishDownload(tr("Не удалось создать временный файл загрузки."));
        return false;
    }
    m_expectedHash = selected.value(QStringLiteral("sha256")).toString();
    m_downloadName = m_repository + QStringLiteral(" / ") + path;
    m_received = 0;
    m_redirects = 0;
    m_hash.reset();
    QUrl url(m_endpoint);
    url.setPath(QStringLiteral("/") + m_repository + QStringLiteral("/resolve/") + m_revision + QStringLiteral("/") + path);
    startDownload(url);
    emit downloadChanged();
    return downloading();
}

void HuggingFaceCatalog::startDownload(const QUrl &url)
{
    if (!safeTransport(url)) {
        finishDownload(tr("Небезопасный адрес загрузки или перенаправления."));
        return;
    }
    QNetworkRequest request(url);
#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
#endif
    request.setRawHeader("Accept-Encoding", "identity");
    request.setRawHeader("User-Agent", "AuroraAIHub/0.1");
    QNetworkReply *reply = m_network.get(request);
    m_downloadReply = reply;
    reply->setReadBufferSize(256 * 1024);
    m_downloadTimer.start();
    connect(reply, &QNetworkReply::readyRead, this, &HuggingFaceCatalog::readDownload);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (m_downloadReply != reply) return;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QUrl redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
        if (status >= 300 && status < 400 && !redirect.isEmpty()) {
            m_downloadReply = nullptr;
            reply->deleteLater();
            if (++m_redirects > 5 || m_received != 0) {
                finishDownload(tr("Слишком много перенаправлений загрузки."));
            } else {
                startDownload(reply->url().resolved(redirect));
            }
            return;
        }
        if (reply->error() != QNetworkReply::NoError || status != 200) {
            finishDownload(httpError(reply));
            return;
        }
        readDownload();
        if (m_downloadReply != reply) return;
        m_downloadReply = nullptr;
        reply->deleteLater();
        m_downloadTimer.stop();
        if (m_received != m_expectedSize || QString::fromLatin1(m_hash.result().toHex()) != m_expectedHash) {
            finishDownload(tr("Размер или SHA-256 не совпадает с Hugging Face. Файл удалён."));
            return;
        }
        if (!m_file.flush()) {
            finishDownload(tr("Не удалось сохранить модель. Проверьте свободное место."));
            return;
        }
        m_file.close();
        if (m_manager->importing()) {
            finishDownload(tr("Импорт занят другой операцией. Дождитесь её завершения и повторите скачивание."));
            return;
        }
        m_installing = true;
        if (!m_manager->importFile(QUrl::fromLocalFile(m_file.fileName()))) {
            finishDownload(m_manager->errorText());
            return;
        }
        emit downloadChanged();
    });
}

void HuggingFaceCatalog::readDownload()
{
    if (!m_downloadReply) return;
    const int status = m_downloadReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 200) { m_downloadReply->readAll(); return; }
    while (m_downloadReply && m_downloadReply->bytesAvailable() > 0) {
        const QByteArray chunk = m_downloadReply->read(256 * 1024);
        if (chunk.isEmpty()) break;
        if (m_received + chunk.size() > m_expectedSize || m_file.write(chunk) != chunk.size()) {
            finishDownload(tr("Ошибка записи или неверный размер модели. Проверьте свободное место."));
            return;
        }
        m_received += chunk.size();
        m_hash.addData(chunk);
        m_downloadTimer.start();
    }
    emit downloadChanged();
}

void HuggingFaceCatalog::finishDownload(const QString &error)
{
    m_downloadTimer.stop();
    if (m_downloadReply) {
        QNetworkReply *reply = m_downloadReply;
        m_downloadReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    m_file.close();
    m_temp.reset();
    m_installing = false;
    m_downloadError = error;
    emit downloadChanged();
}

void HuggingFaceCatalog::cancelDownload()
{
    if (!downloading()) return;
    if (m_installing) m_manager->cancelImport();
    finishDownload();
    m_status = tr("Загрузка отменена.");
    emit downloadChanged();
}
