import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/components" as Shared

Column {
    id: view
    property var hub
    property string query: ""
    property var entries: hub ? hub.models(false, query) : []
    signal selected(string modelId)

    width: parent.width
    spacing: Theme.paddingMedium

    Shared.SearchBox {
        x: Theme.horizontalPageMargin
        width: parent.width - 2 * Theme.horizontalPageMargin
        placeholderText: qsTr("Найти модель или задачу")
        onTextChanged: view.query = text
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
        visible: view.entries.length === 0
        text: qsTr("Ничего не найдено. Измените запрос.")
    }
}
