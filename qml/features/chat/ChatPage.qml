import QtQuick 2.0
import Sailfish.Silica 1.0

import "../../shared/components" as Shared

Shared.AppPage {
    id: page
    property var hub
    property string modelId
    property string chatId

    ChatView {
        anchors.fill: parent
        hub: page.hub
        modelId: page.modelId
        chatId: page.chatId
    }
}
