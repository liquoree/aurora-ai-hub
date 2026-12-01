import QtQuick 2.0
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

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingMedium

        PullDownMenu {
            MenuItem {
                text: qsTr("Настройки")
                onClicked: page.openSettings()
            }
        }
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium

            Shared.ScreenHeader {
                title: qsTr("Модели")
                subtitle: qsTr("Ваш личный ИИ, всегда рядом")
                settingsVisible: true
                onSettingsRequested: page.openSettings()
            }
            Shared.SegmentControl {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                labels: [qsTr("Мои модели"), qsTr("Каталог")]
                currentIndex: page.catalogSelected ? 1 : 0
                onSelected: page.catalogSelected = index === 1
            }
            Shared.Notice { text: qsTr("Демо · модели и ответы тестовые") }
            InstalledModels {
                hub: page.hub
                visible: !page.catalogSelected
                onSelected: page.openModel(modelId)
                onOpenCatalog: page.catalogSelected = true
            }
            Catalog.CatalogBrowser {
                hub: page.hub
                visible: page.catalogSelected
                onSelected: page.openModel(modelId)
            }
        }
        VerticalScrollDecorator { }
    }
}
