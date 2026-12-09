import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

BackgroundItem {
    id: control
    property string text
    property bool secondary: false
    property bool destructive: false
    readonly property color fill: destructive ? Style.AppStyle.negativeSoft
                                  : secondary ? Style.AppStyle.raised : Style.AppStyle.accent

    implicitWidth: caption.implicitWidth + 2 * Style.AppStyle.paddingMedium
    implicitHeight: Math.max(Style.AppStyle.itemSizeExtraSmall,
                             caption.implicitHeight + 2 * Style.AppStyle.paddingSmall)
    width: parent ? parent.width : implicitWidth
    height: implicitHeight
    opacity: enabled ? 1 : 0.45
    Accessible.name: text
    Accessible.role: Accessible.Button

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: control.down ? Qt.darker(control.fill, 1.12) : control.fill
    }
    Label {
        id: caption
        anchors.centerIn: parent
        width: parent.width - 2 * Style.AppStyle.paddingMedium
        horizontalAlignment: Text.AlignHCenter
        text: control.text
        textFormat: Text.PlainText
        wrapMode: Text.WordWrap
        font.pixelSize: Style.AppStyle.fontSizeSmall
        font.bold: true
        color: control.destructive ? Style.AppStyle.negative
               : control.secondary ? Style.AppStyle.text : Style.AppStyle.accentText
    }
}
