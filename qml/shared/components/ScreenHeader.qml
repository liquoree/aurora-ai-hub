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
    height: Math.max(labels.height, Style.AppStyle.itemSizeSmall) + 2 * Style.AppStyle.paddingSmall

    BackgroundItem {
        id: back
        visible: header.backVisible
        x: Style.AppStyle.paddingSmall
        y: labels.y + (titleLabel.height - height) / 2
        width: Style.AppStyle.itemSizeSmall
        height: Style.AppStyle.itemSizeSmall
        Accessible.name: qsTr("Назад")
        onClicked: header.backRequested()
        Label {
            anchors.centerIn: parent
            text: "‹"
            font.pixelSize: Style.AppStyle.fontSizeExtraLarge + Style.AppStyle.fontSizeExtraSmall
            color: Style.AppStyle.text
        }
    }
    Column {
        id: labels
        x: header.backVisible ? back.x + back.width : Style.AppStyle.horizontalPageMargin
        y: Style.AppStyle.paddingSmall
        width: parent.width - x - Style.AppStyle.horizontalPageMargin
               - (header.settingsVisible ? settings.width + Style.AppStyle.paddingMedium : 0)
        spacing: Style.AppStyle.paddingSmall
        Label {
            id: titleLabel
            width: parent.width
            text: header.title
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.pixelSize: Style.AppStyle.fontSizeLarge
            font.bold: true
            color: Style.AppStyle.text
        }
        Label {
            width: parent.width
            visible: text.length > 0
            text: header.subtitle
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.pixelSize: Style.AppStyle.fontSizeExtraSmall
            color: Style.AppStyle.secondary
        }
    }
    BackgroundItem {
        id: settings
        visible: header.settingsVisible
        anchors { right: parent.right; rightMargin: Style.AppStyle.horizontalPageMargin }
        y: Style.AppStyle.paddingSmall
        width: Style.AppStyle.itemSizeSmall
        height: width
        Accessible.name: qsTr("Настройки")
        onClicked: header.settingsRequested()
        Rectangle {
            anchors.centerIn: parent
            width: Style.AppStyle.itemSizeExtraSmall
            height: width
            radius: width / 2
            color: settings.down ? Style.AppStyle.raised : Style.AppStyle.surface
            border.color: Style.AppStyle.border
        }
        Label {
            anchors.centerIn: parent
            text: "•••"
            font.pixelSize: Style.AppStyle.fontSizeSmall
            color: Style.AppStyle.text
        }
    }
}
