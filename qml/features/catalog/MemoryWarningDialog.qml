import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/style" as Style
import "../../shared/components" as Shared

Dialog {
    id: dialog
    property var catalog
    property string filePath
    property var assessment
    backgroundColor: Style.AppStyle.background
    palette.colorScheme: Style.AppStyle.dark ? Theme.LightOnDark : Theme.DarkOnLight
    palette.primaryColor: Style.AppStyle.text
    palette.secondaryColor: Style.AppStyle.secondary
    palette.highlightColor: Style.AppStyle.accent
    onAccepted: catalog.downloadFile(filePath, true)

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Style.AppStyle.paddingLarge
        Column {
            id: content
            width: parent.width
            spacing: Style.AppStyle.paddingMedium
            DialogHeader {
                title: qsTr("Риск нехватки памяти")
                acceptText: qsTr("Скачать всё равно")
                cancelText: qsTr("Отмена")
            }
            Shared.Notice { text: dialog.filePath; wrapMode: Text.WrapAnywhere }
            Shared.Notice { text: dialog.assessment.deviceSummary }
            Shared.Notice { text: dialog.assessment.description }
            Shared.Notice {
                text: qsTr("Скачивание не запускает модель. Перед запуском RAM проверяется заново: если памяти недостаточно или её объём неизвестен, запуск будет заблокирован.")
            }
        }
        VerticalScrollDecorator { }
    }
}
