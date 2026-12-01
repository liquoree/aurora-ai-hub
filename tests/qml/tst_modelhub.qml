import QtQuick 2.0
import QtTest 1.0
import "../../qml/features/models" as Models

TestCase {
    name: "ModelHub"
    QtObject {
        id: manager
        property var models: []
        property string errorText: ""
        function togglePin(id) { return id === "real"; }
        function removeModel(id) { models = []; return true; }
    }
    Models.ModelHub { id: hub; manager: manager }
    QtObject {
        id: session
        property var snapshot: ({ models: [], chats: [] })
        property string activeModelId: ""
        property string generatingChatId: ""
        property string errorText: ""
        function startModel(id) { activeModelId = id; return true; }
        function stopModel(id) { activeModelId = ""; return true; }
        function createChat(id) { return "chat-" + id; }
        function sendMessage(id, text) { generatingChatId = id; return text.length > 0; }
        function saveDraft(id, text) { return true; }
        function cancelGeneration(id) { generatingChatId = ""; return true; }
        function contextMessages(id) { return [{ role: "user", content: "hello" }]; }
    }
    function init() {
        hub.demoMode = false;
        hub.session = null;
        manager.models = [{ id: "real", name: "stories260K", sourceName: "stories.gguf",
                              pinned: false, importedAt: "2026-12-01T10:00:00Z", imported: true }];
    }
    function test_real_list_is_reactive() {
        verify(!hub.isMock);
        compare(hub.models(true, "").length, 1);
        compare(hub.modelById("real").name, "stories260K");
        compare(hub.models(true, "STORIES").length, 1);
        compare(hub.models(true, "missing").length, 0);
        manager.models = [];
        compare(hub.models(true, "").length, 0);
        compare(hub.modelById("real"), null);
    }
    function test_runtime_is_not_simulated_for_real_models() {
        verify(!hub.startModel("real"));
        compare(hub.createChat("real"), "");
        compare(hub.chatsForModel("real").length, 0);
        verify(hub.togglePin("real"));
        verify(hub.removeModel("real"));
        compare(hub.models(true, "").length, 0);
    }
    function test_demo_is_separate() {
        hub.demoMode = true;
        verify(hub.isMock);
        verify(hub.models(true, "").length > 1);
        compare(hub.modelById("real"), null);
        hub.demoMode = false;
        compare(hub.models(true, "").length, 1);
        compare(hub.modelById("real").id, "real");
    }
    function test_live_session_routes_commands_and_updates() {
        session.snapshot = { models: manager.models,
                             chats: [{ id: "chat-real", modelId: "real", messages: [], draft: "hello" }] };
        session.activeModelId = "";
        session.generatingChatId = "";
        hub.session = session;
        compare(hub.chatsForModel("real").length, 1);
        compare(hub.chatById("chat-real").draft, "hello");
        verify(hub.startModel("real"));
        compare(hub.activeModelId, "real");
        compare(hub.createChat("real"), "chat-real");
        verify(hub.sendMessage("chat-real", "hello"));
        compare(hub.generatingChatId, "chat-real");
        compare(hub.contextMessages("chat-real")[0].content, "hello");
        verify(hub.cancelGeneration("chat-real"));
        compare(hub.generatingChatId, "");
        verify(hub.stopModel("real"));
        compare(hub.activeModelId, "");
        hub.demoMode = true;
        compare(hub.chatById("chat-real"), null);
    }
}
