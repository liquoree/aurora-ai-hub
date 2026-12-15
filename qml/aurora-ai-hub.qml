import QtQuick 2.0
import Sailfish.Silica 1.0
import "features/models" as Models

ApplicationWindow {
    objectName: "applicationWindow"
    initialPage: Component {
        Models.ModelsPage { hub: modelHub }
    }
    cover: Qt.resolvedUrl("cover/DefaultCoverPage.qml")
    allowedOrientations: defaultAllowedOrientations

    // реальный список моделей; демонстрация включается отдельно в настройках.
    Models.ModelHub { id: modelHub; manager: modelManager; session: chatSession; catalog: huggingFaceCatalog }
}
