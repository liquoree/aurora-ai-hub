#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QLockFile>
#include <memory>

class ChatStore : public QObject
{
    Q_OBJECT
public:
    explicit ChatStore(const QString &path, QObject *parent = nullptr);
    ~ChatStore() override;
    bool ready() const { return m_ready; }
    QString errorText() const { return m_error; }
    QVariantList chats() const;
    QVariantMap chat(const QString &id) const;
    QVariantList context(const QString &id) const;
    QString create(const QString &modelId);
    bool saveDraft(const QString &id, const QString &text);
    bool removeChat(const QString &id);
    QString beginReply(const QString &chatId, const QString &text);
    bool updateReply(const QString &messageId, const QString &text, const QString &status);
    bool removeModel(const QString &modelId);
signals:
    void changed();
private:
    bool execute(const QString &sql, const QVariantList &args = QVariantList());
    bool commit();
    QSqlDatabase m_db;
    QString m_connection, m_error;
    bool m_ready = false;
    std::unique_ptr<QLockFile> m_lock;
};
