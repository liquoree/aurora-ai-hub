import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

Label {
    x: Theme.horizontalPageMargin
    width: parent.width - 2 * Theme.horizontalPageMargin
    wrapMode: Text.WordWrap
    textFormat: Text.PlainText
    font.pixelSize: Theme.fontSizeExtraSmall
    color: Style.AppStyle.secondary
    text: qsTr("Демонстрация · модели и ответы тестовые")
}
