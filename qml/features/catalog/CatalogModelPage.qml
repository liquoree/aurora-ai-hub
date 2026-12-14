import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/style" as Style
import "../../shared/components" as Shared

Shared.AppPage {
    id: page
    property var hub
    property string repositoryId
    readonly property var catalog: hub.catalog
    Component.onCompleted: catalog.loadFiles(repositoryId)
    onStatusChanged: { if (status === PageStatus.Active) catalog.refreshMemory(); }

    function requestDownload(path) {
        var assessment = catalog.assessFile(path);
        if (assessment.requiresConfirmation) {
            pageStack.push(Qt.resolvedUrl("MemoryWarningDialog.qml"),
                           { catalog: catalog, filePath: path, assessment: assessment });
        } else {
            catalog.downloadFile(path);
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
                title: qsTr("Файлы модели")
                backVisible: true
                onBackRequested: pageStack.pop()
            }
            Shared.Notice { text: page.repositoryId; wrapMode: Text.WrapAnywhere }
            Shared.Notice {
                text: qsTr("Выберите один вариант GGUF. Размер файла не равен требуемой RAM; совместимость определится при запуске. Модели из нескольких частей пока не поддерживаются.")
            }
            Shared.Notice { text: page.catalog.deviceMemory }
            Shared.Notice {
                text: qsTr("Лицензия: %1").arg(page.catalog.license || qsTr("не указана"))
            }
            Shared.ActionButton {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                text: qsTr("Карточка на Hugging Face")
                secondary: true
                onClicked: Qt.openUrlExternally("https://huggingface.co/" + page.repositoryId)
            }
            DownloadStatus { catalog: page.catalog }
            Shared.Notice {
                visible: page.catalog.loading || page.catalog.errorText.length > 0
                text: page.catalog.loading ? qsTr("Загрузка списка файлов…") : page.catalog.errorText
            }
            Shared.ActionButton {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                visible: !page.catalog.loading && page.catalog.errorText.length > 0
                text: qsTr("Повторить")
                onClicked: page.catalog.loadFiles(page.repositoryId)
            }
            Shared.Notice {
                visible: !page.catalog.loading && !page.catalog.errorText.length && !page.catalog.files.length
                text: qsTr("Нет одиночных GGUF с размером и SHA-256. Выберите другой репозиторий.")
            }
            Repeater {
                model: page.catalog.files
                delegate: Shared.Surface {
                    x: Style.AppStyle.horizontalPageMargin
                    width: content.width - 2 * x
                    height: fileContent.height + 2 * Style.AppStyle.paddingMedium
                    Column {
                        id: fileContent
                        x: Style.AppStyle.paddingMedium
                        y: x
                        width: parent.width - 2 * x
                        spacing: Style.AppStyle.paddingSmall
                        Label {
                            width: parent.width
                            text: modelData.path
                            textFormat: Text.PlainText
                            wrapMode: Text.WrapAnywhere
                            font.pixelSize: Style.AppStyle.fontSizeSmall
                            color: Style.AppStyle.text
                        }
                        Label {
                            text: modelData.size
                            font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                            color: Style.AppStyle.secondary
                        }
                        Label {
                            width: parent.width
                            text: modelData.memory.title + " · " + modelData.memory.estimateText
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                            font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                            color: modelData.memory.status === "too_large" ? Style.AppStyle.negative : Style.AppStyle.secondary
                        }
                        Shared.ActionButton {
                            width: parent.width
                            text: modelData.installed ? qsTr("На устройстве")
                                  : page.catalog.downloading && page.catalog.downloadName.endsWith(" / " + modelData.path)
                                    ? qsTr("Загрузка…") : qsTr("Скачать")
                            enabled: !modelData.installed && !page.catalog.downloading && !page.hub.manager.importing
                            secondary: modelData.installed
                            onClicked: page.requestDownload(modelData.path)
                        }
                    }
                }
            }
        }
        VerticalScrollDecorator { }
    }
}
