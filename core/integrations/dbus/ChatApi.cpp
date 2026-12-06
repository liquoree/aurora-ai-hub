#include "ChatApi.h"
#include "../../chat/ChatSession.h"
#include "../../chat/ChatStore.h"

#include <QDBusError>
#include <QDBusMessage>

namespace {
const char serviceName[] = "ru.auroraaihub.aurora_ai_hub";
const char objectPath[] = "/org/auroraaihub/Chat";
const int maximumTextLength = 15000;
}

ChatApi::ChatApi(ChatSession *session, ChatStore *store, QObject *parent)
    : QObject(parent), m_session(session), m_store(store), m_bus(QDBusConnection::sessionBus())
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(120000);
    connect(&m_timeout, &QTimer::timeout, this, [this]() {
        if (!m_pending) return;
        const QString expiredChatId = m_chatId;
        m_chatId.clear();
        replyError(QStringLiteral("org.auroraaihub.Error.Timeout"), tr("Время ожидания ответа истекло."));
        m_session->cancelGeneration(expiredChatId);
        m_store->removeChat(expiredChatId);
    });
    connect(m_session, &ChatSession::changed, this, &ChatApi::inspectRequest);
}

bool ChatApi::registerOnBus()
{
    const QString service = QString::fromLatin1(serviceName);
    if (!m_bus.registerService(service)) return false;
    if (!m_bus.registerObject(QString::fromLatin1(objectPath), this,
                              QDBusConnection::ExportAllSlots)) {
        m_bus.unregisterService(service);
        return false;
    }
    return true;
}

QString ChatApi::summarize(const QString &text)
{
    if (!calledFromDBus()) return QString();
    if (m_pending || !m_session->generatingChatId().isEmpty()) {
        sendErrorReply(QStringLiteral("org.auroraaihub.Error.Busy"), tr("Уже выполняется запрос."));
        return QString();
    }
    const QString input = text.trimmed();
    if (input.isEmpty() || input.size() > maximumTextLength) {
        sendErrorReply(QStringLiteral("org.auroraaihub.Error.InvalidText"),
                       tr("Введите текст длиной от 1 до 15000 символов."));
        return QString();
    }
    const QString modelId = m_session->activeModelId();
    if (modelId.isEmpty()) {
        sendErrorReply(QStringLiteral("org.auroraaihub.Error.ModelNotRunning"),
                       tr("Сначала запустите модель в Aurora AI Hub."));
        return QString();
    }
    m_request = message();
    m_pending = true;
    // sendMessage() can complete with an error synchronously (for example if
    // AiClient refuses to start). Mark the D-Bus call delayed before it emits
    // ChatSession::changed, otherwise inspectRequest() may reply too early.
    setDelayedReply(true);
    m_chatId = m_session->createChat(modelId);
    if (m_chatId.isEmpty()) {
        replyError(QStringLiteral("org.auroraaihub.Error.RequestFailed"),
                   m_session->errorText().isEmpty() ? tr("Не удалось создать временный чат.") : m_session->errorText());
        return QString();
    }
    const QString prompt = tr("Сократи следующий текст, сохранив основной смысл и факты: %1").arg(input);
    m_timeout.start();
    if (!m_session->sendMessage(m_chatId, prompt)) {
        m_store->removeChat(m_chatId);
        m_chatId.clear();
        replyError(QStringLiteral("org.auroraaihub.Error.RequestFailed"),
                   m_session->errorText().isEmpty() ? tr("Не удалось отправить запрос.") : m_session->errorText());
    }
    return QString();
}

void ChatApi::inspectRequest()
{
    if (!m_pending || m_chatId.isEmpty()) return;
    const QVariantMap chat = m_store->chat(m_chatId);
    const QVariantList messages = chat.value(QStringLiteral("messages")).toList();
    if (messages.size() < 2) return;
    const QVariantMap reply = messages.last().toMap();
    const QString status = reply.value(QStringLiteral("status")).toString();
    if (status == QStringLiteral("generating")) return;
    const QString text = reply.value(QStringLiteral("text")).toString();
    m_timeout.stop();
    m_store->removeChat(m_chatId);
    m_chatId.clear();
    if (status == QStringLiteral("complete") && !text.trimmed().isEmpty()) {
        m_bus.send(m_request.createReply(text));
        m_pending = false;
        m_request = QDBusMessage();
        emit requestCompleted(text);
    } else {
        replyError(QStringLiteral("org.auroraaihub.Error.RequestFailed"),
                   m_session->errorText().isEmpty() ? tr("Модель не вернула ответ.") : m_session->errorText());
    }
}

void ChatApi::replyError(const QString &name, const QString &messageText)
{
    if (!m_pending) return;
    m_timeout.stop();
    m_bus.send(m_request.createErrorReply(name, messageText));
    m_pending = false;
    m_request = QDBusMessage();
}
