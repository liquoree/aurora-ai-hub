#include "AiClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>

AiClient::AiClient(QObject *parent) : QObject(parent)
{
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this]() {
        complete(QStringLiteral("failed"), tr("Движок не отвечает. Повторите запрос или перезапустите модель."));
    });
}

bool AiClient::generate(const QUrl &endpoint, const QByteArray &key, const QVariantList &messages,
                        bool chatTemplate, int contextSize, int maxPredictionTokens,
                        double temperature)
{
    if (m_busy || messages.isEmpty()) return false;
    m_endpoint = endpoint;
    m_key = key;
    m_messages = messages;
    m_template = chatTemplate;
    m_context = contextSize;
    const int defaultPredictionLimit = qBound(8, contextSize / 4, 128);
    m_predict = maxPredictionTokens > 0
            ? qBound(8, maxPredictionTokens, defaultPredictionLimit) : defaultPredictionLimit;
    m_temperature = qBound(0.0, temperature, 2.0);
    m_busy = true;
    m_stopped = false;
    m_characters = 0;
    m_buffer.clear();
    m_data.clear();
    prepare();
    return true;
}

void AiClient::postJson(const QString &path, const QJsonObject &body,
                        std::function<void(const QJsonObject &)> done)
{
    QNetworkRequest request(m_endpoint.resolved(QUrl(path)));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", "Bearer " + m_key);
    QNetworkReply *reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    m_reply = reply;
    m_timeout.start(120000);
    connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
        if (reply->bytesAvailable() > 4 * 1024 * 1024)
            complete(QStringLiteral("failed"), tr("Слишком большой ответ движка."));
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, done]() {
        if (reply != m_reply) { reply->deleteLater(); return; }
        m_reply.clear();
        m_timeout.stop();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &error);
        const bool ok = reply->error() == QNetworkReply::NoError && status == 200
                && error.error == QJsonParseError::NoError && doc.isObject();
        reply->deleteLater();
        if (!ok) { complete(QStringLiteral("failed"), tr("Ошибка подготовки запроса (HTTP %1).").arg(status)); return; }
        done(doc.object());
    });
}

void AiClient::prepare()
{
    if (m_template) {
        QJsonObject body;
        body.insert(QStringLiteral("messages"), QJsonArray::fromVariantList(m_messages));
        body.insert(QStringLiteral("add_generation_prompt"), true);
        postJson(QStringLiteral("/apply-template"), body, [this](const QJsonObject &result) {
            if (!result.value(QStringLiteral("prompt")).isString()) {
                complete(QStringLiteral("failed"), tr("Движок не вернул шаблон диалога.")); return;
            }
            tokenize(result.value(QStringLiteral("prompt")).toString());
        });
    } else {
        // у базовой модели нет ролей чата: продолжаем последовательность текстов, без выдуманного шаблона.
        QString prompt;
        for (const QVariant &entry : m_messages) {
            if (!prompt.isEmpty()) prompt += QLatin1Char('\n');
            prompt += entry.toMap().value(QStringLiteral("content")).toString();
        }
        tokenize(prompt);
    }
}

void AiClient::tokenize(const QString &prompt)
{
    QJsonObject body;
    body.insert(QStringLiteral("content"), prompt);
    body.insert(QStringLiteral("add_special"), true);
    postJson(QStringLiteral("/tokenize"), body, [this](const QJsonObject &result) {
        if (!result.value(QStringLiteral("tokens")).isArray()) {
            complete(QStringLiteral("failed"), tr("Движок не вернул токены запроса.")); return;
        }
        const QJsonArray tokens = result.value(QStringLiteral("tokens")).toArray();
        if (tokens.size() > m_context - m_predict - 8) {
            const int firstTurn = !m_messages.isEmpty()
                    && m_messages.first().toMap().value(QStringLiteral("role")).toString() == QStringLiteral("system")
                    ? 1 : 0;
            if (m_messages.size() - firstTurn > 2) {
                m_messages.removeAt(firstTurn);
                m_messages.removeAt(firstTurn);
                prepare();
            }
            else complete(QStringLiteral("failed"),
                          tr("Сообщение слишком длинное для контекста модели. Сократите текст."));
            return;
        }
        QJsonObject request;
        request.insert(QStringLiteral("prompt"), tokens);
        request.insert(QStringLiteral("stream"), true);
        request.insert(QStringLiteral("n_predict"), m_predict);
        request.insert(QStringLiteral("temperature"), m_temperature);
        request.insert(QStringLiteral("cache_prompt"), true);
        stream(request);
    });
}

void AiClient::stream(const QJsonObject &body)
{
    QNetworkRequest request(m_endpoint.resolved(QUrl(QStringLiteral("/completion"))));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", "Bearer " + m_key);
    request.setRawHeader("Accept", "text/event-stream");
    m_reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    QNetworkReply *reply = m_reply;
    m_timeout.start(120000);
    connect(reply, &QNetworkReply::readyRead, this, [this]() { consume(); });
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply != m_reply) { reply->deleteLater(); return; }
        consume();
        if (reply != m_reply) return;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError
                && status == 200 && m_stopped;
        const QString detail = QJsonDocument::fromJson(m_buffer).object().value(QStringLiteral("error"))
                .toObject().value(QStringLiteral("message")).toString().left(1000);
        complete(ok ? QStringLiteral("complete") : QStringLiteral("failed"),
                 ok ? QString() : tr("Ошибка ответа (HTTP %1): %2")
                 .arg(status).arg(detail.isEmpty() ? reply->errorString() : detail));
    });
}

void AiClient::consume()
{
    if (!m_reply || !m_busy) return;
    m_timeout.start(120000);
    m_buffer += m_reply->readAll();
    if (m_buffer.size() + m_data.size() > 1024 * 1024) {
        complete(QStringLiteral("failed"), tr("Некорректный поток ответа.")); return;
    }
    const int status = m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 0 && status != 200) return;
    int newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0 && m_busy) {
        QByteArray line = m_buffer.left(newline);
        m_buffer.remove(0, newline + 1);
        if (line.endsWith('\r')) line.chop(1);
        if (line.startsWith("data:")) {
            if (!m_data.isEmpty()) m_data += '\n';
            m_data += line.mid(5).trimmed();
        } else if (line.isEmpty() && !m_data.isEmpty()) {
            const QByteArray data = m_data;
            m_data.clear();
            if (data == "[DONE]") { m_stopped = true; continue; }
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(data, &error);
            if (error.error != QJsonParseError::NoError || !doc.isObject()
                    || doc.object().contains(QStringLiteral("error"))) {
                complete(QStringLiteral("failed"), tr("Движок вернул некорректный фрагмент ответа.")); return;
            }
            const QString text = doc.object().value(QStringLiteral("content")).toString();
            m_characters += text.size();
            if (m_characters > 512 * 1024) {
                complete(QStringLiteral("failed"), tr("Ответ превысил допустимый размер.")); return;
            }
            if (!text.isEmpty()) emit fragment(text);
            if (doc.object().value(QStringLiteral("stop")).toBool()) m_stopped = true;
        }
    }
}

void AiClient::complete(const QString &status, const QString &error)
{
    if (!m_busy) return;
    m_busy = false;
    m_timeout.stop();
    if (m_reply) {
        QNetworkReply *reply = m_reply;
        m_reply.clear();
        reply->disconnect(this);
        // qt 5.6 ещё может создавать http-backend: отменяем его после текущего события.
        QTimer::singleShot(0, reply, [reply]() {
            if (!reply->isFinished()) reply->abort();
            reply->deleteLater();
        });
    }
    emit finished(status, error);
}

void AiClient::cancel()
{
    complete(QStringLiteral("cancelled"));
}
