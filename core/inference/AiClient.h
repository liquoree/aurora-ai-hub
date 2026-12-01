#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <QUrl>
#include <functional>

class QNetworkReply;
class QJsonObject;

class AiClient : public QObject
{
    Q_OBJECT
public:
    explicit AiClient(QObject *parent = nullptr);
    bool busy() const { return m_busy; }
    bool generate(const QUrl &endpoint, const QByteArray &key, const QVariantList &messages,
                  bool chatTemplate, int contextSize);
    void cancel();
    void interrupt(const QString &error) { complete(QStringLiteral("failed"), error); }
signals:
    void fragment(const QString &text);
    void finished(const QString &status, const QString &error);
private:
    void prepare();
    void tokenize(const QString &prompt);
    void stream(const QJsonObject &body);
    void postJson(const QString &path, const QJsonObject &body, std::function<void(const QJsonObject &)> done);
    void consume();
    void complete(const QString &status, const QString &error = QString());
    QUrl m_endpoint;
    QByteArray m_key, m_buffer, m_data;
    QVariantList m_messages;
    bool m_busy = false, m_template = false, m_stopped = false;
    int m_context = 2048, m_predict = 128, m_characters = 0;
    QPointer<QNetworkReply> m_reply;
    QNetworkAccessManager m_network;
    QTimer m_timeout;
};
