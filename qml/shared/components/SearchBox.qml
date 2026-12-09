import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Rectangle {
    id: box
    property alias text: input.text
    property alias placeholderText: input.placeholderText
    height: Style.AppStyle.itemSizeSmall
    radius: height / 2
    color: Style.AppStyle.surface
    border.color: input.activeFocus ? Style.AppStyle.accent : Style.AppStyle.border

    SearchField {
        id: input
        width: parent.width
        height: parent.height
        color: Style.AppStyle.text
        placeholderColor: Style.AppStyle.secondary
        font.pixelSize: Style.AppStyle.fontSizeSmall
        leftItem: Icon {
            source: "image://theme/icon-m-search"
            width: Theme.iconSizeSmall
            height: width
        }
    }
}
