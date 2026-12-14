#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QProcess>
#include <QTimer>
#include <QUrl>
#include "ModelMemory.h"

class QNetworkReply;

class RuntimeProcess : public QProcess
{
public:
    RuntimeProcess();
protected:
#ifdef Q_OS_LINUX
    void setupChildProcess() override;
#endif
private:
    qint64 m_parentPid = 0;
};

class LlamaRuntimeManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString modelId READ modelId NOTIFY changed)
    Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
public:
    explicit LlamaRuntimeManager(const QString &binary, QObject *parent = nullptr);
    ~LlamaRuntimeManager() override;
    QString state() const { return m_state; }
    QString modelId() const { return m_modelId; }
    QString errorText() const { return m_error; }
    QUrl endpoint() const { return m_endpoint; }
    QByteArray apiKey() const { return m_key; }
    bool hasChatTemplate() const { return m_hasTemplate; }
    int contextSize() const { return m_contextSize; }
    qint64 processId() const { return m_process.processId(); }
    bool start(const QString &id, const QString &path);
    void stop();
signals:
    void changed();
protected:
    virtual ModelMemory::Snapshot memorySnapshot() const;
private:
    void probe();
    void fail(const QString &message);
    void setState(const QString &state);
    QString m_binary, m_state = QStringLiteral("stopped"), m_modelId, m_error;
    QByteArray m_key, m_log;
    QUrl m_endpoint;
    RuntimeProcess m_process;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_probe;
    QTimer m_poll, m_deadline, m_killTimer;
    bool m_hasTemplate = false;
    bool m_healthy = false;
    int m_contextSize = ModelMemory::ContextTokens;
};
