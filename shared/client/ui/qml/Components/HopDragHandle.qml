import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Style 1.0

Item {
    id: root
    implicitWidth: 48; implicitHeight: 48
    Layout.preferredWidth: 48; Layout.preferredHeight: 48
    activeFocusOnTab: true
    opacity: enabled ? 1 : 0.38
    Accessible.role: Accessible.Button
    Accessible.name: qsTr("Переместить")
    Accessible.description: qsTr("Перетащите для изменения порядка")
    signal started(real sceneY)
    signal moved(real sceneY)
    signal finished()
    signal canceled()
    signal stepRequested(int delta)
    Keys.onUpPressed: stepRequested(-1)
    Keys.onDownPressed: stepRequested(1)
    Rectangle {
        anchors.centerIn: parent
        width: 40; height: 40
        radius: drag.active ? 12 : 20
        color: drag.active || root.activeFocus ? (HopStyle.mobile ? HopStyle.accentContainer : HopStyle.section) : "transparent"
        Behavior on radius { enabled: !HopStyle.mobile || HopStyle.motionEnabled; SpringAnimation { spring: 5; damping: 0.8 } }
    }
    Column {
        anchors.centerIn: parent; spacing: 4
        Repeater { model: 3; Rectangle { width: 20; height: 2; radius: 1; color: HopStyle.muted } }
    }
    DragHandler {
        id: drag; target: null; enabled: root.enabled; xAxis.enabled: false
        grabPermissions: PointerHandler.CanTakeOverFromAnything | PointerHandler.ApprovesCancellation
        onActiveChanged: if (active) root.started(centroid.scenePosition.y); else root.finished()
        onCentroidChanged: if (active) root.moved(centroid.scenePosition.y)
        onCanceled: root.canceled()
    }
}
