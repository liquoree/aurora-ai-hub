import QtQuick 2.0
import "MockState.js" as State

Item {
    id: hub
    visible: false

    readonly property bool isMock: true
    property var snapshot: State.initialState()
    readonly property string activeModelId: snapshot.activeModelId
    readonly property string generatingChatId: snapshot.generation ? snapshot.generation.chatId : ""
    property string errorText: ""

    function modelById(id) { return State.findModel(snapshot, id); }
    function chatById(id) { return State.findChat(snapshot, id); }
    function models(installedOnly, query) { return State.modelList(snapshot, installedOnly, query); }
    function chatsForModel(id) { return State.chatList(snapshot, id); }
    function contextMessages(id) { return State.contextMessages(snapshot, id); }

    function apply(action) {
        errorText = "";
        try {
            action.now = Date.now();
            snapshot = State.dispatch(snapshot, action);
            return true;
        } catch (error) {
            errorText = error.message;
            return false;
        }
    }

    function startModel(id) { return apply({ type: "start", modelId: id }); }
    function stopModel(id) { return apply({ type: "stop", modelId: id }); }
    function installModel(id) { return apply({ type: "install", modelId: id }); }
    function cancelInstall(id) { return apply({ type: "cancelInstall", modelId: id }); }
    function togglePin(id) { return apply({ type: "pin", modelId: id }); }
    function removeModel(id) { return apply({ type: "remove", modelId: id }); }
    function removeChat(id) { return apply({ type: "removeChat", chatId: id }); }
    function sendMessage(id, text) { return apply({ type: "send", chatId: id, text: text }); }
    function saveDraft(id, text) { return apply({ type: "draft", chatId: id, text: text }); }
    function cancelGeneration(id) { return apply({ type: "cancelGeneration", chatId: id }); }
    function createChat(id) {
        if (!apply({ type: "createChat", modelId: id })) return "";
        return snapshot.chats[snapshot.chats.length - 1].id;
    }

    Timer {
        interval: 180
        repeat: true
        running: hub.snapshot.generation !== null || hub.snapshot.models.some(function(model) {
            return model.runtime === "starting" || model.downloading;
        })
        onTriggered: hub.snapshot = State.dispatch(hub.snapshot, { type: "tick" })
    }
}
