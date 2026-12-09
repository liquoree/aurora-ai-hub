import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

BackgroundItem {
    id: control
    property bool generating: false
    property string accessibleText: generating ? qsTr("Остановить ответ") : qsTr("Отправить сообщение")

    width: Style.AppStyle.itemSizeSmall
    height: width
    opacity: enabled ? 1 : 0.45
    Accessible.name: accessibleText
    Accessible.role: Accessible.Button

    Rectangle {
        id: circle
        anchors.centerIn: parent
        width: Style.AppStyle.itemSizeExtraSmall
        height: width
        radius: width / 2
        color: control.down ? Qt.darker(Style.AppStyle.accent, 1.12) : Style.AppStyle.accent

        Label {
            visible: !control.generating
            anchors.centerIn: parent
            text: "↑"
            font.bold: true
            font.pixelSize: Style.AppStyle.fontSizeLarge
            color: Style.AppStyle.accentText
        }
        Rectangle {
            visible: control.generating
            anchors.centerIn: parent
            width: parent.width * 0.3
            height: width
            radius: Style.AppStyle.paddingSmall * 0.5
            color: Style.AppStyle.accentText
        }
    }
}
