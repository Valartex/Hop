import QtQuick
import QtQuick.Controls
import Style 1.0

Rectangle {
    id: root
    property string text: ""
    implicitWidth: caption.implicitWidth + 20
    implicitHeight: Math.max(24, caption.implicitHeight + 8)
    radius: height / 2
    color: HopStyle.mobile ? HopStyle.accentContainer : HopStyle.section
    Label {
        id: caption; anchors.centerIn: parent
        text: root.text; textFormat: Text.PlainText
        color: HopStyle.mobile ? HopStyle.accentContainerText : HopStyle.text
        font.pixelSize: 12; font.weight: Font.Medium
    }
}
