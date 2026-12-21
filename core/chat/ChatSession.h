#pragma once

#include <QObject>
#include <QTimer>
#include <QHash>
#include <QVariantMap>
#include "../inference/AiClient.h"

class ModelManager;
class LlamaRuntimeManager;
class ChatStore;

class ChatSession : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap snapshot READ snapshot NOTIFY changed)
    Q_PROPERTY(QString activeModelId READ activeModelId NOTIFY changed)
    Q_PROPERTY(QString generatingChatId READ generatingChatId NOTIFY changed)
    Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
    Q_PROPERTY(QString systemPrompt READ systemPrompt NOTIFY changed)
    Q_PROPERTY(QString firstResponsePendingModelId READ firstResponsePendingModelId NOTIFY changed)
public:
    ChatSession(ModelManager *models, LlamaRuntimeManager *runtime, ChatStore *store, QObject *parent = nullptr);
    ~ChatSession() override;
    QVariantMap snapshot() const;
    QString activeModelId() const;
    QString generatingChatId() const { return m_generating; }
    QString errorText() const;
    QString systemPrompt() const { return m_systemPrompt; }
    QString firstResponsePendingModelId() const { return m_firstResponsePendingModelId; }
    Q_INVOKABLE bool startModel(const QString &id);
    Q_INVOKABLE bool stopModel(const QString &id);
    Q_INVOKABLE QString createChat(const QString &modelId);
    Q_INVOKABLE bool sendMessage(const QString &chatId, const QString &text);
    Q_INVOKABLE bool saveDraft(const QString &chatId, const QString &text);
    Q_INVOKABLE bool cancelGeneration(const QString &chatId);
    Q_INVOKABLE bool removeChat(const QString &chatId);
    Q_INVOKABLE bool removeModel(const QString &id);
    Q_INVOKABLE QVariantList contextMessages(const QString &id) const;
    Q_INVOKABLE bool saveSystemPrompt(const QString &prompt);
    void flushDrafts();
signals:
    void changed();
private:
    QVariantMap model(const QString &id) const;
    bool fail(const QString &error);
    void beginGeneration();
    void finishReply(const QString &status, const QString &error);
    ModelManager *m_models;
    LlamaRuntimeManager *m_runtime;
    ChatStore *m_store;
    AiClient m_client;
    QTimer m_render, m_checkpoint, m_draftTimer;
    QString m_error, m_pendingStart, m_generating, m_messageId, m_text, m_systemPrompt;
    QString m_firstResponsePendingModelId;
    QHash<QString, QString> m_modelErrors;
    QHash<QString, QString> m_drafts;
};
