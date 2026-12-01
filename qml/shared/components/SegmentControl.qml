import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Rectangle {
    id: control
    property var labels: []
    property int currentIndex: 0
    signal selected(int index)

    height: Theme.itemSizeExtraSmall + 2 * Theme.paddingSmall
    radius: height / 2
    color: Style.AppStyle.surface
    border.color: Style.AppStyle.border

    Row {
        x: Theme.paddingSmall
        y: Theme.paddingSmall
        width: parent.width - 2 * Theme.paddingSmall
        Repeater {
            model: control.labels
            delegate: BackgroundItem {
                id: segment
                width: parent.width / control.labels.length
                height: control.height - 2 * Theme.paddingSmall
                Accessible.name: modelData
                Accessible.role: Accessible.Button
                onClicked: control.selected(index)
                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    color: index === control.currentIndex ? Style.AppStyle.accent
                           : segment.down ? Style.AppStyle.raised : "transparent"
                }
                Label {
                    anchors.centerIn: parent
                    text: modelData
                    font.pixelSize: Theme.fontSizeSmall
                    font.bold: index === control.currentIndex
                    color: index === control.currentIndex ? Style.AppStyle.accentText : Style.AppStyle.secondary
                }
            }
        }
    }
}
