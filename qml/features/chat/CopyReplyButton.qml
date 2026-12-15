import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/style" as Style

BackgroundItem {
    id: control
    property bool copied: false
    signal copyRequested()

    width: content.width + 2 * Style.AppStyle.paddingSmall
    height: Style.AppStyle.itemSizeExtraSmall
    Accessible.name: copied ? qsTr("Скопировано") : qsTr("Копировать ответ")
    Accessible.role: Accessible.Button

    Row {
        id: content
        anchors.centerIn: parent
        spacing: Style.AppStyle.paddingSmall

        Item {
            width: Style.AppStyle.fontSizeMedium
            height: width

            Rectangle {
                x: parent.width * 0.12
                y: parent.height * 0.08
                width: parent.width * 0.62
                height: parent.height * 0.68
                radius: 4
                color: "transparent"
                border.color: control.copied ? Style.AppStyle.positive : Style.AppStyle.secondary
                border.width: 2
                visible: !control.copied
            }
            Rectangle {
                x: parent.width * 0.3
                y: parent.height * 0.27
                width: parent.width * 0.62
                height: parent.height * 0.68
                radius: 4
                color: Style.AppStyle.surface
                border.color: Style.AppStyle.secondary
                border.width: 2
                visible: !control.copied
            }
            Label {
                anchors.centerIn: parent
                visible: control.copied
                text: "✓"
                font.pixelSize: Style.AppStyle.fontSizeMedium
                color: Style.AppStyle.positive
            }
        }
        Label {
            visible: control.copied
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Скопировано")
            font.pixelSize: Style.AppStyle.fontSizeExtraSmall
            color: Style.AppStyle.positive
        }
    }

    Timer {
        id: resetTimer
        interval: 1800
        onTriggered: control.copied = false
    }
    onClicked: {
        copyRequested();
        copied = true;
        resetTimer.restart();
    }
}
