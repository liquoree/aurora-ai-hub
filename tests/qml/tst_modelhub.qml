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
    function init() {
        hub.demoMode = false;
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
}
