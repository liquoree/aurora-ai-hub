#include "ModelManager.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QtEndian>
#include <QUuid>

namespace {
bool validId(const QString &id)
{
    return QRegularExpression(QStringLiteral("^[0-9a-f]{64}$")).match(id).hasMatch();
}
}

ModelManager::ModelManager(QObject *parent)
    : ModelManager(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                   + QStringLiteral("/models"), parent)
{
}

ModelManager::ModelManager(const QString &storageRoot, QObject *parent)
    : QObject(parent), m_root(storageRoot), m_hash(QCryptographicHash::Sha256)
{
    m_timer.setInterval(0);
    connect(&m_timer, &QTimer::timeout, this, &ModelManager::copyChunk);
    initialize();
}

ModelManager::~ModelManager()
{
    m_timer.stop();
    m_temp.reset();
}

QString ModelManager::modelPath(const QString &id) const
{
    return QDir(m_root).filePath(id + QStringLiteral(".gguf"));
}

void ModelManager::initialize()
{
    if (m_root.isEmpty() || !QDir().mkpath(m_root)) {
        m_storageError = tr("Не удалось создать хранилище моделей.");
    } else {
        m_lock.reset(new QLockFile(QDir(m_root).filePath(QStringLiteral("storage.lock"))));
        if (!m_lock->tryLock(0))
            m_storageError = tr("Хранилище моделей занято другим процессом или недоступно.");
    }
    if (!m_storageError.isEmpty()) { m_error = m_storageError; return; }

    QFile index(QDir(m_root).filePath(QStringLiteral("index.json")));
    if (index.exists()) {
        QJsonParseError parseError;
        if (!index.open(QIODevice::ReadOnly) || index.size() > 16 * 1024 * 1024) {
            m_storageError = tr("Не удалось прочитать список моделей. Файлы сохранены.");
        } else {
            const QJsonDocument doc = QJsonDocument::fromJson(index.readAll(), &parseError);
            if (parseError.error != QJsonParseError::NoError || !doc.isObject()
                    || doc.object().value(QStringLiteral("schema")).toInt() != 1
                    || !doc.object().value(QStringLiteral("models")).isArray()) {
                m_storageError = tr("Список моделей повреждён. Файлы сохранены; требуется восстановление index.json.");
            } else {
                QSet<QString> ids;
                const QJsonArray rows = doc.object().value(QStringLiteral("models")).toArray();
                for (const QJsonValue &value : rows) {
                    const QVariantMap row = value.toObject().toVariantMap();
                    const QString id = row.value(QStringLiteral("id")).toString();
                    bool sizeOk = false;
                    const qint64 size = row.value(QStringLiteral("sizeBytes")).toString().toLongLong(&sizeOk);
                    if (!value.isObject() || !validId(id) || ids.contains(id) || !sizeOk || size <= 24
                            || row.value(QStringLiteral("name")).toString().isEmpty()
                            || (row.value(QStringLiteral("ggufVersion")).toInt() != 2
                                && row.value(QStringLiteral("ggufVersion")).toInt() != 3)) {
                        m_storageError = tr("В списке моделей неверная запись. Файлы сохранены.");
                        break;
                    }
                    ids.insert(id);
                    m_records.append(row);
                }
            }
        }
    }
    if (!m_storageError.isEmpty()) { m_records.clear(); m_error = m_storageError; return; }

    // без индекса нельзя отличить завершённую модель от остатка транзакции: gguf сохраняем.
    const QDir directory(m_root);
    QSet<QString> committed;
    for (const QVariant &record : m_records)
        committed.insert(record.toMap().value(QStringLiteral("id")).toString());
    const QStringList files = directory.entryList(QDir::Files);
    for (const QString &file : files) {
        const bool temporary = file.startsWith(QStringLiteral("import-")) && file.endsWith(QStringLiteral(".part"));
        if (temporary && !QFile::remove(directory.filePath(file)))
            m_error = tr("Не удалось удалить остаток незавершённого импорта.");
        const QString id = file.left(64);
        if (file == id + QStringLiteral(".gguf") && validId(id) && !committed.contains(id)) {
            m_hasUnindexed = true;
            m_error = tr("Есть файлы без записи в списке. Они сохранены. Повторно импортируйте исходные модели.");
        }
    }
}

QVariantList ModelManager::models() const
{
    QVariantList result;
    for (const QVariant &record : m_records) {
        QVariantMap row = record.toMap();
        const QString path = modelPath(row.value(QStringLiteral("id")).toString());
        const QFileInfo file(path);
        const bool available = file.isFile() && !file.isSymLink()
                && file.size() == row.value(QStringLiteral("sizeBytes")).toString().toLongLong();
        row.insert(QStringLiteral("filePath"), path);
        row.insert(QStringLiteral("imported"), true);
        row.insert(QStringLiteral("installed"), true);
        row.insert(QStringLiteral("available"), available);
        row.insert(QStringLiteral("runtime"), QStringLiteral("unavailable"));
        row.insert(QStringLiteral("purpose"), tr("Локальная GGUF-модель"));
        row.insert(QStringLiteral("parameters"), row.value(QStringLiteral("tensorCount")));
        row.insert(QStringLiteral("memory"), tr("Не определено"));
        const double megabytes = row.value(QStringLiteral("sizeBytes")).toString().toLongLong() / 1048576.0;
        row.insert(QStringLiteral("size"), tr("%1 МБ").arg(megabytes, 0, 'f', 2));
        row.insert(QStringLiteral("downloading"), false);
        row.insert(QStringLiteral("error"), available ? QString()
                   : tr("Файл модели отсутствует или изменён. Импортируйте его повторно."));
        result.append(row);
    }
    return result;
}

qint64 ModelManager::availableBytes() const
{
    const QStorageInfo storage(m_root);
    return storage.isValid() && storage.isReady() ? storage.bytesAvailable() : -1;
}

bool ModelManager::fail(const QString &message)
{
    m_error = message;
    m_status.clear();
    emit messageChanged();
    return false;
}

bool ModelManager::importFile(const QUrl &url)
{
    if (m_importing) return false;
    if (!m_storageError.isEmpty()) return fail(m_storageError);
    m_error.clear();
    m_status.clear();
    if (!url.isLocalFile()) return fail(tr("Выберите локальный файл GGUF."));
    const QFileInfo info(url.toLocalFile());
    if (!info.isFile() || !info.isReadable()) return fail(tr("Файл недоступен для чтения."));
    m_source.setFileName(info.absoluteFilePath());
    if (!m_source.open(QIODevice::ReadOnly)) return fail(tr("Не удалось открыть файл: %1").arg(m_source.errorString()));
    const QByteArray header = m_source.read(24);
    const uchar *bytes = reinterpret_cast<const uchar *>(header.constData());
    const quint32 version = header.size() == 24 ? qFromLittleEndian<quint32>(bytes + 4) : 0;
    const quint64 tensors = header.size() == 24 ? qFromLittleEndian<quint64>(bytes + 8) : 0;
    const quint64 metadata = header.size() == 24 ? qFromLittleEndian<quint64>(bytes + 16) : 0;
    m_total = m_source.size();
    // проверка заголовка; совместимость архитектуры и тензоров определит будущий runtime.
    if (header.left(4) != QByteArrayLiteral("GGUF") || (version != 2 && version != 3)
            || tensors == 0 || tensors > 1000000 || metadata > 1000000
            || m_total <= 24 || tensors * 32 + metadata * 13 > quint64(m_total - 24)) {
        m_source.close();
        return fail(tr("Неверный или усечённый заголовок GGUF. Поддерживаются little-endian GGUF v2/v3 с тензорами."));
    }
    const qint64 free = availableBytes();
    if (free < 0 || free < m_total || free - m_total < 1024 * 1024) {
        m_source.close();
        return fail(free < 0 ? tr("Не удалось определить свободное место в хранилище.")
                            : tr("Недостаточно места: нужен размер модели и ещё 1 МБ для метаданных."));
    }
    if (!m_source.seek(0)) { m_source.close(); return fail(tr("Не удалось прочитать начало файла.")); }
    m_temp.reset(new QTemporaryFile(QDir(m_root).filePath(QStringLiteral("import-XXXXXX.part"))));
    if (!m_temp->open()) {
        m_source.close(); m_temp.reset();
        return fail(tr("Не удалось создать временный файл модели."));
    }
    m_pending.clear();
    const QString name = info.completeBaseName().isEmpty() ? info.fileName() : info.completeBaseName();
    m_pending.insert(QStringLiteral("name"), name.left(200));
    m_pending.insert(QStringLiteral("sourceName"), info.fileName().left(240));
    m_pending.insert(QStringLiteral("sizeBytes"), QString::number(m_total));
    m_pending.insert(QStringLiteral("ggufVersion"), version);
    m_pending.insert(QStringLiteral("tensorCount"), QString::number(tensors));
    m_pending.insert(QStringLiteral("metadataCount"), QString::number(metadata));
    m_pending.insert(QStringLiteral("importedAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    m_pending.insert(QStringLiteral("pinned"), false);
    m_importName = info.fileName();
    m_header = header;
    m_copied = 0;
    m_hash.reset();
    m_importing = true;
    emit messageChanged();
    emit importChanged();
    if (m_importing) m_timer.start();
    return true;
}

bool ModelManager::verifyModel(const QString &id)
{
    if (m_importing || !m_storageError.isEmpty() || !validId(id)) return false;
    bool found = false;
    for (const QVariant &record : m_records)
        if (record.toMap().value(QStringLiteral("id")).toString() == id) found = true;
    if (!found || QFileInfo(modelPath(id)).isSymLink()) return false;
    m_source.setFileName(modelPath(id));
    if (!m_source.open(QIODevice::ReadOnly)) return fail(tr("Файл модели недоступен."));
    m_verificationId = id;
    m_total = m_source.size();
    m_copied = 0;
    m_hash.reset();
    m_importName = tr("Проверка модели перед запуском");
    m_importing = true;
    m_error.clear();
    emit importChanged();
    emit messageChanged();
    if (m_importing) m_timer.start();
    return true;
}

void ModelManager::copyChunk()
{
    if (m_recovering) { recoverChunk(); return; }
    if (m_verifyingDuplicate) {
        const QByteArray bytes = m_existing.read(256 * 1024);
        if (!bytes.isEmpty()) { m_existingHash.addData(bytes); return; }
        const bool duplicate = m_existing.error() == QFileDevice::NoError
                && m_existingHash.result() == m_hash.result();
        m_existing.close();
        m_verifyingDuplicate = false;
        if (duplicate) {
            finish(false, tr("Эта модель уже импортирована (совпадает SHA-256)."));
        } else {
            commitImport();
        }
        return;
    }
    const QByteArray chunk = m_source.read(256 * 1024);
    if (m_source.error() != QFileDevice::NoError || (chunk.isEmpty() && m_copied != m_total)) {
        finish(false, tr("Ошибка чтения: файл мог измениться во время импорта.")); return;
    }
    if (!chunk.isEmpty()) {
        if (!m_verificationId.isEmpty()) {
            m_hash.addData(chunk);
            m_copied += chunk.size();
            emit importChanged();
            return;
        }
        if (m_copied == 0 && chunk.left(24) != m_header) {
            finish(false, tr("Заголовок файла изменился во время импорта.")); return;
        }
        if (m_copied + chunk.size() > m_total || m_temp->write(chunk) != chunk.size()) {
            finish(false, tr("Не удалось скопировать модель. Проверьте свободное место и доступ к хранилищу.")); return;
        }
        m_hash.addData(chunk);
        m_copied += chunk.size();
        emit importChanged();
        return;
    }
    if (!m_verificationId.isEmpty()) {
        const bool valid = m_source.size() == m_total
                && QString::fromLatin1(m_hash.result().toHex()) == m_verificationId;
        finish(valid, valid ? QString() : tr("Модель повреждена. Повторно импортируйте исходный GGUF."));
        return;
    }
    if (m_source.size() != m_total || !m_temp->flush()) {
        finish(false, tr("Размер файла изменился или запись на диск не завершена.")); return;
    }
    const QString id = QString::fromLatin1(m_hash.result().toHex());
    const QString target = modelPath(id);
    for (const QVariant &record : m_records) {
        if (record.toMap().value(QStringLiteral("id")).toString() == id && QFileInfo(target).isFile()
                && !QFileInfo(target).isSymLink() && QFileInfo(target).size() == m_total) {
            m_existing.setFileName(target);
            if (m_existing.open(QIODevice::ReadOnly)) {
                m_existingHash.reset();
                m_verifyingDuplicate = true;
                return;
            }
        }
    }
    commitImport();
}

void ModelManager::commitImport()
{
    const QString id = QString::fromLatin1(m_hash.result().toHex());
    const QString target = modelPath(id);
    m_source.close();
    // сначала готовый файл, затем атомарный индекс; неучтённый gguf сохраняется для восстановления.
    if (QFileInfo::exists(target) && !QFile::remove(target)) {
        finish(false, tr("Не удалось заменить повреждённый файл модели.")); return;
    }
    if (!m_temp->rename(target)) { finish(false, tr("Не удалось сохранить файл модели.")); return; }
    m_pending.insert(QStringLiteral("id"), id);
    QVariantList records = m_records;
    bool replaced = false;
    for (QVariant &record : records) {
        if (record.toMap().value(QStringLiteral("id")).toString() == id) {
            m_pending.insert(QStringLiteral("pinned"), record.toMap().value(QStringLiteral("pinned")));
            record = m_pending; replaced = true; break;
        }
    }
    if (!replaced) records.append(m_pending);
    if (!save(records)) { finish(false, tr("Не удалось сохранить список моделей. Импорт отменён.")); return; }
    m_temp->setAutoRemove(false);
    m_records = records;
    emit modelsChanged();
    finish(true, tr("Модель импортирована. Откройте её карточку для запуска и создания чатов."), id);
}

void ModelManager::finish(bool success, const QString &message, const QString &id)
{
    if (m_recovering && !success) m_storageError = m_recoveryError;
    m_recovering = false;
    m_recoveryQueue.clear();
    const QString verificationId = m_verificationId;
    m_verificationId.clear();
    m_verifyingDuplicate = false;
    m_existing.close();
    m_timer.stop();
    m_source.close();
    m_temp.reset();
    m_importing = false;
    m_pending.clear();
    m_error = success ? QString() : message;
    m_status = success ? message : QString();
    emit importChanged();
    emit messageChanged();
    if (verificationId.isEmpty()) emit importFinished(success, id);
    else emit verificationFinished(verificationId, success);
}

void ModelManager::cancelImport()
{
    if (m_importing) {
        finish(false, QString());
        m_status = tr("Импорт отменён. Исходный файл сохранён.");
        emit messageChanged();
    }
}

bool ModelManager::save(const QVariantList &records)
{
    QJsonObject root;
    root.insert(QStringLiteral("schema"), 1);
    root.insert(QStringLiteral("models"), QJsonArray::fromVariantList(records));
    QSaveFile file(QDir(m_root).filePath(QStringLiteral("index.json")));
    const QByteArray data = QJsonDocument(root).toJson();
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

bool ModelManager::togglePin(const QString &id)
{
    if (m_importing || !m_storageError.isEmpty()) return false;
    QVariantList records = m_records;
    for (QVariant &record : records) {
        QVariantMap row = record.toMap();
        if (row.value(QStringLiteral("id")).toString() != id) continue;
        row.insert(QStringLiteral("pinned"), !row.value(QStringLiteral("pinned")).toBool());
        record = row;
        if (!save(records)) return fail(tr("Не удалось сохранить закрепление модели."));
        m_records = records; emit modelsChanged(); return true;
    }
    return false;
}

bool ModelManager::removeModel(const QString &id)
{
    if (m_importing || !m_storageError.isEmpty() || !validId(id)) return false;
    QVariantList records;
    bool found = false;
    for (const QVariant &record : m_records) {
        if (record.toMap().value(QStringLiteral("id")).toString() == id) found = true;
        else records.append(record);
    }
    if (!found) return false;
    // удаление из индекса предшествует файлу; при ошибке остаток сохраняется и сообщается пользователю.
    if (!save(records)) return fail(tr("Не удалось сохранить удаление модели."));
    m_records = records;
    emit modelsChanged();
    if (QFileInfo::exists(modelPath(id)) && !QFile::remove(modelPath(id)))
        return fail(tr("Модель удалена из списка, но файл пока не удалось удалить."));
    return true;
}

bool ModelManager::recoveryNeeded() const
{
    return m_lock && m_lock->isLocked() && (!m_storageError.isEmpty() || m_hasUnindexed);
}

bool ModelManager::recoverIndex()
{
    if (m_importing || !recoveryNeeded()) return false;
    const QString index = QDir(m_root).filePath(QStringLiteral("index.json"));
    if (QFileInfo::exists(index) && !QFile::copy(index, index + QStringLiteral(".backup-")
                                               + QUuid::createUuid().toString().remove('{').remove('}')))
        return fail(tr("Не удалось сохранить резервную копию индекса. Файлы не изменены."));
    m_recoveryQueue.clear();
    for (const QString &file : QDir(m_root).entryList(QDir::Files)) {
        const QString id = file.left(64);
        if (file == id + QStringLiteral(".gguf") && validId(id)
                && !QFileInfo(QDir(m_root).filePath(file)).isSymLink()) m_recoveryQueue.append(file);
    }
    m_recovered.clear();
    m_recoveryError = m_storageError;
    m_recoverySkipped = 0;
    m_recovering = true;
    m_importing = true;
    m_error.clear();
    m_importName = tr("Восстановление списка моделей");
    emit messageChanged();
    emit importChanged();
    QTimer::singleShot(0, this, [this]() { if (m_recovering) recoverNext(); });
    return true;
}

void ModelManager::recoverNext()
{
    m_source.close();
    while (!m_recoveryQueue.isEmpty()) {
        m_source.setFileName(QDir(m_root).filePath(m_recoveryQueue.takeFirst()));
        if (!m_source.open(QIODevice::ReadOnly)) { ++m_recoverySkipped; continue; }
        const QByteArray header = m_source.read(24);
        const uchar *bytes = reinterpret_cast<const uchar *>(header.constData());
        const quint32 version = header.size() == 24 ? qFromLittleEndian<quint32>(bytes + 4) : 0;
        const quint64 tensors = header.size() == 24 ? qFromLittleEndian<quint64>(bytes + 8) : 0;
        const quint64 metadata = header.size() == 24 ? qFromLittleEndian<quint64>(bytes + 16) : 0;
        if (header.left(4) != "GGUF" || (version != 2 && version != 3) || tensors == 0
                || tensors > 1000000 || metadata > 1000000 || m_source.size() <= 24
                || tensors * 32 + metadata * 13 > quint64(m_source.size() - 24)
                || !m_source.seek(0)) { ++m_recoverySkipped; m_source.close(); continue; }
        const QString id = QFileInfo(m_source.fileName()).completeBaseName();
        m_pending = {{QStringLiteral("id"), id}, {QStringLiteral("name"), tr("Модель %1").arg(id.left(12))},
                     {QStringLiteral("sourceName"), QFileInfo(m_source.fileName()).fileName()},
                     {QStringLiteral("sizeBytes"), QString::number(m_source.size())},
                     {QStringLiteral("ggufVersion"), version},
                     {QStringLiteral("tensorCount"), QString::number(tensors)},
                     {QStringLiteral("metadataCount"), QString::number(qFromLittleEndian<quint64>(bytes + 16))},
                     {QStringLiteral("importedAt"), QFileInfo(m_source).lastModified().toUTC().toString(Qt::ISODate)},
                     {QStringLiteral("pinned"), false}};
        for (const QVariant &record : m_records)
            if (record.toMap().value(QStringLiteral("id")).toString() == id) m_pending = record.toMap();
        m_total = m_source.size();
        m_copied = 0;
        m_hash.reset();
        m_timer.start();
        return;
    }
    m_timer.stop();
    if (!save(m_recovered)) { finish(false, tr("Не удалось записать восстановленный индекс.")); return; }
    m_records = m_recovered;
    m_storageError.clear();
    m_hasUnindexed = m_recoverySkipped > 0;
    emit modelsChanged();
    finish(true, tr("Список восстановлен. Непроверенные файлы сохранены: %1.").arg(m_recoverySkipped));
}

void ModelManager::recoverChunk()
{
    const QByteArray chunk = m_source.read(256 * 1024);
    if (!chunk.isEmpty()) {
        m_hash.addData(chunk);
        m_copied += chunk.size();
        emit importChanged();
        return;
    }
    if (m_source.error() == QFileDevice::NoError && m_copied == m_total
            && QString::fromLatin1(m_hash.result().toHex()) == m_pending.value(QStringLiteral("id")).toString())
        m_recovered.append(m_pending);
    else ++m_recoverySkipped;
    recoverNext();
}
