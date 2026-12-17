import QtQuick
import QtQuick.Controls
import Style 1.0

SwipeDelegate {
    id: root
    default property alias rowContent: body.data
    property real rowHeight: 64
    property color containerColor: HopStyle.surface
    property real cornerRadius: 16
    property bool raised: false
    property bool revealEnabled: true
    property bool deleteEnabled: true
    readonly property bool removalAvailable: enabled && deleteEnabled
    readonly property color actionForeground: removalAvailable ? (HopStyle.mobile ? HopStyle.errorContainerText : HopStyle.background) : HopStyle.muted
    property string disabledReason: qsTr("Дождитесь завершения операции")
    property string deleteObjectName: objectName + "Delete"
    signal removeRequested()
    signal blockedRequested(string reason)
    implicitHeight: rowHeight
    padding: 0
    horizontalPadding: 0
    verticalPadding: 0
    swipe.enabled: revealEnabled
    function requestRemoval() {
        if (!removalAvailable) { blockedRequested(disabledReason); return; }
        removeRequested();
    }
    background: Rectangle {
        radius: root.raised ? 24 : root.cornerRadius
        color: root.containerColor
        border.width: root.raised ? 1 : 0
        border.color: HopStyle.accent
        Behavior on radius { enabled: !HopStyle.mobile || HopStyle.motionEnabled; SpringAnimation { spring: 5; damping: 0.8 } }
    }
    contentItem: Item { id: body; implicitHeight: root.rowHeight }
    swipe.right: Item {
        id: action
        objectName: root.deleteObjectName
        width: 72; height: root.height
        anchors.right: parent.right
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Удалить")
        Accessible.description: root.removalAvailable ? "" : root.disabledReason
        Accessible.onPressAction: root.requestRemoval()
        SwipeDelegate.onClicked: root.requestRemoval()
        Rectangle {
            anchors.centerIn: parent
            width: 48; height: 48
            radius: action.SwipeDelegate.pressed ? 14 : 24
            color: root.removalAvailable ? (HopStyle.mobile ? HopStyle.errorContainer : HopStyle.danger) : HopStyle.section
            opacity: root.removalAvailable ? 1 : 0.5
            Behavior on radius { enabled: !HopStyle.mobile || HopStyle.motionEnabled; SpringAnimation { spring: 5; damping: 0.8 } }
            Item {
                anchors.centerIn: parent; width: 24; height: 24
                Rectangle { x: 6; y: 8; width: 12; height: 13; radius: 2; color: "transparent"; border.width: 2; border.color: root.actionForeground }
                Rectangle { x: 9; y: 3; width: 6; height: 4; radius: 1; color: "transparent"; border.width: 2; border.color: root.actionForeground }
                Rectangle { x: 4; y: 6; width: 16; height: 2; radius: 1; color: root.actionForeground }
            }
            Rectangle {
                visible: !root.removalAvailable
                anchors.right: parent.right; anchors.bottom: parent.bottom
                width: 16; height: 16; radius: 8; color: HopStyle.section
                Label { anchors.centerIn: parent; text: "−"; color: HopStyle.muted; font.pixelSize: 14 }
            }
        }
    }
}
