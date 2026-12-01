import QtQuick 2.0
import Sailfish.Silica 1.0
import "mocks" as Data
import "features/models" as Models

ApplicationWindow {
    objectName: "applicationWindow"
    initialPage: Component {
        Models.ModelsPage { hub: demoHub }
    }
    cover: Qt.resolvedUrl("cover/DefaultCoverPage.qml")
    allowedOrientations: defaultAllowedOrientations

    // единственная точка подключения источника данных; заменить адаптером реальных сервисов.
    Data.MockHub { id: demoHub }
}
