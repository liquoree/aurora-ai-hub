#pragma once

#include <QObject>
#include <QVariantList>
#include <RuntimeManager/RuntimeDispatcher>
#include "../../inference/AiClient.h"

class ChatSession;
class LlamaRuntimeManager;
class QJsonObject;

class SummarizeIntentService : public QObject
{
    Q_OBJECT
public:
    SummarizeIntentService(LlamaRuntimeManager *runtime, ChatSession *session, QObject *parent = nullptr);
    bool start();
    QString errorText() const { return m_error; }

private:
    using Reply = RuntimeManager::RuntimeDispatcher::HandlerCb;
    void handleSummarize(const QJsonObject &params, const Reply &reply);
    void handleCancel(const QJsonObject &params, const Reply &reply);
    void finish(const QString &status, const QString &errorCode = QString(),
                const QString &errorMessage = QString());
    static QJsonObject errorReply(const QString &requestId, const QString &code,
                                  const QString &message);
    static QJsonObject responseBase(const QString &requestId, const QString &status);

    LlamaRuntimeManager *m_runtime;
    ChatSession *m_session;
    RuntimeManager::RuntimeDispatcher *m_dispatcher = nullptr;
    AiClient m_client;
    QString m_error;
    QString m_requestId;
    QString m_output;
    Reply m_reply;
    bool m_started = false;
};