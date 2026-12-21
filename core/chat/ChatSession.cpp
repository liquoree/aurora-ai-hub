#include "ChatSession.h"
#include "ChatStore.h"
#include "../models/ModelManager.h"
#include "../runtime/RuntimeManager.h"
#include <QSettings>

ChatSession::ChatSession(ModelManager *models, LlamaRuntimeManager *runtime, ChatStore *store, QObject *parent)
    : QObject(parent), m_models(models), m_runtime(runtime), m_store(store)
{
    const QString defaultPrompt = QStringLiteral(
        "Ты — локальный помощник в Aurora AI Hub. Отвечай на языке пользователя. "
        "Сначала дай прямой ответ, обычно в 1–4 предложениях. Не показывай внутренние рассуждения "
        "и не повторяй вопрос. Не выдумывай факты: если не уверен, скажи об этом или задай уточняющий вопрос. "
        "Перечисляй шаги или приводи код только когда это помогает ответу. "
        "Используй Markdown для списков, заголовков и блоков кода, когда это уместно.");
    QSettings settings;
    m_systemPrompt = settings.value(QStringLiteral("chat/systemPrompt"), defaultPrompt).toString();

    m_render.setInterval(40);
    m_render.setSingleShot(true);
    m_checkpoint.setInterval(500);
    m_draftTimer.setSingleShot(true);
    m_draftTimer.setInterval(400);
    connect(&m_draftTimer, &QTimer::timeout, this, &ChatSession::flushDrafts);
    connect(&m_render, &QTimer::timeout, this, &ChatSession::changed);
    connect(&m_checkpoint, &QTimer::timeout, this, [this]() {
        if (!m_messageId.isEmpty() && !m_store->updateReply(m_messageId, m_text, QStringLiteral("generating")))
            m_client.interrupt(m_store->errorText());
    });
    connect(models, &ModelManager::modelsChanged, this, &ChatSession::changed);
    connect(models, &ModelManager::messageChanged, this, &ChatSession::changed);
    connect(store, &ChatStore::changed, this, &ChatSession::changed);
    connect(models, &ModelManager::verificationFinished, this, [this](const QString &id, bool success) {
        if (id != m_pendingStart) return;
        m_pendingStart.clear();
        if (!success) {
            m_modelErrors[id] = m_models->errorText().isEmpty()
                    ? tr("Проверка модели отменена.") : m_models->errorText();
            fail(m_modelErrors.value(id));
            finishReply(QStringLiteral("failed"), m_error);
        } else {
            const QVariantMap row = model(id);
            if (!m_runtime->start(id, row.value(QStringLiteral("filePath")).toString())) {
                fail(m_runtime->errorText());
                finishReply(QStringLiteral("failed"), m_error);
            }
        }
        emit changed();
    });
    connect(runtime, &LlamaRuntimeManager::changed, this, [this]() {
        if (m_runtime->state() == QStringLiteral("running")) {
            if (m_firstResponsePendingModelId != m_runtime->modelId())
                m_firstResponsePendingModelId = m_runtime->modelId();
        } else if (m_runtime->state() == QStringLiteral("stopped")
                   || m_runtime->state() == QStringLiteral("error")) {
            if (m_firstResponsePendingModelId == m_runtime->modelId())
                m_firstResponsePendingModelId.clear();
        }
        emit changed();
        if (m_generating.isEmpty()) return;
        if (m_runtime->state() == QStringLiteral("running")) beginGeneration();
        else if (m_runtime->state() == QStringLiteral("error") || m_runtime->state() == QStringLiteral("stopped")) {
            if (m_client.busy()) m_client.interrupt(m_runtime->errorText());
            else finishReply(QStringLiteral("failed"), m_runtime->errorText());
        }
    });
    connect(&m_client, &AiClient::fragment, this, [this](const QString &text) {
        if (m_firstResponsePendingModelId == m_runtime->modelId())
            m_firstResponsePendingModelId.clear();
        m_text += text;
        if (!m_render.isActive()) m_render.start();
    });
    connect(&m_client, &AiClient::finished, this, &ChatSession::finishReply);
}

ChatSession::~ChatSession()
{
    flushDrafts();
    m_client.cancel();
    if (!m_generating.isEmpty()) finishReply(QStringLiteral("cancelled"), QString());
}

QVariantMap ChatSession::model(const QString &id) const
{
    for (const QVariant &entry : m_models->models())
        if (entry.toMap().value(QStringLiteral("id")).toString() == id) return entry.toMap();
    return QVariantMap();
}

QString ChatSession::activeModelId() const
{
    return m_runtime->state() == QStringLiteral("running") ? m_runtime->modelId() : QString();
}

QString ChatSession::errorText() const
{
    if (!m_error.isEmpty()) return m_error;
    if (!m_store->errorText().isEmpty()) return m_store->errorText();
    return m_models->errorText();
}

QVariantMap ChatSession::snapshot() const
{
    const ModelMemory::Snapshot deviceMemory = ModelMemory::systemMemory();
    QVariantList models = m_models->models();
    for (QVariant &entry : models) {
        QVariantMap row = entry.toMap();
        const QString id = row.value(QStringLiteral("id")).toString();
        const QVariantMap memory = ModelMemory::assess(row.value(QStringLiteral("sizeBytes")).toString().toLongLong(), deviceMemory);
        row.insert(QStringLiteral("memory"), memory.value(QStringLiteral("estimateText")));
        row.insert(QStringLiteral("memoryAssessment"), memory);
        const QString state = m_modelErrors.contains(id) ? QStringLiteral("error")
                : id == m_pendingStart ? QStringLiteral("checking")
                : id == m_runtime->modelId() ? m_runtime->state() : QStringLiteral("stopped");
        row.insert(QStringLiteral("runtime"), state);
        row.insert(QStringLiteral("firstResponsePending"), id == m_firstResponsePendingModelId);
        row.insert(QStringLiteral("plainCompletion"),
                   state == QStringLiteral("running") && !m_runtime->hasChatTemplate());
        if (state == QStringLiteral("error")) row.insert(QStringLiteral("error"), m_runtime->errorText());
        if (m_modelErrors.contains(id)) row.insert(QStringLiteral("error"), m_modelErrors.value(id));
        entry = row;
    }
    QVariantList chats = m_store->chats();
    for (QVariant &entry : chats) {
        QVariantMap chat = entry.toMap();
        const QString chatId = chat.value(QStringLiteral("id")).toString();
        if (m_drafts.contains(chatId)) {
            chat.insert(QStringLiteral("draft"), m_drafts.value(chatId));
            entry = chat;
        }
        if (chat.value(QStringLiteral("id")).toString() != m_generating) continue;
        QVariantList messages = chat.value(QStringLiteral("messages")).toList();
        if (!messages.isEmpty()) {
            QVariantMap message = messages.last().toMap();
            message.insert(QStringLiteral("text"), m_text);
            messages.last() = message;
        }
        chat.insert(QStringLiteral("messages"), messages);
        entry = chat;
    }
    return {{QStringLiteral("models"), models}, {QStringLiteral("chats"), chats}};
}

bool ChatSession::fail(const QString &error)
{
    m_error = error;
    emit changed();
    return false;
}

bool ChatSession::startModel(const QString &id)
{
    const QVariantMap row = model(id);
    if (row.isEmpty() || !row.value(QStringLiteral("available")).toBool())
        return fail(tr("Файл модели недоступен. Повторите импорт."));
    if (activeModelId() == id) return true;
    if (!m_pendingStart.isEmpty() || m_runtime->state() == QStringLiteral("starting")
            || m_runtime->state() == QStringLiteral("running") || m_runtime->state() == QStringLiteral("stopping"))
        return fail(tr("Сначала остановите текущую модель. Одновременно доступен один движок."));
    m_error.clear();
    m_modelErrors.remove(id);
    m_pendingStart = id;
    if (!m_models->verifyModel(id)) {
        m_pendingStart.clear();
        return fail(tr("Не удалось начать проверку модели. Дождитесь окончания импорта."));
    }
    emit changed();
    return true;
}

bool ChatSession::stopModel(const QString &id)
{
    if (m_pendingStart == id) {
        m_pendingStart.clear();
        m_models->cancelImport();
        if (!m_generating.isEmpty()) cancelGeneration(m_generating);
        emit changed();
        return true;
    }
    if (m_runtime->modelId() != id) return false;
    if (!m_generating.isEmpty()) cancelGeneration(m_generating);
    m_runtime->stop();
    return true;
}

QString ChatSession::createChat(const QString &modelId)
{
    if (model(modelId).isEmpty()) return QString();
    const QString id = m_store->create(modelId);
    if (id.isEmpty()) fail(m_store->errorText());
    return id;
}

bool ChatSession::saveDraft(const QString &chatId, const QString &text)
{
    if (text.size() > 16000) return fail(tr("Черновик слишком длинный (не более 16000 символов)."));
    if (m_store->chat(chatId).isEmpty()) return false;
    m_drafts.insert(chatId, text);
    m_draftTimer.start();
    emit changed();
    return true;
}

void ChatSession::flushDrafts()
{
    for (const QString &id : m_drafts.keys()) {
        if (m_store->saveDraft(id, m_drafts.value(id))) m_drafts.remove(id);
        else fail(m_store->errorText());
    }
}

bool ChatSession::sendMessage(const QString &chatId, const QString &text)
{
    const QString input = text.trimmed();
    const QVariantMap chat = m_store->chat(chatId);
    const QString id = chat.value(QStringLiteral("modelId")).toString();
    if (chat.isEmpty() || input.isEmpty() || !m_generating.isEmpty()) return false;
    if (input.size() > 16000) return fail(tr("Сообщение слишком длинное (не более 16000 символов)."));
    if (model(id).isEmpty()) return fail(tr("Модель этого чата удалена."));
    if (!activeModelId().isEmpty() && activeModelId() != id)
        return fail(tr("Остановите другую модель перед отправкой сообщения."));
    m_error.clear();
    m_text.clear();
    m_drafts.remove(chatId);
    m_messageId = m_store->beginReply(chatId, input);
    if (m_messageId.isEmpty()) return fail(m_store->errorText());
    m_generating = chatId;
    emit changed();
    if (activeModelId() == id) beginGeneration();
    else if (!startModel(id)) finishReply(QStringLiteral("failed"), m_error);
    return true;
}

bool ChatSession::saveSystemPrompt(const QString &prompt)
{
    if (prompt.size() > 4000) return fail(tr("Системный промпт слишком длинный (не более 4000 символов)."));
    const QString value = prompt.trimmed();
    QSettings settings;
    settings.setValue(QStringLiteral("chat/systemPrompt"), value);
    settings.sync();
    if (settings.status() != QSettings::NoError) return fail(tr("Не удалось сохранить системный промпт."));
    m_systemPrompt = value;
    m_error.clear();
    emit changed();
    return true;
}

void ChatSession::beginGeneration()
{
    if (m_client.busy() || m_generating.isEmpty()) return;
    const QString id = m_store->chat(m_generating).value(QStringLiteral("modelId")).toString();
    if (activeModelId() != id) return;
    if (!m_client.generate(m_runtime->endpoint(), m_runtime->apiKey(), contextMessages(m_generating),
                           m_runtime->hasChatTemplate(), m_runtime->contextSize(),
                           0, 0.7)) {
        finishReply(QStringLiteral("failed"), tr("Не удалось начать генерацию."));
        return;
    }
    m_checkpoint.start();
}

void ChatSession::finishReply(const QString &status, const QString &error)
{
    if (m_generating.isEmpty()) return;
    m_checkpoint.stop();
    m_render.stop();
    const QString messageId = m_messageId, text = m_text;
    m_generating.clear();
    m_messageId.clear();
    m_text.clear();
    if (!error.isEmpty()) m_error = error;
    if (!m_store->updateReply(messageId, text, status)) m_error = m_store->errorText();
    emit changed();
}

bool ChatSession::cancelGeneration(const QString &chatId)
{
    if (m_generating != chatId || chatId.isEmpty()) return false;
    if (m_client.busy()) m_client.cancel();
    else finishReply(QStringLiteral("cancelled"), QString());
    return true;
}

bool ChatSession::removeChat(const QString &chatId)
{
    if (chatId.isEmpty() || m_store->chat(chatId).isEmpty()) return false;
    if (m_generating == chatId) cancelGeneration(chatId);
    m_drafts.remove(chatId);
    if (!m_store->removeChat(chatId)) return fail(m_store->errorText());
    m_error.clear();
    emit changed();
    return true;
}

bool ChatSession::removeModel(const QString &id)
{
    if (id == m_pendingStart || (id == m_runtime->modelId() && m_runtime->state() != QStringLiteral("stopped")
                                && m_runtime->state() != QStringLiteral("error")))
        return fail(tr("Остановите модель перед удалением."));
    const bool removed = m_models->removeModel(id);
    if (removed || model(id).isEmpty()) {
        for (const QVariant &entry : m_store->chats())
            if (entry.toMap().value(QStringLiteral("modelId")).toString() == id)
                m_drafts.remove(entry.toMap().value(QStringLiteral("id")).toString());
        if (!m_store->removeModel(id)) return fail(m_store->errorText());
    }
    return removed;
}

QVariantList ChatSession::contextMessages(const QString &id) const
{
    QVariantList messages = m_store->context(id);
    if (!m_systemPrompt.trimmed().isEmpty())
        messages.prepend(QVariantMap{{QStringLiteral("role"), QStringLiteral("system")},
                                     {QStringLiteral("content"), m_systemPrompt}});
    return messages;
}
