import QtQuick 2.0
import "../../shared/style" as Style
import Sailfish.Silica 1.0
import "../../shared/components" as Shared

Column {
    id: view
    property var hub
    property string query: ""
    property var entries: hub ? hub.models(true, query) : []
    signal selected(string modelId)
    signal openCatalog()

    width: parent.width
    spacing: Style.AppStyle.paddingMedium

    Shared.SearchBox {
        x: Style.AppStyle.horizontalPageMargin
        width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
        placeholderText: qsTr("Найти среди моих моделей")
        onTextChanged: view.query = text
    }
    Repeater {
        model: view.entries
        delegate: Shared.ModelRow {
            itemData: modelData
            onSelected: view.selected(modelId)
        }
    }
    Shared.Notice {
        visible: view.entries.length === 0
        text: view.query.length ? qsTr("Ничего не найдено. Измените запрос.")
                               : view.hub.isMock ? qsTr("Моделей пока нет. Выберите модель в каталоге.")
                                                 : qsTr("Моделей пока нет. Импортируйте локальный GGUF-файл.")
    }
    Shared.ActionButton {
        visible: view.hub.isMock && view.entries.length === 0 && !view.query.length
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
        text: qsTr("Открыть каталог")
        onClicked: view.openCatalog()
    }
}
