import QtQuick 2.0
import QtTest 1.1
import "../../qml/mocks" as Data
import "../../qml/mocks/MockState.js" as State

TestCase {
    name: "MockHub"

    Data.MockHub { id: hub }
    property var lightView: hub.modelById("demo-light")
    property var installedView: hub.models(true, "")
    property var chatView: hub.chatById("chat-1")

    function init() {
        hub.snapshot = State.initialState();
        hub.errorText = "";
    }

    function test_runtime_and_activation() {
        verify(hub.startModel("demo-light"));
        compare(hub.modelById("demo-light").runtime, "starting");
        compare(lightView.runtime, "starting");
        compare(hub.activeModelId, "");
        tryVerify(function() { return hub.modelById("demo-light").runtime === "running"; }, 2000);
        compare(hub.activeModelId, "demo-light");
        compare(hub.chatsForModel("demo-light").length, 0);
        verify(hub.stopModel("demo-light"));
        compare(hub.activeModelId, "");
    }

    function test_chat_stream_and_cancel() {
        var first = hub.createChat("demo-light");
        var second = hub.createChat("demo-light");
        verify(hub.saveDraft(second, "черновик"));
        verify(hub.sendMessage(first, "привет"));
        tryVerify(function() { return hub.chatById(first).messages[1].text.length > 0; }, 2000);
        compare(hub.activeModelId, "demo-light");
        verify(hub.cancelGeneration(first));
        compare(hub.generatingChatId, "");
        compare(hub.chatById(first).messages[1].status, "cancelled");
        compare(chatView.messages[1].status, "cancelled");
        compare(hub.chatById(second).messages.length, 0);
        compare(hub.chatById(second).draft, "черновик");
    }

    function test_download_and_error() {
        verify(!hub.startModel("demo-editor"));
        verify(hub.errorText.length > 0);
        verify(hub.installModel("demo-editor"));
        tryVerify(function() { return hub.modelById("demo-editor").installed; }, 4000);
        compare(hub.models(true, "").length, 3);
        compare(installedView.length, 3);
        compare(hub.errorText, "");
    }
}
