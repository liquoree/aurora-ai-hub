import QtQuick 2.0
import "../../shared/style" as Style
import Sailfish.Silica 1.0
import "../../shared/components" as Shared

Column {
    id: view
    property var hub
    property string query: ""
    readonly property var catalog: hub && !hub.isMock ? hub.catalog : null
    property var entries: hub && hub.isMock ? hub.models(false, query) : []
    property bool hasSearched: false
    signal selected(string modelId)
    signal repositorySelected(string repository)

    function refresh() {
        if (!catalog || !visible) return;
        hasSearched = true;
        catalog.search(query);
    }
    onVisibleChanged: {
        if (visible && !hasSearched) refresh();
        if (!visible) searchDelay.stop();
    }
    Component.onCompleted: { if (!hasSearched) refresh(); }
    Timer {
        id: searchDelay
        interval: 500
        onTriggered: view.refresh()
    }

    width: parent.width
    spacing: Style.AppStyle.paddingMedium

    Shared.SearchBox {
        x: Style.AppStyle.horizontalPageMargin
        width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
        placeholderText: view.catalog ? qsTr("Поиск на Hugging Face") : qsTr("Найти модель или задачу")
        onTextChanged: {
            view.query = text;
            if (view.catalog && view.visible) searchDelay.restart();
        }
    }
    Shared.Notice {
        visible: !!view.catalog
        text: qsTr("Hugging Face · первые 30 репозиториев GGUF по числу скачиваний. Уточните поиск для других моделей.")
    }
    Shared.ActionButton {
        x: Style.AppStyle.horizontalPageMargin
        width: parent.width - 2 * x
        visible: !!view.catalog
        enabled: view.catalog && !view.catalog.loading
        text: view.catalog && view.catalog.loading ? qsTr("Загрузка каталога…") : qsTr("Обновить")
        secondary: true
        onClicked: view.refresh()
    }
    DownloadStatus { catalog: view.catalog }
    Shared.Notice {
        visible: view.catalog && view.catalog.errorText.length > 0
        text: view.catalog ? view.catalog.errorText : ""
    }
    Repeater {
        model: view.catalog ? view.catalog.repositories : []
        delegate: Shared.Surface {
            x: Style.AppStyle.horizontalPageMargin
            width: view.width - 2 * x
            height: repoContent.height + 2 * Style.AppStyle.paddingMedium
            Column {
                id: repoContent
                x: Style.AppStyle.paddingMedium
                y: x
                width: parent.width - 2 * x
                spacing: Style.AppStyle.paddingSmall
                Label {
                    width: parent.width
                    text: modelData.id
                    textFormat: Text.PlainText
                    wrapMode: Text.WrapAnywhere
                    font.pixelSize: Style.AppStyle.fontSizeSmall
                    color: Style.AppStyle.text
                }
                Label {
                    width: parent.width
                    text: qsTr("Скачиваний: %1 · выбрать GGUF →").arg(modelData.downloads)
                    wrapMode: Text.Wrap
                    font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                    color: Style.AppStyle.secondary
                }
            }
            MouseArea { anchors.fill: parent; onClicked: view.repositorySelected(modelData.id) }
        }
    }
    Repeater {
        model: view.entries
        delegate: Shared.ModelRow {
            itemData: modelData
            catalogEntry: true
            onSelected: view.selected(modelId)
        }
    }
    Shared.Notice {
        visible: view.catalog ? !view.catalog.loading && !view.catalog.errorText.length
                                && view.catalog.repositories.length === 0 : view.entries.length === 0
        text: qsTr("Ничего не найдено. Измените запрос.")
    }
}
