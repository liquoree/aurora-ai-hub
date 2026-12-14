import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/style" as Style
import "../../shared/components" as Shared

Column {
    id: view
    property var catalog: null
    width: parent.width
    spacing: Style.AppStyle.paddingMedium
    visible: catalog !== null
    Shared.Notice {
        visible: view.catalog && view.catalog.downloading
        text: view.catalog ? view.catalog.downloadName : ""
        wrapMode: Text.WrapAnywhere
    }
    ProgressBar {
        width: parent.width
        visible: view.catalog && view.catalog.downloading
        minimumValue: 0
        maximumValue: 1
        value: view.catalog ? view.catalog.progress : 0
        label: view.catalog && view.catalog.installing ? qsTr("Импорт GGUF") : qsTr("Скачивание и проверка SHA-256")
        valueText: Math.floor(value * 100) + "%"
    }
    Shared.ActionButton {
        x: Style.AppStyle.horizontalPageMargin
        width: parent.width - 2 * x
        visible: view.catalog && view.catalog.downloading
        text: qsTr("Отменить загрузку")
        secondary: true
        onClicked: view.catalog.cancelDownload()
    }
    Shared.Notice {
        visible: view.catalog && view.catalog.downloadError.length > 0
        text: view.catalog ? view.catalog.downloadError : ""
    }
    Shared.Notice {
        visible: view.catalog && view.catalog.statusText.length > 0
        text: view.catalog ? view.catalog.statusText : ""
    }
}
