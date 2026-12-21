import QtQuick 2.0
import Sailfish.Silica 1.0
import "shared/components" as Shared
import "shared/style" as Style

ApplicationWindow {
    initialPage: Component {
        Shared.AppPage {
            id: page

    SilicaFlickable {
        id: flickable
        anchors.fill: parent
        contentHeight: content.height + Style.AppStyle.paddingLarge
        clip: true
        VerticalScrollDecorator { }

        Column {
            id: content
            width: flickable.width
            spacing: Style.AppStyle.paddingMedium
            Item { width: 1; height: Style.AppStyle.paddingSmall }

            Shared.ScreenHeader {
                title: qsTr("Суть")
                subtitle: qsTr("Сократить текст")
            }

            Label {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                visible: summarizer.mockMode
                text: qsTr("Демонстрационный режим · результат тестовый")
                wrapMode: Text.WordWrap
                font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                color: Style.AppStyle.secondary
            }

            Shared.Surface {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                height: sourceColumn.height + 2 * Style.AppStyle.paddingSmall

                Column {
                    id: sourceColumn
                    x: Style.AppStyle.paddingSmall
                    y: Style.AppStyle.paddingSmall
                    width: parent.width - 2 * x
                    spacing: Style.AppStyle.paddingSmall

                    Label {
                        text: qsTr("Исходный текст")
                        font.pixelSize: Style.AppStyle.fontSizeSmall
                        font.bold: true
                        color: Style.AppStyle.text
                    }
                    TextArea {
                        id: sourceText
                        width: parent.width
                        placeholderText: qsTr("Вставьте или введите текст для сокращения")
                        wrapMode: TextEdit.Wrap
                        font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                        color: Style.AppStyle.text
                        readOnly: summarizer.state === "generating"
                    }
                    Label {
                        width: parent.width
                        horizontalAlignment: Text.AlignRight
                        text: qsTr("%1 / %2").arg(sourceText.text.length).arg(32768)
                        font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                        color: Style.AppStyle.secondary
                    }
                }
            }

            Shared.ActionButton {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                text: summarizer.state === "generating" ? qsTr("Остановить") : qsTr("Сократить")
                secondary: summarizer.state === "generating"
                destructive: summarizer.state === "generating"
                enabled: summarizer.state === "generating" || sourceText.text.trim().length > 0
                onClicked: summarizer.state === "generating"
                           ? summarizer.cancel() : summarizer.summarize(sourceText.text)
            }

            Label {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: summarizer.state === "generating"
                text: qsTr("Сокращаю текст…")
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                color: Style.AppStyle.secondary
            }

            Shared.Surface {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: summarizer.state === "failed"
                height: errorLabel.height + 2 * Style.AppStyle.paddingMedium
                color: Style.AppStyle.negativeSoft
                Label {
                    id: errorLabel
                    x: Style.AppStyle.paddingMedium
                    y: Style.AppStyle.paddingMedium
                    width: parent.width - 2 * x
                    text: summarizer.errorText
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                    color: Style.AppStyle.negative
                }
            }

            Shared.Surface {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: summarizer.state === "success"
                         || (summarizer.state === "generating" && summarizer.result.length > 0)
                height: resultColumn.height + 2 * Style.AppStyle.paddingSmall
                Column {
                    id: resultColumn
                    x: Style.AppStyle.paddingSmall
                    y: Style.AppStyle.paddingSmall
                    width: parent.width - 2 * x
                    spacing: Style.AppStyle.paddingSmall
                    Label {
                        text: summarizer.state === "generating"
                              ? qsTr("Результат · генерируется") : qsTr("Результат")
                        font.pixelSize: Style.AppStyle.fontSizeSmall
                        font.bold: true
                        color: Style.AppStyle.text
                    }
                    TextArea {
                        id: resultText
                        width: parent.width
                        text: summarizer.result
                        wrapMode: TextEdit.Wrap
                        font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                        color: Style.AppStyle.text
                        readOnly: true
                    }
                    Shared.ActionButton {
                        width: parent.width
                        text: summarizer.state === "generating"
                              ? qsTr("Копировать текущий текст") : qsTr("Копировать")
                        secondary: summarizer.state === "generating"
                        enabled: summarizer.result.length > 0
                        onClicked: summarizer.copyText(summarizer.result)
                    }
                }
            }

            Label {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: summarizer.state === "cancelled"
                text: qsTr("Сокращение остановлено")
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                color: Style.AppStyle.secondary
            }
            Item { width: 1; height: Style.AppStyle.paddingLarge }
        }

        Label {
            id: copyToast
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Style.AppStyle.paddingLarge
            visible: false
            text: qsTr("Текст скопирован")
            color: Style.AppStyle.positive
            font.pixelSize: Style.AppStyle.fontSizeExtraSmall
        }
        Timer { id: copyTimer; interval: 1800; onTriggered: copyToast.visible = false }
        Connections {
            target: summarizer
            onCopied: { copyToast.visible = true; copyTimer.restart() }
        }
    }
        }
    }
}
