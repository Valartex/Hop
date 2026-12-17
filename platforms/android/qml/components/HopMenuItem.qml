import QtQuick
import QtQuick.Controls
import Style 1.0
MenuItem {
    id: control
    implicitHeight: 48
    font.family: "Roboto"
    font.pixelSize: 14
    background: Rectangle {
        anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8
        radius: control.down ? 12 : 20
        color: control.highlighted ? HopStyle.accentContainer : control.hovered ? HopStyle.hover : "transparent"
        Behavior on radius { enabled: !HopStyle.mobile || HopStyle.motionEnabled; SpringAnimation { spring: 5; damping: 0.8 } }
    }
}
