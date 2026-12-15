import QtQuick 2.0
import "../../shared/style" as Style

Item {
    id: root
    property string code: ""
    height: viewport.height + (viewport.contentWidth > viewport.width ? Style.AppStyle.paddingExtraSmall : 0)

    Rectangle {
        anchors.fill: parent
        radius: Style.AppStyle.paddingSmall
        color: Style.AppStyle.markdownCode
    }

    Flickable {
        id: viewport
        width: parent.width
        height: codeText.implicitHeight + 2 * Style.AppStyle.paddingSmall
        contentWidth: Math.max(width, codeText.implicitWidth + 2 * Style.AppStyle.paddingSmall)
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        interactive: contentWidth > width
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        Text {
            id: codeText
            x: Style.AppStyle.paddingSmall
            y: Style.AppStyle.paddingSmall
            text: root.code
            textFormat: Text.PlainText
            wrapMode: Text.NoWrap
            font.family: "monospace"
            font.pixelSize: Style.AppStyle.fontSizeSmall
            color: Style.AppStyle.text
        }
    }

    Rectangle {
        visible: viewport.contentWidth > viewport.width
        x: viewport.contentWidth > viewport.width
           ? viewport.contentX / viewport.contentWidth * root.width : 0
        y: viewport.height + Style.AppStyle.paddingExtraSmall * 0.25
        width: viewport.contentWidth > viewport.width ? root.width * viewport.width / viewport.contentWidth : 0
        height: Style.AppStyle.paddingExtraSmall * 0.5
        radius: height / 2
        color: Style.AppStyle.secondary
        opacity: 0.65
    }
}
