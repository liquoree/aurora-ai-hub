#pragma once

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <RuntimeManager/IntentsInvoker>
#include <RuntimeManager/RuntimeDispatcher>

class SummarizeController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString result READ result NOTIFY changed)
    Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
    Q_PROPERTY(bool mockMode READ mockMode CONSTANT)
public:
    explicit SummarizeController(bool mockMode = false, QObject *parent = nullptr);
    QString state() const { return m_state; }
    QString result() const { return m_result; }
    QString errorText() const { return m_error; }
    bool mockMode() const { return m_mockMode; }

    Q_INVOKABLE bool summarize(const QString &text);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void copyText(const QString &text);

signals:
    void changed();
    void copied();

private:
    void setFailure(const QString &message);
    void handleStartReply(const QJsonObject &reply, const RuntimeManager::Error &error,
                          const QString &requestId);
    void handleProgress(const QJsonObject &params,
                        const RuntimeManager::RuntimeDispatcher::HandlerCb &reply);
    void invokeCancel(const QString &requestId);

    QString m_state = QStringLiteral("idle");
    QString m_result;
    QString m_error;
    QString m_requestId;
    QPointer<RuntimeManager::IntentsInvoker> m_invoker;
    RuntimeManager::RuntimeDispatcher *m_dispatcher = nullptr;
    QTimer m_timeout;
    bool m_progressServiceStarted = false;
    bool m_mockMode = false;
};
