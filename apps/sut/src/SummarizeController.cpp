#include "SummarizeController.h"

#include "../../../core/integrations/intents/SummarizeContract.h"

#include <QGuiApplication>
#include <QClipboard>
#include <QJsonObject>
#include <QTimer>
#include <QUuid>

SummarizeController::SummarizeController(bool mockMode, QObject *parent)
    : QObject(parent), m_mockMode(mockMode)
{
    if (!m_mockMode) {
        m_dispatcher = RuntimeManager::RuntimeDispatcher::instance();
        if (m_dispatcher) {
            m_dispatcher->registerIntent(QString::fromLatin1(SummarizeContract::kProgressIntent),
                [this](const QJsonObject &params,
                       const RuntimeManager::RuntimeDispatcher::HandlerCb &reply) {
                handleProgress(params, reply);
            });
            const RuntimeManager::Error error = m_dispatcher->startService();
            if (error) {
                m_dispatcher->unregisterIntent(
                            QString::fromLatin1(SummarizeContract::kProgressIntent));
                m_dispatcher = nullptr;
            } else {
                m_progressServiceStarted = true;
            }
        }
    }

    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this]() {
        const QString requestId = m_requestId;
        if (requestId.isEmpty()) return;
        if (m_invoker) {
            m_invoker->disconnect(this);
            m_invoker->deleteLater();
            m_invoker.clear();
        }
        invokeCancel(requestId);
        m_requestId.clear();
        setFailure(tr("Истекло время ожидания. Проверьте, что модель запущена в Aurora AI Hub."));
    });
}

bool SummarizeController::summarize(const QString &text)
{
    if (m_state == QStringLiteral("generating")) return false;
    if (!m_mockMode && !m_progressServiceStarted) {
        setFailure(tr("Не удалось запустить канал ответа от Aurora AI Hub."));
        return false;
    }
    if (text.trimmed().isEmpty()) {
        setFailure(tr("Введите текст, который нужно сократить."));
        return false;
    }
    if (text.size() > SummarizeContract::kMaximumInputLength) {
        setFailure(tr("Текст слишком длинный. Максимум — %1 символов.")
                   .arg(SummarizeContract::kMaximumInputLength));
        return false;
    }

    m_result.clear();
    m_error.clear();
    m_requestId = QUuid::createUuid().toString().remove('{').remove('}');
    m_state = QStringLiteral("generating");
    emit changed();

    if (m_mockMode) {
        const QString source = text.trimmed();
        const QString requestId = m_requestId;
        const int cutoff = qMax(48, source.size() / 2);
        QTimer::singleShot(700, this, [this, source, cutoff, requestId]() {
            if (m_state != QStringLiteral("generating") || m_requestId != requestId) return;
            m_result = source.size() > cutoff ? source.left(cutoff).trimmed() + QStringLiteral("…") : source;
            m_requestId.clear();
            m_state = QStringLiteral("success");
            emit changed();
        });
        return true;
    }

    m_invoker = new RuntimeManager::IntentsInvoker(this);
    const QString requestId = m_requestId;
    connect(m_invoker, &RuntimeManager::IntentsInvoker::replyReceived, this,
            [this, requestId](const QJsonObject &reply, const RuntimeManager::Error &error) {
        handleStartReply(reply, error, requestId);
    });

    QJsonObject hints;
    hints.insert(QStringLiteral("preferredHandler"),
                 QString::fromLatin1(SummarizeContract::kPreferredHandler));
    hints.insert(QStringLiteral("onlyPreferred"), true);
    QJsonObject params;
    params.insert(QStringLiteral("protocolVersion"), SummarizeContract::kProtocolVersion);
    params.insert(QStringLiteral("requestId"), requestId);
    params.insert(QStringLiteral("text"), text);
    m_timeout.start(SummarizeContract::kRequestTimeoutMs);
    m_invoker->invoke(QString::fromLatin1(SummarizeContract::kSummarizeIntent), hints, params);
    return true;
}

void SummarizeController::handleStartReply(const QJsonObject &reply,
                                           const RuntimeManager::Error &error,
                                           const QString &requestId)
{
    if (requestId.isEmpty() || requestId != m_requestId
            || m_state != QStringLiteral("generating")) return;
    if (m_invoker) {
        m_invoker->deleteLater();
        m_invoker.clear();
    }
    if (error) {
        m_timeout.stop();
        m_requestId.clear();
        setFailure(tr("Не удалось связаться с Aurora AI Hub: %1").arg(error.message()));
        return;
    }
    if (reply.value(QStringLiteral("requestId")).toString() != requestId
            || reply.value(QStringLiteral("protocolVersion")).toInt(-1)
                    != SummarizeContract::kProtocolVersion) {
        m_timeout.stop();
        m_requestId.clear();
        setFailure(tr("Aurora AI Hub вернул ответ в неизвестном формате."));
        return;
    }

    if (reply.value(QStringLiteral("status")).toString() != QStringLiteral("accepted")) {
        m_timeout.stop();
        const QString detail = reply.value(QStringLiteral("errorMessage")).toString();
        m_requestId.clear();
        setFailure(detail.isEmpty() ? tr("Не удалось сократить текст.") : detail);
    }
}

void SummarizeController::handleProgress(
        const QJsonObject &params,
        const RuntimeManager::RuntimeDispatcher::HandlerCb &reply)
{
    reply(QJsonObject());
    const QString requestId = params.value(QStringLiteral("requestId")).toString();
    if (requestId.isEmpty() || requestId != m_requestId
            || m_state != QStringLiteral("generating")
            || params.value(QStringLiteral("protocolVersion")).toInt(-1)
                    != SummarizeContract::kProtocolVersion) return;

    const QString status = params.value(QStringLiteral("status")).toString();
    if (status == QStringLiteral("running")) {
        const QString partialText = params.value(QStringLiteral("partialText")).toString();
        if (partialText != m_result) {
            m_result = partialText;
            emit changed();
        }
        return;
    }

    m_timeout.stop();
    if (status == QStringLiteral("complete")) {
        const QString result = params.value(QStringLiteral("summary")).toString().trimmed();
        if (result.isEmpty()) {
            m_requestId.clear();
            setFailure(tr("Модель вернула пустой результат."));
            return;
        }
        m_result = result;
        m_error.clear();
        m_state = QStringLiteral("success");
    } else if (status == QStringLiteral("cancelled")) {
        m_result.clear();
        m_error.clear();
        m_state = QStringLiteral("cancelled");
    } else {
        const QString detail = params.value(QStringLiteral("errorMessage")).toString();
        m_requestId.clear();
        setFailure(detail.isEmpty() ? tr("Не удалось сократить текст.") : detail);
        return;
    }
    m_requestId.clear();
    emit changed();
}

void SummarizeController::invokeCancel(const QString &requestId)
{
    if (m_mockMode || requestId.isEmpty()) return;
    auto *invoker = new RuntimeManager::IntentsInvoker(this);
    connect(invoker, &RuntimeManager::IntentsInvoker::replyReceived,
            invoker, &QObject::deleteLater);
    QJsonObject hints;
    hints.insert(QStringLiteral("preferredHandler"),
                 QString::fromLatin1(SummarizeContract::kPreferredHandler));
    hints.insert(QStringLiteral("onlyPreferred"), true);
    QJsonObject params;
    params.insert(QStringLiteral("protocolVersion"), SummarizeContract::kProtocolVersion);
    params.insert(QStringLiteral("requestId"), requestId);
    invoker->invoke(QString::fromLatin1(SummarizeContract::kCancelIntent), hints, params);
    QTimer::singleShot(5000, invoker, &QObject::deleteLater);
}

void SummarizeController::cancel()
{
    if (m_state != QStringLiteral("generating")) return;
    const QString requestId = m_requestId;
    m_timeout.stop();
    m_requestId.clear();
    if (m_invoker) {
        m_invoker->disconnect(this);
        m_invoker->deleteLater();
        m_invoker.clear();
    }
    invokeCancel(requestId);
    m_result.clear();
    m_error.clear();
    m_state = QStringLiteral("cancelled");
    emit changed();
}

void SummarizeController::copyText(const QString &text)
{
    if (text.trimmed().isEmpty()) return;
    QGuiApplication::clipboard()->setText(text);
    emit copied();
}

void SummarizeController::setFailure(const QString &message)
{
    m_result.clear();
    m_error = message;
    m_state = QStringLiteral("failed");
    emit changed();
}
