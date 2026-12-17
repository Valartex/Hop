import QtQuick
import "../Controls2"
PageType {
    enableTimer: false
    Loader {
        anchors.fill: parent
        source: Qt.application.name === "Hop" ? "PageImportReviewHop.qml" : "PageSetupWizardViewConfigLegacy.qml"
    }
}
