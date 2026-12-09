import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/components" as Shared
import "../../shared/style" as Style

Column {
    id: composer
    property var hub
    property string chatId
    property string modelId
    property real availableHeight: 400
    property var chat: hub ? hub.chatById(chatId) : null
    property var currentModel: hub ? hub.modelById(modelId) : null
    property bool validChat: chat !== null && chat.modelId === modelId
    property bool generating: hub && hub.generatingChatId === chatId
    property bool otherGenerating: hub && hub.generatingChatId.length > 0 && !generating
    signal messageSent()

    spacing: Style.AppStyle.paddingSmall

    Shared.Notice {
        visible: text.length > 0
        text: composer.hub ? composer.hub.errorText : ""
        color: Style.AppStyle.negative
    }
    Shared.Notice {
        visible: composer.currentModel && composer.currentModel.error.length > 0
        text: composer.currentModel ? composer.currentModel.error : ""
        color: Style.AppStyle.negative
    }
    Shared.Notice {
        visible: composer.otherGenerating
        text: qsTr("В другом чате создаётся ответ. Дождитесь завершения или остановите его там.")
    }
    Shared.Notice {
        visible: composer.currentModel && composer.currentModel.runtime !== "running"
                 && !composer.generating && input.text.trim().length > 0
        text: qsTr("Модель запустится при отправке.")
    }
    Rectangle {
        id: editorFrame
        width: parent.width
        height: Math.max(input.height, sendButton.height) + 2 * Style.AppStyle.paddingSmall
        radius: Style.AppStyle.paddingMedium
        color: Style.AppStyle.surface
        border.color: Style.AppStyle.border

        TextArea {
            id: input
            x: Style.AppStyle.paddingSmall
            y: Style.AppStyle.paddingSmall
            width: parent.width - 2 * Style.AppStyle.paddingSmall
            height: Math.min(implicitHeight, Math.max(Style.AppStyle.itemSizeExtraSmall,
                                                       composer.availableHeight * 0.22))
            enabled: composer.validChat
            placeholderText: qsTr("Сообщение")
            labelVisible: false
            background: null
            textMargin: Style.AppStyle.paddingSmall
            font.pixelSize: Style.AppStyle.fontSizeSmall
            color: Style.AppStyle.text
            placeholderColor: Style.AppStyle.secondary
            cursorColor: Style.AppStyle.accent
            text: composer.validChat ? composer.chat.draft : ""
            onTextChanged: {
                if (composer.validChat && text !== composer.chat.draft) composer.hub.saveDraft(composer.chatId, text);
            }
            rightItem: Shared.SendButton {
                id: sendButton
                generating: composer.generating
                enabled: composer.validChat && (composer.generating
                         || (!composer.otherGenerating && input.text.trim().length > 0))
                accessibleText: composer.generating ? qsTr("Остановить ответ")
                                : composer.currentModel && composer.currentModel.runtime === "running"
                                ? qsTr("Отправить сообщение") : qsTr("Запустить модель и отправить сообщение")
                onClicked: {
                    if (composer.generating) composer.hub.cancelGeneration(composer.chatId);
                    else if (composer.hub.sendMessage(composer.chatId, input.text)) {
                        input.text = "";
                        composer.messageSent();
                    }
                }
            }
        }
    }
}
