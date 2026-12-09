import QtQuick 2.0
import Sailfish.Silica 1.0
import "../style" as Style

BackgroundItem {
    id: row
    property var itemData
    property bool catalogEntry: false
    signal selected(string modelId)

    x: Style.AppStyle.horizontalPageMargin
    width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
    height: details.height + 2 * Style.AppStyle.paddingMedium
    Accessible.name: itemData.name
    onClicked: selected(itemData.id)

    Surface {
        anchors.fill: parent
        color: row.down ? Style.AppStyle.raised : Style.AppStyle.surface
        border.color: row.down ? Style.AppStyle.accent : Style.AppStyle.border
    }
    Column {
        id: details
        x: Style.AppStyle.paddingMedium
        y: Style.AppStyle.paddingMedium
        width: parent.width - 2 * Style.AppStyle.paddingMedium
        spacing: Style.AppStyle.paddingSmall

        Row {
            width: parent.width
            spacing: Style.AppStyle.paddingMedium
            Rectangle {
                width: Style.AppStyle.itemSizeExtraSmall
                height: width
                radius: Style.AppStyle.paddingMedium
                color: Style.AppStyle.modelTint(row.itemData.id)
                Label {
                    anchors.centerIn: parent
                    text: "AI"
                    font.bold: true
                    font.pixelSize: Style.AppStyle.fontSizeSmall
                    color: Style.AppStyle.tintText
                }
            }
            Column {
                width: parent.width - Style.AppStyle.itemSizeExtraSmall - Style.AppStyle.paddingMedium
                spacing: Style.AppStyle.paddingSmall
                Label {
                    width: parent.width
                    text: row.itemData.name + (row.itemData.pinned ? "  ★" : "")
                    textFormat: Text.PlainText
                    font.bold: true
                    font.pixelSize: Style.AppStyle.fontSizeSmall
                    wrapMode: Text.WordWrap
                    color: Style.AppStyle.text
                }
                Label {
                    width: parent.width
                    text: row.itemData.imported ? "GGUF v" + row.itemData.ggufVersion + " · " + row.itemData.size
                                               : row.itemData.parameters + qsTr(" параметров · ") + row.itemData.size
                    font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                    wrapMode: Text.WordWrap
                    color: Style.AppStyle.secondary
                }
            }
        }
        Label {
            width: parent.width
            text: row.itemData.purpose
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.pixelSize: Style.AppStyle.fontSizeSmall
            color: Style.AppStyle.secondary
        }
        StatusPill {
            tone: row.itemData.runtime === "running" ? "positive"
                  : row.itemData.runtime === "error" ? "negative" : "neutral"
            text: row.itemData.imported && !row.itemData.available ? qsTr("Файл недоступен")
                  : row.itemData.downloading ? qsTr("Загрузка · %1%").arg(row.itemData.download)
                  : !row.itemData.installed ? qsTr("В каталоге")
                  : row.itemData.runtime === "running" ? qsTr("Запущена")
                  : row.itemData.runtime === "checking" ? qsTr("Проверяется файл…")
                  : row.itemData.runtime === "stopping" ? qsTr("Останавливается…")
                  : row.itemData.runtime === "starting" ? qsTr("Запускается…")
                  : row.itemData.runtime === "error" ? qsTr("Ошибка запуска")
                  : row.catalogEntry ? qsTr("Установлена") : qsTr("Готова к запуску")
        }
    }
}
