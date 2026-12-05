import QtQuick 2.0
import Sailfish.Silica 1.0

ApplicationWindow {
    initialPage: Page {
        SilicaFlickable {
            anchors.fill: parent
            contentHeight: column.height
            Column {
                id: column
                width: parent.width
                spacing: Theme.paddingLarge
                PageHeader { title: qsTr("AI-Заметки") }
                TextArea {
                    id: sourceText
                    width: parent.width
                    label: qsTr("Текст заметки")
                    placeholderText: qsTr("Введите текст для сокращения")
                    text: ""
                    height: Math.max(Theme.itemSizeExtraLarge, implicitHeight)
                }
                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: notesController.busy ? qsTr("Обрабатываю…") : qsTr("Сократить текст")
                    enabled: !notesController.busy && sourceText.text.trim().length > 0
                    onClicked: notesController.summarize(sourceText.text)
                }
                BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: notesController.busy; size: BusyIndicatorSize.Medium }
                Label {
                    width: parent.width - 2 * Theme.horizontalPageMargin
                    x: Theme.horizontalPageMargin
                    wrapMode: Text.Wrap
                    color: Theme.highlightColor
                    text: notesController.error
                    visible: text.length > 0
                }
                TextArea {
                    width: parent.width
                    readOnly: true
                    label: qsTr("Краткая версия")
                    text: notesController.result
                    visible: text.length > 0
                    height: Math.max(Theme.itemSizeExtraLarge, implicitHeight)
                }
            }
            VerticalScrollDecorator {}
        }
    }
}
