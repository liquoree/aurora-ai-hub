#pragma once

#include <QObject>
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QTimer>

class ChatSession;
class ChatStore;

class ChatApi : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "ru.auroraaihub.aurora_ai_hub")
public:
    ChatApi(ChatSession *session, ChatStore *store, QObject *parent = nullptr);
    bool registerOnBus();
public slots:
    QString summarize(const QString &text);
signals:
    void requestCompleted(const QString &text);
private:
    void inspectRequest();
    void replyError(const QString &name, const QString &message);
    ChatSession *m_session;
    ChatStore *m_store;
    QDBusConnection m_bus;
    QDBusMessage m_request;
    QString m_chatId;
    bool m_pending = false;
    QTimer m_timeout;
};
