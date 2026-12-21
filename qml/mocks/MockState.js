// демонстрационные данные и переходы состояния; реальных запросов и файлов здесь нет.
function initialState() {
    return {
        models: [
            { id: "demo-light", name: "Лёгкая модель", purpose: "Короткие вопросы и повседневные задачи",
              parameters: "0,5 млрд", size: "400 МБ", memory: "около 1 ГБ", installed: true,
              pinned: true, lastUsed: 2, runtime: "stopped", download: 0, downloading: false, error: "" },
            { id: "demo-helper", name: "Помощник", purpose: "Диалоги и работа с текстом",
              parameters: "1,5 млрд", size: "1 ГБ", memory: "около 2 ГБ", installed: true,
              pinned: false, lastUsed: 1, runtime: "stopped", download: 0, downloading: false, error: "" },
            { id: "demo-editor", name: "Редактор", purpose: "Черновики, сокращение и переформулировка",
              parameters: "3 млрд", size: "2 ГБ", memory: "около 4 ГБ", installed: false,
              pinned: false, lastUsed: 0, runtime: "stopped", download: 0, downloading: false, error: "" }
        ],
        chats: [], activeModelId: "", generation: null, nextId: 1,
        failNextStart: false, failNextDownload: false
    };
}

function findModel(state, id) {
    for (var i = 0; i < state.models.length; ++i) {
        if (state.models[i].id === id) return state.models[i];
    }
    return null;
}

function findChat(state, id) {
    for (var i = 0; i < state.chats.length; ++i) {
        if (state.chats[i].id === id) return state.chats[i];
    }
    return null;
}

function modelList(state, installedOnly, query) {
    var needle = (query || "").toLowerCase().trim();
    var result = state.models.filter(function(model) {
        return (!installedOnly || model.installed)
                && (model.name + " " + model.purpose).toLowerCase().indexOf(needle) !== -1;
    });
    if (installedOnly) {
        result.sort(function(a, b) {
            return Number(b.pinned) - Number(a.pinned) || b.lastUsed - a.lastUsed;
        });
    }
    return result;
}

function chatList(state, modelId) {
    return state.chats.filter(function(chat) {
        return chat.modelId === modelId;
    }).sort(function(a, b) { return b.updatedAt - a.updatedAt; });
}

function contextMessages(state, chatId) {
    var chat = findChat(state, chatId);
    if (!chat) return [];
    return chat.messages.filter(function(message) {
        return message.status === "complete";
    }).map(function(message) { return { role: message.role, content: message.text }; });
}

function endGeneration(state, status) {
    if (!state.generation) return;
    var chat = findChat(state, state.generation.chatId);
    if (chat) chat.messages[chat.messages.length - 1].status = status;
    state.generation = null;
}

function tick(state) {
    state.models.forEach(function(model) {
        if (model.runtime === "starting") {
            if (state.failNextStart) {
                model.runtime = "error";
                model.error = "Тестовая ошибка запуска. Повторите попытку.";
                state.failNextStart = false;
                var chat = state.generation ? findChat(state, state.generation.chatId) : null;
                if (chat && chat.modelId === model.id) endGeneration(state, "failed");
            } else {
                model.runtime = "running";
                state.activeModelId = model.id;
            }
        }
        if (model.downloading) {
            if (state.failNextDownload) {
                model.downloading = false;
                model.error = "Тестовая ошибка загрузки. Повторите попытку.";
                state.failNextDownload = false;
            } else {
                model.download = Math.min(100, model.download + 10);
                if (model.download === 100) {
                    model.downloading = false;
                    model.installed = true;
                }
            }
        }
    });
    if (!state.generation) return;
    var chat = findChat(state, state.generation.chatId);
    var model = findModel(state, chat.modelId);
    if (model.runtime !== "running") return;
    var answer = chat.messages[chat.messages.length - 1];
    state.generation.offset += 8;
    answer.text = state.generation.text.slice(0, state.generation.offset);
    if (state.generation.offset >= state.generation.text.length) endGeneration(state, "complete");
}

function dispatch(previous, action) {
    var state = JSON.parse(JSON.stringify(previous));
    if (action.type === "tick") {
        tick(state);
        return state;
    }
    if (action.type === "failStart" || action.type === "failDownload") {
        state[action.type === "failStart" ? "failNextStart" : "failNextDownload"] = true;
        return state;
    }
    var chat = action.chatId ? findChat(state, action.chatId) : null;
    if (chat && action.modelId && action.modelId !== chat.modelId) {
        throw new Error("Модель чата нельзя изменить.");
    }
    var model = findModel(state, action.modelId || (chat ? chat.modelId : ""));
    if (!model) throw new Error("Модель недоступна.");
    if (action.type === "install") {
        if (model.installed || model.downloading) return previous;
        model.error = "";
        model.download = 0;
        model.downloading = true;
    } else if (action.type === "cancelInstall") {
        model.downloading = false;
        model.download = 0;
    } else {
        if (!model.installed) throw new Error("Сначала добавьте модель.");
        if (action.type === "start") {
            if (model.runtime !== "running") model.runtime = "starting";
            else state.activeModelId = model.id;
            model.error = "";
        } else if (action.type === "stop") {
            model.runtime = "stopped";
            model.error = "";
            if (state.activeModelId === model.id) state.activeModelId = "";
            var generating = state.generation ? findChat(state, state.generation.chatId) : null;
            if (generating && generating.modelId === model.id) endGeneration(state, "cancelled");
        } else if (action.type === "pin") {
            model.pinned = !model.pinned;
        } else if (action.type === "remove") {
            var activeChat = state.generation ? findChat(state, state.generation.chatId) : null;
            if (activeChat && activeChat.modelId === model.id) endGeneration(state, "cancelled");
            if (state.activeModelId === model.id) state.activeModelId = "";
            state.chats = state.chats.filter(function(entry) { return entry.modelId !== model.id; });
            model.installed = false;
            model.pinned = false;
            model.runtime = "stopped";
            model.error = "";
            model.download = 0;
        } else if (action.type === "createChat") {
            state.chats.push({ id: "chat-" + state.nextId++, modelId: model.id,
                               title: "Новый чат", updatedAt: action.now, messages: [], draft: "" });
            model.lastUsed = action.now;
        } else if (action.type === "removeChat") {
            if (!chat) throw new Error("Чат недоступен.");
            if (state.generation && state.generation.chatId === chat.id) endGeneration(state, "cancelled");
            state.chats = state.chats.filter(function(entry) { return entry.id !== chat.id; });
        } else if (action.type === "draft") {
            if (!chat) throw new Error("Чат недоступен.");
            chat.draft = action.text;
        } else if (action.type === "send") {
            if (!chat) throw new Error("Чат недоступен.");
            if (state.generation) throw new Error("Сначала остановите текущий ответ.");
            var text = (action.text || "").trim();
            if (!text) throw new Error("Введите сообщение.");
            if (!chat.messages.length) chat.title = text.length > 42 ? text.slice(0, 42) + "…" : text;
            chat.messages.push({ role: "user", text: text, status: "complete" });
            chat.messages.push({ role: "assistant", text: "", status: "generating" });
            chat.draft = "";
            chat.updatedAt = action.now;
            model.lastUsed = action.now;
            model.error = "";
            if (model.runtime !== "running") model.runtime = "starting";
            state.generation = { chatId: chat.id, offset: 0,
                text: "Это демонстрационный ответ для проверки интерфейса. "
                      + "Реальная модель не подключена. Каждый чат имеет собственную историю." };
        } else if (action.type === "cancelGeneration") {
            if (state.generation && state.generation.chatId === action.chatId) {
                endGeneration(state, "cancelled");
            }
        } else {
            throw new Error("Неизвестное действие.");
        }
    }
    return state;
}
