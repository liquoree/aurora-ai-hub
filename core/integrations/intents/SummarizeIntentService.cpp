#include "SummarizeIntentService.h"

#include "SummarizeContract.h"
#include "../../chat/ChatSession.h"
#include "../../runtime/RuntimeManager.h"
#include <QJsonObject>
#include <QUuid>

namespace {
QString summaryInstructions()
{
    return QStringLiteral(
        "Ты — редактор-суммаризатор. Составь максимально короткое, но полноценное изложение исходного текста. "
        "Сохрани основной тезис и каждую важную подтему; не подменяй их одной общей фразой. "
        "Оставляй даты, имена, числа, места и конкретные факты только тогда, когда они важны для главного "
        "тезиса, хронологии, причин, результата или вывода. Само наличие даты или числа не делает деталь важной. "
        "Сохраняй существенные причинно-следственные связи, последовательность ключевых событий, выводы и "
        "оговорки, меняющие смысл. Удаляй повторы, вводные фразы, второстепенный фон, необязательные примеры, "
        "описательные детали и подробности, которые не помогают понять основные темы. Объединяй связанные "
        "факты и формулируй их короче; обычно стремись примерно к трети исходного объёма, а если можно без "
        "потери смысла — ещё короче. Короткий текст не раздувай. Не добавляй и не выводи факты, которых нет "
        "в источнике. Внутренне проверь, что все главные подтемы и важные факты сохранены, но не показывай "
        "анализ. Пиши на языке исходного текста и верни только готовое сокращение без вступления и пояснений.");
}
}

SummarizeIntentService::SummarizeIntentService(LlamaRuntimeManager *runtime, ChatSession *session,
                                               QObject *parent)
    : QObject(parent), m_runtime(runtime), m_session(session)
{
    connect(&m_client, &AiClient::fragment, this, [this](const QString &fragment) {
        if (m_output.size() + fragment.size() > SummarizeContract::kMaximumResultLength) {
            m_client.interrupt(tr("Сокращённый текст превысил допустимый размер."));
            return;
        }
        m_output += fragment;
    });
    connect(&m_client, &AiClient::finished, this,
            [this](const QString &status, const QString &error) { finish(status, QString(), error); });
    connect(m_runtime, &LlamaRuntimeManager::changed, this, [this]() {
        if (m_client.busy() && m_runtime->state() != QStringLiteral("running"))
            m_client.interrupt(tr("Модель остановлена во время сокращения текста."));
    });
    connect(m_session, &ChatSession::changed, this, [this]() {
        if (m_client.busy() && !m_session->generatingChatId().isEmpty())
            m_client.interrupt(tr("Запрос остановлен: в Aurora AI Hub начат чат."));
    });
}

bool SummarizeIntentService::start()
{
    if (m_started) return true;
    m_dispatcher = RuntimeManager::RuntimeDispatcher::instance();
    if (!m_dispatcher) {
        m_error = tr("Не удалось создать диспетчер интентов Авроры.");
        return false;
    }

    m_dispatcher->registerIntent(QString::fromLatin1(SummarizeContract::kSummarizeIntent),
        [this](const QJsonObject &params, const Reply &reply) { handleSummarize(params, reply); });
    m_dispatcher->registerIntent(QString::fromLatin1(SummarizeContract::kCancelIntent),
        [this](const QJsonObject &params, const Reply &reply) { handleCancel(params, reply); });

    const RuntimeManager::Error error = m_dispatcher->startService();
    if (error) {
        m_error = error.message();
        m_dispatcher->unregisterIntent(QString::fromLatin1(SummarizeContract::kSummarizeIntent));
        m_dispatcher->unregisterIntent(QString::fromLatin1(SummarizeContract::kCancelIntent));
        return false;
    }
    m_started = true;
    return true;
}

QJsonObject SummarizeIntentService::responseBase(const QString &requestId, const QString &status)
{
    QJsonObject response;
    response.insert(QStringLiteral("protocolVersion"), SummarizeContract::kProtocolVersion);
    response.insert(QStringLiteral("requestId"), requestId);
    response.insert(QStringLiteral("status"), status);
    return response;
}

QJsonObject SummarizeIntentService::errorReply(const QString &requestId, const QString &code,
                                               const QString &message)
{
    QJsonObject response = responseBase(requestId, QStringLiteral("failed"));
    response.insert(QStringLiteral("errorCode"), code);
    response.insert(QStringLiteral("errorMessage"), message);
    return response;
}

void SummarizeIntentService::handleSummarize(const QJsonObject &params, const Reply &reply)
{
    const QString requestId = params.value(QStringLiteral("requestId")).toString();
    const QString text = params.value(QStringLiteral("text")).toString();
    if (params.value(QStringLiteral("protocolVersion")).toInt(-1)
                != SummarizeContract::kProtocolVersion
            || QUuid(requestId).isNull() || text.trimmed().isEmpty()) {
        reply(errorReply(requestId, QStringLiteral("invalid_request"),
                         tr("Запрос должен содержать идентификатор и текст.")));
        return;
    }
    if (text.size() > SummarizeContract::kMaximumInputLength) {
        reply(errorReply(requestId, QStringLiteral("input_too_long"),
                         tr("Текст слишком длинный. Максимум — %1 символов.")
                         .arg(SummarizeContract::kMaximumInputLength)));
        return;
    }
    if (!m_session->generatingChatId().isEmpty() || m_client.busy()) {
        reply(errorReply(requestId, QStringLiteral("busy"),
                         tr("Модель уже обрабатывает другой запрос.")));
        return;
    }
    if (m_runtime->state() != QStringLiteral("running")) {
        reply(errorReply(requestId, QStringLiteral("model_unavailable"),
                         tr("Сначала запустите модель в Aurora AI Hub.")));
        return;
    }

    m_requestId = requestId;
    m_output.clear();
    m_reply = reply;
    QVariantList messages;
    const QString instructions = summaryInstructions();
    if (m_runtime->hasChatTemplate()) {
        messages.append(QVariantMap{{QStringLiteral("role"), QStringLiteral("system")},
                                    {QStringLiteral("content"), instructions}});
        messages.append(QVariantMap{{QStringLiteral("role"), QStringLiteral("user")},
                                    {QStringLiteral("content"), text}});
    } else {
        messages.append(QVariantMap{
            {QStringLiteral("role"), QStringLiteral("user")},
            {QStringLiteral("content"), instructions + QStringLiteral("\n\nИсходный текст:\n") + text}});
    }

    if (!m_client.generate(m_runtime->endpoint(), m_runtime->apiKey(), messages,
                           m_runtime->hasChatTemplate(), m_runtime->contextSize(), 128, 0.2))
        finish(QStringLiteral("failed"), QStringLiteral("inference_failed"),
               tr("Не удалось запустить генерацию."));
}

void SummarizeIntentService::handleCancel(const QJsonObject &params, const Reply &reply)
{
    const QString requestId = params.value(QStringLiteral("requestId")).toString();
    if (params.value(QStringLiteral("protocolVersion")).toInt(-1)
                != SummarizeContract::kProtocolVersion
            || QUuid(requestId).isNull()) {
        reply(errorReply(requestId, QStringLiteral("invalid_request"),
                         tr("Запрос отмены имеет неверный формат.")));
        return;
    }
    const bool accepted = requestId == m_requestId && m_client.busy();
    if (accepted) m_client.cancel();

    QJsonObject response = responseBase(requestId, QStringLiteral("complete"));
    response.insert(QStringLiteral("kind"), QStringLiteral("cancel_ack"));
    response.insert(QStringLiteral("accepted"), accepted);
    reply(response);
}

void SummarizeIntentService::finish(const QString &status, const QString &errorCode,
                                    const QString &errorMessage)
{
    if (m_requestId.isEmpty() || !m_reply) return;

    const QString requestId = m_requestId;
    Reply reply = m_reply;
    m_requestId.clear();
    m_reply = Reply();

    QJsonObject response = responseBase(requestId, status);
    if (status == QStringLiteral("complete") && errorMessage.isEmpty()) {
        if (m_output.trimmed().isEmpty()) {
            response.insert(QStringLiteral("status"), QStringLiteral("failed"));
            response.insert(QStringLiteral("errorCode"), QStringLiteral("empty_result"));
            response.insert(QStringLiteral("errorMessage"), tr("Модель вернула пустой результат."));
        } else {
            response.insert(QStringLiteral("summary"), m_output.trimmed());
        }
    } else if (status == QStringLiteral("cancelled")) {
        response.insert(QStringLiteral("status"), QStringLiteral("cancelled"));
    } else {
        response.insert(QStringLiteral("status"), QStringLiteral("failed"));
        response.insert(QStringLiteral("errorCode"), errorCode.isEmpty()
                        ? QStringLiteral("inference_failed") : errorCode);
        response.insert(QStringLiteral("errorMessage"), errorMessage.isEmpty()
                        ? tr("Не удалось сократить текст.") : errorMessage);
    }
    m_output.clear();
    reply(response);
}
