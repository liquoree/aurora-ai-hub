import QtQuick 2.0
import Sailfish.Silica 1.0
import "../../shared/components" as Shared
import "../../shared/style" as Style

Shared.AppPage {
    id: page
    property var hub

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingMedium

        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium

            Shared.ScreenHeader {
                title: qsTr("Настройки")
                subtitle: qsTr("Пусть всё будет по-вашему")
                backVisible: true
                onBackRequested: pageStack.pop()
            }
            Shared.Surface {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: appearance.height + 2 * Theme.paddingMedium
                Column {
                    id: appearance
                    x: Theme.paddingMedium
                    y: Theme.paddingMedium
                    width: parent.width - 2 * Theme.paddingMedium
                    spacing: Theme.paddingMedium
                    Label {
                        text: qsTr("Оформление")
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
                text: page.hub.isMock ? qsTr("Демонстрационный режим: модели, загрузки и ответы тестовые. История сбрасывается после закрытия.")
                                     : qsTr("Модели и история чатов сохраняются после закрытия. Скачивание ещё не подключено. Тема хранится до закрытия.")
            }
            Shared.ActionButton {
                x: Theme.horizontalPageMargin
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
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: diagnostics.height + 2 * Theme.paddingMedium
                Column {
                    id: diagnostics
                    x: Theme.paddingMedium
                    y: Theme.paddingMedium
                    width: parent.width - 2 * Theme.paddingMedium
                    spacing: Theme.paddingMedium
                    Label {
                        text: qsTr("Проверка демо")
                        font.bold: true
                        color: Style.AppStyle.text
                    }
                    Label {
                        width: parent.width
                        text: qsTr("Задайте сбой, затем повторите запуск или загрузку модели.")
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.fontSizeSmall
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
        VerticalScrollDecorator { }
    }
}
