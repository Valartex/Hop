import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import Style 1.0
Dialog {
    Material.theme: HopStyle.dark ? Material.Dark : Material.Light
    id: control
    focus: true
    parent: Overlay.overlay
    readonly property real viewportTop: typeof PageController !== "undefined" ? PageController.safeAreaTopMargin : 0
    readonly property real viewportBottom: typeof PageController !== "undefined" ? Math.max(PageController.safeAreaBottomMargin, PageController.imeHeight) : 0
    readonly property real maximumHeight: Math.max(0, (parent ? parent.height : 640) - viewportTop - viewportBottom - 32)
    x: parent ? (parent.width - width) / 2 : 0
    y: viewportTop + 16 + (maximumHeight - height) / 2
    height: Math.min(implicitHeight, maximumHeight)
    padding: maximumHeight < 240 ? 16 : 24
    font.family: "Roboto"
    font.pixelSize: 14
    Material.roundedScale: Material.ExtraLargeScale
    Material.accent: HopStyle.accent
    background: Rectangle { radius: 28; color: HopStyle.surface }
    Overlay.modal: Rectangle { color: "#99000000" }
    header: Item {
        width: control.width
        implicitWidth: 0
        implicitHeight: visible ? titleLabel.contentHeight + 40 : 0
        visible: control.title.length > 0 && control.maximumHeight >= 240
        Text {
            id: titleLabel
            objectName: "hopDialogTitle"
            x: 24; y: 24
            width: control.width - 88
            height: contentHeight
            text: control.title
            color: HopStyle.text
            font.family: "Roboto"
            font.pixelSize: 24
            font.weight: Font.Normal
            wrapMode: Text.WordWrap
        }
        HopButton {
            objectName: "hopDialogDismiss"
            anchors.right: parent.right; anchors.rightMargin: 8
            anchors.verticalCenter: titleLabel.verticalCenter
            text: qsTr("Закрыть"); iconOnly: true; iconName: "close"
            onClicked: control.reject()
        }
    }
    footer: DialogButtonBox {
        standardButtons: control.standardButtons & ~Dialog.Cancel
        visible: count > 0
        leftPadding: 24; rightPadding: 24; topPadding: 0; bottomPadding: 16
        background: Item {}
        delegate: HopButton { flat: true; implicitWidth: Math.max(48, implicitContentWidth + 24) }
    }
}
