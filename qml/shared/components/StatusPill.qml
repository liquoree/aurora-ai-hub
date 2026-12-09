import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Rectangle {
    id: pill
    property string text
    property string tone: "neutral"
    implicitWidth: caption.implicitWidth + 2 * Style.AppStyle.paddingMedium
    implicitHeight: caption.implicitHeight + 2 * Style.AppStyle.paddingSmall
    width: implicitWidth
    height: implicitHeight
    radius: height / 2
    color: tone === "positive" ? Style.AppStyle.positiveSoft
           : tone === "negative" ? Style.AppStyle.negativeSoft : Style.AppStyle.raised

    Label {
        id: caption
        anchors.centerIn: parent
        text: pill.text
        textFormat: Text.PlainText
        font.pixelSize: Style.AppStyle.fontSizeExtraSmall
        color: pill.tone === "positive" ? Style.AppStyle.positive
               : pill.tone === "negative" ? Style.AppStyle.negative : Style.AppStyle.secondary
    }
}
