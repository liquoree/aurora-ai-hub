import QtQuick 2.0
import "../../mocks" as Demo

Item {
    id: hub
    visible: false
    property var manager
    property bool demoMode: false
    readonly property bool isMock: demoMode
    readonly property var snapshot: demoMode ? demo.snapshot : ({ models: manager.models, chats: [] })
    readonly property string activeModelId: demoMode ? demo.activeModelId : ""
    readonly property string generatingChatId: demoMode ? demo.generatingChatId : ""
    readonly property string errorText: demoMode ? demo.errorText : manager.errorText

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
    function chatsForModel(id) { return demoMode ? demo.chatsForModel(id) : []; }
    function chatById(id) { return demoMode ? demo.chatById(id) : null; }
    function contextMessages(id) { return demoMode ? demo.contextMessages(id) : []; }
    function togglePin(id) { return demoMode ? demo.togglePin(id) : manager.togglePin(id); }
    function removeModel(id) { return demoMode ? demo.removeModel(id) : manager.removeModel(id); }
    function startModel(id) { return demoMode && demo.startModel(id); }
    function stopModel(id) { return demoMode && demo.stopModel(id); }
    function installModel(id) { return demoMode && demo.installModel(id); }
    function cancelInstall(id) { return demoMode && demo.cancelInstall(id); }
    function createChat(id) { return demoMode ? demo.createChat(id) : ""; }
    function sendMessage(id, text) { return demoMode && demo.sendMessage(id, text); }
    function saveDraft(id, text) { return demoMode && demo.saveDraft(id, text); }
    function cancelGeneration(id) { return demoMode && demo.cancelGeneration(id); }
    function apply(action) { return demoMode && demo.apply(action); }

    Demo.MockHub { id: demo }
}
