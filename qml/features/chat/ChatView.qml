import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/components" as Shared
import "../../shared/style" as Style

Item {
    id: view
    property var hub
    property string chatId
    property string modelId
    property var chat: hub ? hub.chatById(chatId) : null
    property var currentModel: hub ? hub.modelById(modelId) : null
    property bool validChat: chat !== null && chat.modelId === modelId
    property string renderedChatId: ""

    function copyReply(text) {
        clipboardText.text = text;
        clipboardText.selectAll();
        clipboardText.copy();
        clipboardText.deselect();
        clipboardText.text = "";
    }

    TextEdit {
        id: clipboardText
        visible: false
        textFormat: TextEdit.PlainText
    }

    function refreshMessages() {
        var followTail = messages.atYEnd || messageModel.count === 0;
        if (renderedChatId !== chatId) {
            messageModel.clear();
            renderedChatId = chatId;
            followTail = true;
        }
        var entries = validChat ? chat.messages : [];
        while (messageModel.count > entries.length) messageModel.remove(messageModel.count - 1);
        for (var i = 0; i < entries.length; ++i) {
            if (i >= messageModel.count) messageModel.append(entries[i]);
            else {
                if (messageModel.get(i).text !== entries[i].text) {
                    messageModel.setProperty(i, "text", entries[i].text);
                }
                if (messageModel.get(i).status !== entries[i].status) {
                    messageModel.setProperty(i, "status", entries[i].status);
                }
            }
        }
        if (followTail) followTimer.restart();
    }

    Component.onCompleted: refreshMessages()
    ListModel { id: messageModel }
    Connections {
        target: view.hub
        onSnapshotChanged: view.refreshMessages()
    }
    Timer {
        id: followTimer
        interval: 0
        onTriggered: messages.positionViewAtEnd()
    }

    SilicaListView {
        id: messages
        anchors { top: parent.top; left: parent.left; right: parent.right; bottom: composer.top }
        clip: true
        spacing: Style.AppStyle.paddingSmall
        model: messageModel
        footer: Item {
            width: messages.width
            height: Style.AppStyle.itemSizeMedium
        }
        header: Column {
            width: messages.width
            spacing: Style.AppStyle.paddingSmall
            Shared.ScreenHeader {
                title: view.validChat ? view.chat.title : qsTr("Чат недоступен")
                subtitle: view.currentModel ? view.currentModel.name + (view.hub.isMock ? qsTr(" · демо") : "") : ""
                backVisible: true
                onBackRequested: pageStack.pop()
            }
            Shared.Notice {
                visible: view.validChat && view.chat.messages.length === 0
                text: qsTr("Напишите сообщение. Этот диалог связан только с выбранной моделью.")
            }
            Shared.Notice {
                visible: view.validChat && view.hub.generatingChatId === view.chatId
                         && view.currentModel && view.currentModel.firstResponsePending
                text: qsTr("Первый ответ после запуска модели может занять больше времени.")
            }
        }
        delegate: Item {
            width: messages.width
            height: bubble.height

            Rectangle {
                id: bubble
                x: Style.AppStyle.horizontalPageMargin + (model.role === "user" ? Style.AppStyle.paddingLarge : 0)
                width: parent.width - 2 * Style.AppStyle.horizontalPageMargin - Style.AppStyle.paddingLarge
                height: bubbleContent.height + 2 * Style.AppStyle.paddingMedium
                radius: Style.AppStyle.paddingLarge
                color: model.role === "user" ? Style.AppStyle.accent : Style.AppStyle.surface

                Column {
                    id: bubbleContent
                    x: Style.AppStyle.paddingMedium
                    y: Style.AppStyle.paddingMedium
                    width: parent.width - 2 * Style.AppStyle.paddingMedium
                    spacing: Style.AppStyle.paddingSmall
                    Label {
                        text: model.role === "user" ? qsTr("Вы")
                              : view.hub.isMock ? qsTr("Помощник · демо") : qsTr("Помощник")
                        font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                        font.bold: true
                        color: model.role === "user" ? Style.AppStyle.accentText : Style.AppStyle.accent
                    }
                    MarkdownText {
                        width: parent.width
                        sourceText: model.text.length ? model.text : model.status === "generating"
                                    ? qsTr("Подготовка ответа…") : qsTr("Ответ не получен")
                        markdown: model.role === "assistant"
                        streaming: model.status === "generating"
                        textColor: model.role === "user" ? Style.AppStyle.accentText : Style.AppStyle.text
                    }
                    CopyReplyButton {
                        visible: model.role === "assistant" && model.status === "complete" && model.text.length > 0
                        onCopyRequested: view.copyReply(model.text)
                    }
                    Label {
                        visible: model.status === "cancelled" || model.status === "failed"
                        width: parent.width
                        text: model.status === "failed" ? qsTr("Не удалось ответить. Отправьте сообщение ещё раз.")
                                                       : qsTr("Ответ остановлен")
                        wrapMode: Text.WordWrap
                        font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                        color: Style.AppStyle.secondary
                    }
                }
            }
        }
        VerticalScrollDecorator { }
    }

    ChatComposer {
        id: composer
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: Style.AppStyle.paddingSmall
        }
        hub: view.hub
        modelId: view.modelId
        chatId: view.chatId
        availableHeight: view.height
        onMessageSent: messages.positionViewAtEnd()
    }
}
