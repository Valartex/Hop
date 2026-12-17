import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Style 1.0
import "../Controls2"
import "../Components"

PageType {
    id: root
    enableTimer: false
    Connections {
        target: ImportController
        function onImportFinished() { PageController.showBusyIndicator(false); PageController.goToPageHome() }
        function onImportErrorOccurred(error, goToPageHome) { PageController.showBusyIndicator(false) }
    }
    ScrollView {
        id: reviewScroll
        anchors.fill: parent
        anchors.margins: HopStyle.mobile ? 16 : 20
        contentWidth: availableWidth
        clip: true
    ColumnLayout {
        width: reviewScroll.availableWidth
        spacing: 16
        Label { visible: !HopStyle.mobile; Layout.fillWidth: true; text: qsTr("Добавление конфигурации"); font.pixelSize: 22; color: HopStyle.text; wrapMode: Text.Wrap }
        RowLayout {
            Layout.fillWidth: true
            Label { Layout.fillWidth: true; text: ImportController.configFileName || qsTr("Ссылка подключения"); textFormat: Text.PlainText; color: HopStyle.muted; wrapMode: Text.Wrap }
            HopButton { objectName: "hopImportReviewDismiss"; visible: HopStyle.mobile; iconOnly: true; iconName: "close"; text: qsTr("Закрыть"); onClicked: PageController.goToPageHome() }
        }
        Label {
            Layout.fillWidth: true
            visible: ImportController.maliciousWarningText.length > 0
            text: ImportController.maliciousWarningText
            textFormat: Text.PlainText
            color: HopStyle.danger
            wrapMode: Text.WordWrap
        }
        HopCheckBox { id: convertWireGuard; Layout.fillWidth: true; visible: ImportController.isNativeWireGuardConfig; text: qsTr("Преобразовать WireGuard в AmneziaWG"); checked: false }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            HopButton {
                text: qsTr("Добавить")
                displayText: HopStyle.mobile ? text : "+"
                Accessible.name: text
                iconOnly: !HopStyle.mobile
                implicitWidth: HopStyle.mobile ? 112 : 160
                Layout.fillWidth: HopStyle.mobile
                ToolTip.visible: hovered
                ToolTip.text: text
                emphasized: true
                onClicked: {
                    if (convertWireGuard.visible && convertWireGuard.checked) ImportController.processNativeWireGuardConfig()
                    PageController.showBusyIndicator(true)
                    ImportController.importConfig()
                }
            }
            HopButton { visible: !HopStyle.mobile; text: qsTr("Отмена"); implicitWidth: HopStyle.mobile ? 112 : 160; Layout.fillWidth: HopStyle.mobile; onClicked: PageController.goToPageHome() }
        }
    }
    }
}
