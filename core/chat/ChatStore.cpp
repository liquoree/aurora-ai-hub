#include "ChatStore.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace {
QString newId() { return QUuid::createUuid().toString(); }
QString now() { return QDateTime::currentDateTimeUtc().toString(Qt::ISODate); }
}

ChatStore::ChatStore(const QString &path, QObject *parent) : QObject(parent), m_connection(newId())
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        m_error = tr("Не удалось создать каталог истории."); return;
    }
    m_lock.reset(new QLockFile(path + QStringLiteral(".lock")));
    if (!m_lock->tryLock(0)) { m_error = tr("История чатов открыта другим процессом или недоступна."); return; }
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
    m_db.setDatabaseName(path);
    if (!m_db.open()) { m_error = tr("Не удалось открыть историю: %1").arg(m_db.lastError().text()); return; }
    QSqlQuery version(m_db);
    if (!version.exec(QStringLiteral("PRAGMA user_version")) || !version.next() || version.value(0).toInt() > 1) {
        m_error = tr("Формат истории не поддерживается. Файл сохранён."); return;
    }
    version.finish();
    if (!execute(QStringLiteral("PRAGMA foreign_keys=ON"))
            || !execute(QStringLiteral("PRAGMA busy_timeout=3000")) || !m_db.transaction()) return;
    const bool ok = execute(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS chats (id TEXT PRIMARY KEY, model_id TEXT NOT NULL, "
        "title TEXT NOT NULL, draft TEXT NOT NULL DEFAULT '', updated_at TEXT NOT NULL)"))
        && execute(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS messages (id TEXT PRIMARY KEY, chat_id TEXT NOT NULL "
        "REFERENCES chats(id) ON DELETE CASCADE, role TEXT NOT NULL, text TEXT NOT NULL, "
        "status TEXT NOT NULL, position INTEGER NOT NULL, UNIQUE(chat_id, position))"))
        && execute(QStringLiteral("CREATE INDEX IF NOT EXISTS chats_model ON chats(model_id)"))
        && execute(QStringLiteral("UPDATE messages SET status='failed' WHERE status='generating'"))
        && execute(QStringLiteral("PRAGMA user_version=1"));
    if (!ok || !commit()) { m_db.rollback(); return; }
    m_ready = true;
}

ChatStore::~ChatStore()
{
    m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connection);
}

bool ChatStore::execute(const QString &sql, const QVariantList &args)
{
    QSqlQuery query(m_db);
    if (!query.prepare(sql)) { m_error = tr("Ошибка истории: %1").arg(query.lastError().text()); return false; }
    for (const QVariant &arg : args) query.addBindValue(arg);
    if (query.exec()) return true;
    m_error = tr("Не удалось сохранить историю: %1").arg(query.lastError().text());
    return false;
}

bool ChatStore::commit()
{
    if (m_db.commit()) return true;
    m_error = tr("Не удалось завершить запись истории: %1").arg(m_db.lastError().text());
    return false;
}

QVariantList ChatStore::chats() const
{
    QVariantList result;
    if (!m_ready) return result;
    QSqlQuery rows(m_db);
    rows.exec(QStringLiteral("SELECT id,model_id,title,draft,updated_at FROM chats "
                             "ORDER BY updated_at DESC,rowid DESC"));
    while (rows.next()) {
        QVariantMap row;
        row.insert(QStringLiteral("id"), rows.value(0));
        row.insert(QStringLiteral("modelId"), rows.value(1));
        row.insert(QStringLiteral("title"), rows.value(2));
        row.insert(QStringLiteral("draft"), rows.value(3));
        row.insert(QStringLiteral("updatedAt"), rows.value(4));
        QSqlQuery messages(m_db);
        messages.prepare(QStringLiteral("SELECT id,role,text,status FROM messages WHERE chat_id=? ORDER BY position"));
        messages.addBindValue(rows.value(0));
        messages.exec();
        QVariantList entries;
        while (messages.next()) {
            QVariantMap message;
            message.insert(QStringLiteral("id"), messages.value(0));
            message.insert(QStringLiteral("role"), messages.value(1));
            message.insert(QStringLiteral("text"), messages.value(2));
            message.insert(QStringLiteral("status"), messages.value(3));
            entries.append(message);
        }
        row.insert(QStringLiteral("messages"), entries);
        result.append(row);
    }
    return result;
}

QVariantMap ChatStore::chat(const QString &id) const
{
    for (const QVariant &row : chats())
        if (row.toMap().value(QStringLiteral("id")).toString() == id) return row.toMap();
    return QVariantMap();
}

QVariantList ChatStore::context(const QString &id) const
{
    QVariantList result;
    const QVariantList messages = chat(id).value(QStringLiteral("messages")).toList();
    for (int i = 0; i + 1 < messages.size(); i += 2) {
        const QVariantMap user = messages.at(i).toMap(), assistant = messages.at(i + 1).toMap();
        const QString status = assistant.value(QStringLiteral("status")).toString();
        if (status != QStringLiteral("complete") && status != QStringLiteral("generating")) continue;
        result.append(QVariantMap{{QStringLiteral("role"), QStringLiteral("user")},
                                  {QStringLiteral("content"), user.value(QStringLiteral("text"))}});
        if (status == QStringLiteral("complete"))
            result.append(QVariantMap{{QStringLiteral("role"), QStringLiteral("assistant")},
                                      {QStringLiteral("content"), assistant.value(QStringLiteral("text"))}});
    }
    return result;
}

QString ChatStore::create(const QString &modelId)
{
    if (!m_ready) return QString();
    const QString id = newId();
    if (!execute(QStringLiteral("INSERT INTO chats(id,model_id,title,draft,updated_at) VALUES(?,?,?,'',?)"),
                 {id, modelId, tr("Новый чат"), now()})) return QString();
    emit changed();
    return id;
}

bool ChatStore::removeChat(const QString &id)
{
    if (!m_ready || !execute(QStringLiteral("DELETE FROM chats WHERE id=?"), {id})) return false;
    emit changed();
    return true;
}

bool ChatStore::saveDraft(const QString &id, const QString &text)
{
    if (!m_ready || !execute(QStringLiteral("UPDATE chats SET draft=? WHERE id=?"), {text, id})) return false;
    emit changed();
    return true;
}

QString ChatStore::beginReply(const QString &chatId, const QString &text)
{
    if (!m_ready || !m_db.transaction()) return QString();
    QSqlQuery count(m_db);
    count.prepare(QStringLiteral("SELECT count(*) FROM messages WHERE chat_id=?"));
    count.addBindValue(chatId);
    if (!count.exec() || !count.next()) { m_db.rollback(); return QString(); }
    const int position = count.value(0).toInt();
    count.finish();
    const QString id = newId();
    const bool ok = execute(QStringLiteral(
        "INSERT INTO messages(id,chat_id,role,text,status,position) VALUES(?,?,'user',?,'complete',?)"),
        {newId(), chatId, text, position})
        && execute(QStringLiteral(
        "INSERT INTO messages(id,chat_id,role,text,status,position) VALUES(?,?,'assistant','','generating',?)"),
        {id, chatId, position + 1})
        && execute(position == 0 ? QStringLiteral("UPDATE chats SET title=?,draft='',updated_at=? WHERE id=?")
                                 : QStringLiteral("UPDATE chats SET draft='',updated_at=? WHERE id=?"),
                   position == 0 ? QVariantList{text.left(60), now(), chatId} : QVariantList{now(), chatId});
    if (!ok || !commit()) { m_db.rollback(); return QString(); }
    emit changed();
    return id;
}

bool ChatStore::updateReply(const QString &messageId, const QString &text, const QString &status)
{
    if (!m_ready || !execute(QStringLiteral("UPDATE messages SET text=?,status=? WHERE id=?"),
                            {text.isNull() ? QStringLiteral("") : text, status, messageId})) return false;
    emit changed();
    return true;
}

bool ChatStore::removeModel(const QString &modelId)
{
    if (!m_ready || !execute(QStringLiteral("DELETE FROM chats WHERE model_id=?"), {modelId})) return false;
    emit changed();
    return true;
}
