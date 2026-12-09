import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Label {
    x: Style.AppStyle.horizontalPageMargin
    width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
    wrapMode: Text.Wrap
    textFormat: Text.PlainText
    font.pixelSize: Style.AppStyle.fontSizeExtraSmall
    color: Style.AppStyle.secondary
    text: qsTr("Демонстрация · модели и ответы тестовые")
}
