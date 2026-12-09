import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Rectangle {
    id: control
    property var labels: []
    property int currentIndex: 0
    signal selected(int index)

    height: Style.AppStyle.itemSizeExtraSmall
    radius: height / 2
    color: Style.AppStyle.surface
    border.color: Style.AppStyle.border

    Row {
        x: Style.AppStyle.paddingExtraSmall
        y: 0
        width: parent.width - 2 * Style.AppStyle.paddingExtraSmall
        height: parent.height
        Repeater {
            model: control.labels
            delegate: BackgroundItem {
                id: segment
                width: parent.width / control.labels.length
                height: control.height
                Accessible.name: modelData
                Accessible.role: Accessible.Button
                onClicked: control.selected(index)
                Rectangle {
                    x: 0
                    y: Style.AppStyle.paddingExtraSmall
                    width: parent.width
                    height: parent.height - 2 * Style.AppStyle.paddingExtraSmall
                    radius: height / 2
                    color: index === control.currentIndex ? Style.AppStyle.accent
                           : segment.down ? Style.AppStyle.raised : "transparent"
                }
                Label {
                    anchors.centerIn: parent
                    text: modelData
                    font.pixelSize: Style.AppStyle.fontSizeControl
                    font.bold: index === control.currentIndex
                    color: index === control.currentIndex ? Style.AppStyle.accentText : Style.AppStyle.secondary
                }
            }
        }
    }
}
