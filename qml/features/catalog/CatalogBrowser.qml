import QtQuick 2.0
import "../../shared/style" as Style
import Sailfish.Silica 1.0
import "../../shared/components" as Shared

Column {
    id: view
    property var hub
    property string query: ""
    property var entries: hub ? hub.models(false, query) : []
    signal selected(string modelId)

    width: parent.width
    spacing: Style.AppStyle.paddingMedium

    Shared.SearchBox {
        x: Style.AppStyle.horizontalPageMargin
        width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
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
