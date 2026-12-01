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
        spacing: Theme.paddingSmall
        model: messageModel
        header: Column {
            width: messages.width
            spacing: Theme.paddingSmall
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
        }
        delegate: Item {
            width: messages.width
            height: bubble.height

            Rectangle {
                id: bubble
                x: Theme.horizontalPageMargin + (model.role === "user" ? Theme.paddingLarge : 0)
                width: parent.width - 2 * Theme.horizontalPageMargin - Theme.paddingLarge
                height: bubbleContent.height + 2 * Theme.paddingMedium
                radius: Theme.paddingLarge
                color: model.role === "user" ? Style.AppStyle.accent : Style.AppStyle.surface

                Column {
                    id: bubbleContent
                    x: Theme.paddingMedium
                    y: Theme.paddingMedium
                    width: parent.width - 2 * Theme.paddingMedium
                    spacing: Theme.paddingSmall
                    Label {
                        text: model.role === "user" ? qsTr("Вы") : view.hub.isMock ? qsTr("Помощник · демо") : qsTr("Помощник")
                        font.pixelSize: Theme.fontSizeExtraSmall
                        font.bold: true
                        color: model.role === "user" ? Style.AppStyle.accentText : Style.AppStyle.accent
                    }
                    Label {
                        width: parent.width
                        text: model.text.length ? model.text : model.status === "generating"
                              ? qsTr("Подготовка ответа…") : qsTr("Ответ не получен")
                        textFormat: Text.PlainText
                        wrapMode: Text.WordWrap
                        color: model.role === "user" ? Style.AppStyle.accentText : Style.AppStyle.text
                    }
                    Label {
                        visible: model.status === "cancelled" || model.status === "failed"
                        width: parent.width
                        text: model.status === "failed" ? qsTr("Не удалось ответить. Отправьте сообщение ещё раз.")
                                                       : qsTr("Ответ остановлен")
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.fontSizeExtraSmall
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
            margins: Theme.paddingSmall
        }
        hub: view.hub
        modelId: view.modelId
        chatId: view.chatId
        availableHeight: view.height
        onMessageSent: messages.positionViewAtEnd()
    }
}
