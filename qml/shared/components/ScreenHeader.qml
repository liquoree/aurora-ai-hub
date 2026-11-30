import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Item {
    id: header
    property string title
    property string subtitle
    property bool backVisible: false
    property bool settingsVisible: false
    signal backRequested()
    signal settingsRequested()

    width: parent.width
    height: Math.max(labels.height, Theme.itemSizeSmall) + 2 * Theme.paddingSmall

    BackgroundItem {
        id: back
        visible: header.backVisible
        x: Theme.paddingSmall
        y: Theme.paddingSmall
        width: Theme.itemSizeSmall
        height: Theme.itemSizeSmall
        Accessible.name: qsTr("Назад")
        onClicked: header.backRequested()
        Label {
            anchors.centerIn: parent
            text: "‹"
            font.pixelSize: Theme.fontSizeExtraLarge
            color: Style.AppStyle.text
        }
    }
    Column {
        id: labels
        x: header.backVisible ? back.x + back.width : Theme.horizontalPageMargin
        y: Theme.paddingSmall
        width: parent.width - x - Theme.horizontalPageMargin
               - (header.settingsVisible ? settings.width + Theme.paddingMedium : 0)
        spacing: Theme.paddingSmall
        Label {
            width: parent.width
            text: header.title
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontSizeLarge
            font.bold: true
            color: Style.AppStyle.text
        }
        Label {
            width: parent.width
            visible: text.length > 0
            text: header.subtitle
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Style.AppStyle.secondary
        }
    }
    BackgroundItem {
        id: settings
        visible: header.settingsVisible
        anchors { right: parent.right; rightMargin: Theme.horizontalPageMargin }
        y: Theme.paddingSmall
        width: Theme.itemSizeSmall
        height: width
        Accessible.name: qsTr("Настройки")
        onClicked: header.settingsRequested()
        Rectangle {
            anchors.centerIn: parent
            width: Theme.itemSizeExtraSmall
            height: width
            radius: width / 2
            color: settings.down ? Style.AppStyle.raised : Style.AppStyle.surface
            border.color: Style.AppStyle.border
        }
        Label {
            anchors.centerIn: parent
            text: "•••"
            font.pixelSize: Theme.fontSizeSmall
            color: Style.AppStyle.text
        }
    }
}
