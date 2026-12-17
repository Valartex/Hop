import QtQuick
import QtQuick.Controls
import Style 1.0

Rectangle {
    id: root
    property string text: ""
    property bool compact: false
    property string description: text
    implicitWidth: caption.implicitWidth + (compact ? 12 : 20)
    implicitHeight: Math.max(compact ? 20 : 24, caption.implicitHeight + (compact ? 4 : 8))
    Accessible.role: Accessible.StaticText
    Accessible.name: description
    radius: height / 2
    color: HopStyle.mobile ? HopStyle.accentContainer : HopStyle.section
    Label {
        id: caption; anchors.centerIn: parent
        text: root.text; textFormat: Text.PlainText
        color: HopStyle.mobile ? HopStyle.accentContainerText : HopStyle.text
        font.pixelSize: 12; font.weight: Font.Medium
    }
}
