import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/components" as Shared
import "../../shared/style" as Style

Shared.AppPage {
    id: page
    property var hub
    property string modelId
    property var currentModel: hub ? hub.modelById(modelId) : null
    property var chats: hub ? hub.chatsForModel(modelId) : []

    function openChat(id) {
        pageStack.push(Qt.resolvedUrl("../chat/ChatPage.qml"),
                       { hub: hub, modelId: modelId, chatId: id });
    }
    function requestRemove() {
        if (!currentModel) return;
        removeRemorse.execute(qsTr("Удаление модели и её чатов"), function() {
            if (hub.removeModel(modelId)) pageStack.pop();
        });
    }
    function requestRemoveChat(id) {
        removeChatRemorse.execute(qsTr("Удаление чата"), function() { hub.removeChat(id); });
    }
    function primaryAction() {
        var model = currentModel;
        if (!model) return;
        if (model.downloading) hub.cancelInstall(modelId);
        else if (!model.installed) hub.installModel(modelId);
        else if (model.runtime === "running" || model.runtime === "starting"
                 || model.runtime === "checking") hub.stopModel(modelId);
        else hub.startModel(modelId);
    }

    RemorsePopup { id: removeRemorse }
    RemorsePopup { id: removeChatRemorse }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.y + content.height + Style.AppStyle.paddingMedium

        PullDownMenu {
            MenuItem {
                visible: page.currentModel && page.currentModel.installed
                text: page.currentModel && page.currentModel.pinned ? qsTr("Открепить") : qsTr("Закрепить")
                onClicked: page.hub.togglePin(page.modelId)
            }
        }
        Column {
            id: content
            y: Style.AppStyle.paddingSmall
            width: parent.width
            spacing: Style.AppStyle.paddingMedium

            Shared.ScreenHeader {
                title: qsTr("О модели")
                backVisible: true
                onBackRequested: pageStack.pop()
            }
            Shared.Surface {
                id: hero
                visible: page.currentModel !== null
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                height: heroContent.height + 2 * Style.AppStyle.paddingMedium
                gradient: Gradient {
                    GradientStop { position: 0; color: Style.AppStyle.heroTop }
                    GradientStop { position: 1; color: Style.AppStyle.heroBottom }
                }

                Column {
                    id: heroContent
                    x: Style.AppStyle.paddingMedium
                    y: Style.AppStyle.paddingMedium
                    width: parent.width - 2 * Style.AppStyle.paddingMedium
                    spacing: Style.AppStyle.paddingMedium

                    Row {
                        width: parent.width
                        spacing: Style.AppStyle.paddingMedium
                        Rectangle {
                            width: Style.AppStyle.itemSizeSmall
                            height: width
                            radius: Style.AppStyle.paddingMedium
                            color: Style.AppStyle.modelTint(page.modelId)
                            Label {
                                anchors.centerIn: parent
                                text: "AI"
                                font.bold: true
                                font.pixelSize: Style.AppStyle.fontSizeMedium
                                color: Style.AppStyle.tintText
                            }
                        }
                        Column {
                            width: parent.width - Style.AppStyle.itemSizeSmall - Style.AppStyle.paddingMedium
                            spacing: Style.AppStyle.paddingSmall
                            Label {
                                width: parent.width
                                text: page.currentModel ? page.currentModel.name : ""
                                textFormat: Text.PlainText
                                wrapMode: Text.WordWrap
                                font.pixelSize: Style.AppStyle.fontSizeMedium
                                font.bold: true
                                color: Style.AppStyle.text
                            }
                            Label {
                                width: parent.width
                                text: page.currentModel ? page.currentModel.purpose : ""
                                wrapMode: Text.WordWrap
                                font.pixelSize: Style.AppStyle.fontSizeSmall
                                color: Style.AppStyle.secondary
                            }
                        }
                    }
                    Shared.StatusPill {
                        tone: page.currentModel && page.currentModel.runtime === "running" ? "positive"
                              : page.currentModel && page.currentModel.runtime === "error" ? "negative" : "neutral"
                        text: !page.currentModel ? ""
                              : !page.currentModel.installed ? qsTr("Можно добавить")
                              : page.currentModel.runtime === "running" ? qsTr("Модель запущена")
                              : page.currentModel.runtime === "checking" ? qsTr("Проверяется файл…")
                              : page.currentModel.runtime === "stopping" ? qsTr("Останавливается…")
                              : page.currentModel.runtime === "starting" ? qsTr("Запускается…")
                              : page.currentModel.runtime === "error" ? qsTr("Не удалось запустить")
                              : qsTr("Готова к запуску")
                    }
                    Shared.ActionButton {
                        enabled: page.currentModel && page.currentModel.runtime !== "stopping"
                                 && (page.hub.isMock || page.currentModel.available)
                        text: !page.currentModel ? "" : page.currentModel.downloading ? qsTr("Отменить загрузку")
                              : !page.currentModel.installed ? qsTr("Скачать · демо")
                              : page.currentModel.runtime === "starting" || page.currentModel.runtime === "checking"
                              ? qsTr("Отменить запуск")
                              : page.currentModel.runtime === "stopping" ? qsTr("Остановка…")
                              : page.currentModel.runtime === "running" ? qsTr("Остановить")
                              : qsTr("Запустить")
                        secondary: page.currentModel && (page.currentModel.runtime === "running"
                                   || page.currentModel.runtime === "starting" || page.currentModel.downloading)
                        onClicked: page.primaryAction()
                    }
                    Label {
                        visible: page.hub.isMock && page.currentModel && page.currentModel.runtime !== "running"
                                 && !page.currentModel.downloading
                        width: parent.width
                        text: qsTr("Модель можно запустить без создания чата.")
                        wrapMode: Text.WordWrap
                        font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                        color: Style.AppStyle.secondary
                    }
                    ProgressBar {
                        width: parent.width
                        visible: page.currentModel && page.currentModel.downloading
                        minimumValue: 0
                        maximumValue: 100
                        value: page.currentModel && page.currentModel.downloading ? page.currentModel.download : 0
                        label: qsTr("Тестовая загрузка")
                        valueText: Math.round(value) + "%"
                    }
                    Label {
                        visible: text.length > 0
                        width: parent.width
                        text: page.currentModel ? page.currentModel.error : ""
                        wrapMode: Text.WordWrap
                        font.pixelSize: Style.AppStyle.fontSizeSmall
                        color: Style.AppStyle.negative
                    }
                }
            }
            Row {
                id: metrics
                visible: page.currentModel !== null
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                spacing: Style.AppStyle.paddingSmall
                property real tileHeight: Math.max(parametersMetric.naturalHeight,
                                                   diskMetric.naturalHeight, ramMetric.naturalHeight)
                Shared.MetricTile {
                    id: parametersMetric
                    width: (parent.width - 2 * parent.spacing) / 3
                    height: metrics.tileHeight
                    value: page.currentModel ? page.currentModel.parameters : ""
                    caption: page.currentModel && page.currentModel.imported ? qsTr("Тензоры") : qsTr("Параметры")
                }
                Shared.MetricTile {
                    id: diskMetric
                    width: (parent.width - 2 * parent.spacing) / 3
                    height: metrics.tileHeight
                    value: page.currentModel ? page.currentModel.size : ""
                    caption: qsTr("На диске")
                }
                Shared.MetricTile {
                    id: ramMetric
                    width: (parent.width - 2 * parent.spacing) / 3
                    height: metrics.tileHeight
                    value: page.currentModel ? page.currentModel.memory : ""
                    caption: qsTr("RAM, оценка")
                }
            }
            Shared.Notice {
                visible: !page.hub.isMock && page.currentModel && page.currentModel.memoryAssessment
                         && page.currentModel.runtime !== "running" && page.currentModel.runtime !== "starting"
                         && page.currentModel.runtime !== "checking"
                text: page.currentModel && page.currentModel.memoryAssessment
                      ? page.currentModel.memoryAssessment.description : ""
            }
            Shared.Notice {
                text: page.hub.isMock ? qsTr("Демо · характеристики и работа модели имитируются")
                                     : qsTr("Модель работает на устройстве. История чатов сохраняется в приложении.")
            }
            Shared.Notice {
                visible: !page.hub.isMock && page.hub.errorText.length > 0
                text: page.hub.errorText
            }
            Shared.Notice {
                visible: page.currentModel && page.currentModel.plainCompletion === true
                text: qsTr("У модели нет шаблона диалога: она продолжает введённый текст. ")
                      + qsTr("Для общения выберите чат-модель.")
            }
            Shared.Notice {
                visible: !page.hub.isMock && page.currentModel !== null
                text: page.currentModel && page.currentModel.imported ? "SHA-256: " + page.currentModel.id : ""
            }
            Shared.ActionButton {
                visible: page.currentModel && page.currentModel.installed
                enabled: page.currentModel && (page.currentModel.runtime === "stopped"
                          || page.currentModel.runtime === "error")
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * x
                text: qsTr("Удалить модель и её чаты")
                secondary: true
                onClicked: page.requestRemove()
            }
            Shared.Notice {
                visible: page.currentModel && page.currentModel.installed
                         && page.currentModel.runtime !== "stopped" && page.currentModel.runtime !== "error"
                text: qsTr("Остановите модель, чтобы удалить её.")
            }
            Column {
                visible: page.currentModel && page.currentModel.installed
                width: parent.width
                spacing: Style.AppStyle.paddingMedium

                Row {
                    x: Style.AppStyle.horizontalPageMargin
                    width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                    spacing: Style.AppStyle.paddingMedium
                    Label {
                        width: (parent.width - parent.spacing) / 2
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Ваши чаты")
                        font.pixelSize: Style.AppStyle.fontSizeMedium
                        font.bold: true
                        color: Style.AppStyle.text
                    }
                    Shared.ActionButton {
                        width: (parent.width - parent.spacing) / 2
                        text: qsTr("+ Новый")
                        onClicked: {
                            var id = page.hub.createChat(page.modelId);
                            if (id) page.openChat(id);
                        }
                    }
                }
                Shared.Surface {
                    visible: page.chats.length === 0
                    x: Style.AppStyle.horizontalPageMargin
                    width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                    height: emptyText.height + 2 * Style.AppStyle.paddingMedium
                    Label {
                        id: emptyText
                        x: Style.AppStyle.paddingMedium
                        y: Style.AppStyle.paddingMedium
                        width: parent.width - 2 * Style.AppStyle.paddingMedium
                        text: qsTr("Начните новый диалог.\nКаждый чат хранит свою историю.")
                        wrapMode: Text.WordWrap
                        font.pixelSize: Style.AppStyle.fontSizeSmall
                        color: Style.AppStyle.secondary
                    }
                }
                Repeater {
                    model: page.chats
                    delegate: BackgroundItem {
                        id: chatRow
                        property string chatId: modelData.id
                        x: Style.AppStyle.horizontalPageMargin
                        width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                        height: chatDetails.height + 2 * Style.AppStyle.paddingMedium
                        onClicked: page.openChat(chatId)

                        Shared.Surface {
                            anchors.fill: parent
                            color: chatRow.down ? Style.AppStyle.raised : Style.AppStyle.surface
                        }
                        Column {
                            id: chatDetails
                            x: Style.AppStyle.paddingMedium
                            y: Style.AppStyle.paddingMedium
                            width: parent.width - 2 * Style.AppStyle.paddingMedium
                                   - removeChatButton.width - Style.AppStyle.paddingSmall
                            spacing: Style.AppStyle.paddingSmall
                            Label {
                                width: parent.width
                                text: modelData.title
                                textFormat: Text.PlainText
                                wrapMode: Text.NoWrap
                                maximumLineCount: 1
                                truncationMode: TruncationMode.Fade
                                font.pixelSize: Style.AppStyle.fontSizeSmall
                                font.bold: true
                                color: Style.AppStyle.text
                            }
                            Label {
                                width: parent.width
                                text: modelData.messages.length
                                      ? modelData.messages[modelData.messages.length - 1].text
                                      : qsTr("Новый диалог")
                                textFormat: Text.PlainText
                                wrapMode: Text.WordWrap
                                maximumLineCount: 2
                                truncationMode: TruncationMode.Fade
                                color: Style.AppStyle.secondary
                                font.pixelSize: Style.AppStyle.fontSizeSmall
                            }
                            Label {
                                text: Qt.formatDateTime(new Date(modelData.updatedAt), "dd.MM · hh:mm")
                                color: Style.AppStyle.secondary
                                font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                            }
                        }
                        IconButton {
                            id: removeChatButton
                            anchors.right: parent.right
                            anchors.rightMargin: Style.AppStyle.paddingSmall
                            anchors.verticalCenter: parent.verticalCenter
                            width: Style.AppStyle.itemSizeSmall
                            height: width
                            icon.source: "image://theme/icon-m-delete"
                            Accessible.name: qsTr("Удалить чат")
                            onClicked: page.requestRemoveChat(chatRow.chatId)
                        }
                    }
                }
            }
        }
        VerticalScrollDecorator { }
    }
}
