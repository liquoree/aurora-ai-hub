import QtQuick 2.0
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import "../../shared/components" as Shared
import "../../shared/style" as Style

Shared.AppPage {
    id: page
    property var manager

    Component {
        id: picker
        FilePickerPage {
            title: qsTr("Выберите GGUF-модель")
            nameFilters: ["*.gguf"]
            onSelectedContentChanged: {
                if (selectedContent.toString().length) page.manager.importFile(selectedContent);
            }
        }
    }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Style.AppStyle.paddingLarge
        Column {
            id: content
            width: parent.width
            spacing: Style.AppStyle.paddingMedium
            Shared.ScreenHeader {
                title: qsTr("Импорт GGUF")
                backVisible: true
                onBackRequested: pageStack.pop()
            }
            Shared.Notice {
                text: qsTr("Файл будет скопирован в хранилище приложения. Исходный файл сохранится. "
                           + "После импорта модель можно запустить из её карточки.")
            }
            Shared.ActionButton {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: page.manager.recoveryNeeded
                enabled: !page.manager.importing
                text: qsTr("Восстановить список из сохранённых файлов")
                secondary: true
                onClicked: page.manager.recoverIndex()
            }
            Shared.ActionButton {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                text: qsTr("Выбрать GGUF-файл")
                enabled: !page.manager.importing
                onClicked: pageStack.push(picker)
            }
            Label {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: page.manager.importing
                text: page.manager.importName
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                font.pixelSize: Style.AppStyle.fontSizeSmall
                color: Style.AppStyle.text
            }
            ProgressBar {
                width: parent.width
                visible: page.manager.importing
                minimumValue: 0
                maximumValue: 1
                value: page.manager.progress
                label: qsTr("Копирование и проверка SHA-256")
                valueText: Math.floor(value * 100) + "%"
            }
            Shared.ActionButton {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: page.manager.importing
                text: qsTr("Отменить импорт")
                secondary: true
                onClicked: page.manager.cancelImport()
            }
            Shared.Notice {
                visible: page.manager.errorText.length > 0
                text: page.manager.errorText
            }
            Shared.Notice {
                visible: page.manager.statusText.length > 0
                text: page.manager.statusText
            }
        }
        VerticalScrollDecorator { }
    }
}
