import QtQuick 2.0
import "../../mocks" as Demo

Item {
    id: hub
    visible: false
    property var manager
    property var catalog: null
    property var session: null
    property bool demoMode: false
    readonly property string systemPrompt: session ? session.systemPrompt : ""
    readonly property bool isMock: demoMode
    readonly property var snapshot: demoMode ? demo.snapshot
                                   : session ? session.snapshot : ({ models: manager.models, chats: [] })
    readonly property string activeModelId: demoMode ? demo.activeModelId : session ? session.activeModelId : ""
    readonly property string generatingChatId: demoMode ? demo.generatingChatId
                                            : session ? session.generatingChatId : ""
    readonly property string errorText: demoMode ? demo.errorText : session ? session.errorText : manager.errorText

    function models(installedOnly, query) {
        if (demoMode) return demo.models(installedOnly, query);
        var source = snapshot.models;
        var needle = (query || "").toLowerCase().trim();
        var result = [];
        for (var i = 0; i < source.length; ++i) {
            var model = source[i];
            if (!needle || (model.name + " " + model.sourceName).toLowerCase().indexOf(needle) !== -1)
                result.push(model);
        }
        return result.sort(function(a, b) {
            if (a.pinned !== b.pinned) return a.pinned ? -1 : 1;
            return a.importedAt < b.importedAt ? 1 : a.importedAt > b.importedAt ? -1 : 0;
        });
    }
    function modelById(id) {
        if (demoMode) return demo.modelById(id);
        var source = snapshot.models;
        for (var i = 0; i < source.length; ++i) if (source[i].id === id) return source[i];
        return null;
    }
    function chatsForModel(id) {
        if (demoMode) return demo.chatsForModel(id);
        return snapshot.chats.filter(function(chat) { return chat.modelId === id; });
    }
    function chatById(id) {
        if (demoMode) return demo.chatById(id);
        for (var i = 0; i < snapshot.chats.length; ++i)
            if (snapshot.chats[i].id === id) return snapshot.chats[i];
        return null;
    }
    function contextMessages(id) {
        return demoMode ? demo.contextMessages(id) : session ? session.contextMessages(id) : [];
    }
    function togglePin(id) { return demoMode ? demo.togglePin(id) : manager.togglePin(id); }
    function removeChat(id) {
        return demoMode ? demo.removeChat(id) : session ? session.removeChat(id) : false;
    }
    function removeModel(id) {
        return demoMode ? demo.removeModel(id) : session ? session.removeModel(id) : manager.removeModel(id);
    }
    function startModel(id) { return demoMode ? demo.startModel(id) : session ? session.startModel(id) : false; }
    function stopModel(id) { return demoMode ? demo.stopModel(id) : session ? session.stopModel(id) : false; }
    function installModel(id) { return demoMode && demo.installModel(id); }
    function cancelInstall(id) { return demoMode && demo.cancelInstall(id); }
    function createChat(id) { return demoMode ? demo.createChat(id) : session ? session.createChat(id) : ""; }
    function sendMessage(id, text) {
        return demoMode ? demo.sendMessage(id, text) : session && session.sendMessage(id, text);
    }
    function saveDraft(id, text) {
        return demoMode ? demo.saveDraft(id, text) : session && session.saveDraft(id, text);
    }
    function cancelGeneration(id) {
        return demoMode ? demo.cancelGeneration(id) : session && session.cancelGeneration(id);
    }
    function saveSystemPrompt(text) { return session && session.saveSystemPrompt(text); }
    function apply(action) { return demoMode && demo.apply(action); }

    Demo.MockHub { id: demo }
}
