import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/components" as Shared
import "../../shared/style" as Style

Shared.AppPage {
    id: page
    property var hub
    property int selectedSection: 0
    property string promptDraft: hub ? hub.systemPrompt : ""
    property string savedPrompt: hub ? hub.systemPrompt : ""
    property string promptFeedback: ""

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Style.AppStyle.paddingMedium

        Column {
            id: content
            width: parent.width
            spacing: Style.AppStyle.paddingMedium

            Shared.ScreenHeader {
                title: qsTr("Настройки")
                subtitle: qsTr("Пусть всё будет по-вашему")
                backVisible: true
                onBackRequested: pageStack.pop()
            }
            Shared.SegmentControl {
                x: Style.AppStyle.horizontalPageMargin
                width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                labels: [qsTr("Общие"), qsTr("Системный промпт")]
                currentIndex: page.selectedSection
                onSelected: page.selectedSection = index
            }

            Column {
                width: parent.width
                spacing: Style.AppStyle.paddingMedium
                visible: page.selectedSection === 0

                Shared.Surface {
                    x: Style.AppStyle.horizontalPageMargin
                    width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                    height: appearance.height + 2 * Style.AppStyle.paddingMedium
                    Column {
                        id: appearance
                        x: Style.AppStyle.paddingMedium
                        y: Style.AppStyle.paddingMedium
                        width: parent.width - 2 * Style.AppStyle.paddingMedium
                        spacing: Style.AppStyle.paddingMedium
                        Label {
                            text: qsTr("Оформление")
                            font.pixelSize: Style.AppStyle.fontSizeMedium
                            font.bold: true
                            color: Style.AppStyle.text
                        }
                        Shared.SegmentControl {
                            width: parent.width
                            labels: [qsTr("Тёмное"), qsTr("Светлое")]
                            currentIndex: Style.AppStyle.dark ? 0 : 1
                            onSelected: Style.AppStyle.dark = index === 0
                        }
                    }
                }
                Shared.Notice {
                    text: page.hub.isMock
                          ? qsTr("Демонстрационный режим: модели, загрузки и ответы тестовые. ")
                            + qsTr("История сбрасывается после закрытия.")
                          : qsTr("Модели и история чатов сохраняются после закрытия. ")
                            + qsTr("Скачивание ещё не подключено. Тема хранится до закрытия.")
                }
                Shared.ActionButton {
                    x: Style.AppStyle.horizontalPageMargin
                    width: parent.width - 2 * x
                    text: page.hub.isMock ? qsTr("Вернуться к локальным моделям") : qsTr("Открыть демо-интерфейс")
                    enabled: !page.hub.manager.importing && page.hub.generatingChatId.length === 0
                             && page.hub.activeModelId.length === 0
                    onClicked: {
                        page.hub.demoMode = !page.hub.demoMode;
                        pageStack.pop();
                    }
                }
                Shared.Surface {
                    visible: page.hub && page.hub.isMock
                    x: Style.AppStyle.horizontalPageMargin
                    width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                    height: diagnostics.height + 2 * Style.AppStyle.paddingMedium
                    Column {
                        id: diagnostics
                        x: Style.AppStyle.paddingMedium
                        y: Style.AppStyle.paddingMedium
                        width: parent.width - 2 * Style.AppStyle.paddingMedium
                        spacing: Style.AppStyle.paddingMedium
                        Label {
                            text: qsTr("Проверка демо")
                            font.pixelSize: Style.AppStyle.fontSizeMedium
                            font.bold: true
                            color: Style.AppStyle.text
                        }
                        Label {
                            width: parent.width
                            text: qsTr("Задайте сбой, затем повторите запуск или загрузку модели.")
                            wrapMode: Text.WordWrap
                            font.pixelSize: Style.AppStyle.fontSizeSmall
                            color: Style.AppStyle.secondary
                        }
                        Shared.ActionButton {
                            text: page.hub && page.hub.snapshot.failNextStart
                                  ? qsTr("Сбой запуска задан") : qsTr("Сбой запуска")
                            secondary: true
                            enabled: page.hub && !page.hub.snapshot.failNextStart
                            onClicked: page.hub.apply({ type: "failStart" })
                        }
                        Shared.ActionButton {
                            text: page.hub && page.hub.snapshot.failNextDownload
                                  ? qsTr("Сбой загрузки задан") : qsTr("Сбой загрузки")
                            secondary: true
                            enabled: page.hub && !page.hub.snapshot.failNextDownload
                            onClicked: page.hub.apply({ type: "failDownload" })
                        }
                    }
                }
            }

            Column {
                width: parent.width
                spacing: Style.AppStyle.paddingMedium
                visible: page.selectedSection === 1

                Shared.Notice {
                    text: qsTr("Эти инструкции применяются ко всем следующим ответам локальных моделей и запросам API.")
                }
                Shared.Surface {
                    x: Style.AppStyle.horizontalPageMargin
                    width: parent.width - 2 * Style.AppStyle.horizontalPageMargin
                    height: promptEditorContent.height + 2 * Style.AppStyle.paddingMedium

                    Column {
                        id: promptEditorContent
                        x: Style.AppStyle.paddingMedium
                        y: Style.AppStyle.paddingMedium
                        width: parent.width - 2 * Style.AppStyle.paddingMedium
                        spacing: Style.AppStyle.paddingMedium

                        Label {
                            text: qsTr("Как отвечать модели")
                            font.pixelSize: Style.AppStyle.fontSizeMedium
                            font.bold: true
                            color: Style.AppStyle.text
                        }
                        Rectangle {
                            id: promptEditorFrame
                            width: parent.width
                            height: Math.max(220, Math.min(page.height * 0.4, 320))
                            radius: Style.AppStyle.paddingMedium
                            color: Style.AppStyle.raised
                            border.color: Style.AppStyle.border

                            TextArea {
                                id: promptEditor
                                anchors.fill: parent
                                anchors.margins: Style.AppStyle.paddingSmall
                                text: page.promptDraft
                                placeholderText: qsTr("Напишите общие инструкции для модели")
                                labelVisible: false
                                background: null
                                textMargin: Style.AppStyle.paddingSmall
                                font.pixelSize: Style.AppStyle.fontSizeSmall
                                color: Style.AppStyle.text
                                placeholderColor: Style.AppStyle.secondary
                                cursorColor: Style.AppStyle.accent
                                wrapMode: TextEdit.Wrap
                                onTextChanged: {
                                    if (page.promptDraft !== text) {
                                        page.promptDraft = text;
                                        page.promptFeedback = "";
                                    }
                                }
                            }
                        }
                        Row {
                            id: promptActions
                            width: parent.width
                            spacing: Style.AppStyle.paddingSmall
                            Shared.ActionButton {
                                width: (parent.width - parent.spacing) / 2
                                text: qsTr("Сохранить")
                                enabled: page.promptDraft !== page.savedPrompt
                                onClicked: {
                                    if (page.hub.saveSystemPrompt(page.promptDraft)) {
                                        page.promptDraft = page.promptDraft.trim();
                                        page.savedPrompt = page.promptDraft;
                                        page.promptFeedback = qsTr("Промпт сохранён.");
                                    } else {
                                        page.promptFeedback = page.hub.errorText
                                                || qsTr("Не удалось сохранить промпт.");
                                    }
                                }
                            }
                            Shared.ActionButton {
                                width: (parent.width - parent.spacing) / 2
                                text: qsTr("Очистить")
                                secondary: true
                                enabled: page.promptDraft.length > 0
                                onClicked: {
                                    page.promptDraft = "";
                                    page.promptFeedback = qsTr("Поле очищено. ")
                                            + qsTr("Нажмите «Сохранить», чтобы применить.");
                                }
                            }
                        }
                        Label {
                            id: promptFeedbackLabel
                            width: parent.width
                            visible: text.length > 0
                            text: page.promptFeedback.length ? page.promptFeedback
                                  : page.promptDraft !== page.savedPrompt
                                  ? qsTr("Есть несохранённые изменения.") : ""
                            wrapMode: Text.WordWrap
                            font.pixelSize: Style.AppStyle.fontSizeExtraSmall
                            color: Style.AppStyle.secondary
                        }
                    }
                }
            }
        }
        VerticalScrollDecorator { }
    }
}
