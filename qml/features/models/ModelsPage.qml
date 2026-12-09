import QtQuick 2.0
import "../../shared/style" as Style
import Sailfish.Silica 1.0

import "../catalog" as Catalog
import "../../shared/components" as Shared

Shared.AppPage {
    id: page
    property var hub
    property bool catalogSelected: false

    function openModel(id) {
        pageStack.push(Qt.resolvedUrl("ModelPage.qml"), { hub: hub, modelId: id });
    }
    function openSettings() {
        pageStack.push(Qt.resolvedUrl("../settings/SettingsPage.qml"), { hub: hub });
    }
    function openImport() {
        pageStack.push(Qt.resolvedUrl("ImportModelPage.qml"), { manager: page.hub.manager });
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.y + content.height + Style.AppStyle.paddingMedium

        PullDownMenu {
            MenuItem {
                text: qsTr("Импортировать GGUF")
                visible: !page.hub.isMock
                onClicked: page.openImport()
            }
            MenuItem {
                text: qsTr("Настройки")
                onClicked: page.openSettings()
            }
        }
        Column {
            id: content
            y: Style.AppStyle.paddingSmall
            width: parent.width
            spacing: Style.AppStyle.paddingMedium

            Shared.ScreenHeader {
                title: qsTr("Модели")
                subtitle: qsTr("Ваш личный ИИ, всегда рядом")
                settingsVisible: true
                onSettingsRequested: page.openSettings()
            }
            Shared.SegmentControl {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                labels: [qsTr("Мои модели"), qsTr("Каталог")]
                currentIndex: page.catalogSelected ? 1 : 0
                onSelected: page.catalogSelected = index === 1
            }
            Shared.Notice {
                text: page.hub.isMock ? qsTr("Демо · модели и ответы тестовые")
                                     : qsTr("Ваш ИИ работает на устройстве")
            }
            Shared.ActionButton {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: !page.hub.isMock
                text: page.hub.manager.importing ? qsTr("Импорт · %1%").arg(Math.floor(page.hub.manager.progress * 100))
                                                : qsTr("+ Импортировать GGUF")
                onClicked: page.openImport()
            }
            Shared.Notice {
                visible: !page.hub.isMock && page.hub.errorText.length > 0
                text: page.hub.errorText
            }
            InstalledModels {
                hub: page.hub
                visible: !page.catalogSelected
                onSelected: page.openModel(modelId)
                onOpenCatalog: page.catalogSelected = true
            }
            Catalog.CatalogBrowser {
                hub: page.hub
                visible: page.catalogSelected && page.hub.isMock
                onSelected: page.openModel(modelId)
            }
            Shared.Notice {
                visible: page.catalogSelected && !page.hub.isMock
                text: qsTr("Скачивание из каталога ещё не подключено. Импортируйте локальный GGUF-файл.")
            }
        }
        VerticalScrollDecorator { }
    }
}
