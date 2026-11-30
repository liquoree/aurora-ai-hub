import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Surface {
    id: tile
    property string value
    property string caption
    readonly property real naturalHeight: details.height + 2 * Theme.paddingSmall
    height: naturalHeight

    Column {
        id: details
        x: Theme.paddingSmall
        y: Theme.paddingSmall
        width: parent.width - 2 * Theme.paddingSmall
        spacing: Theme.paddingSmall
        Label {
            width: parent.width
            text: tile.value
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontSizeSmall
            font.bold: true
            color: Style.AppStyle.text
        }
        Label {
            width: parent.width
            text: tile.caption
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Style.AppStyle.secondary
        }
    }
}
