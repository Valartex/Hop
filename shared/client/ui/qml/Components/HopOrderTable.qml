import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Style 1.0

ColumnLayout {
    id: root
    property var rows: []
    property var columns: []
    property int currentIndex: -1
    property bool editingEnabled: true
    property bool removalEnabled: true
    property bool movementEnabled: editingEnabled
    property bool hasRefreshAction: false
    property real minimumColumnsWidth: 0
    property string emptyText: ""
    property string mobileTitleRole: ""
    property var mobileSubtitleRoles: []
    property string mobileDetailRole: ""
    readonly property var mobileCheckboxColumn: columns.find(column => column.checkbox) || null
    readonly property int count: rows ? rows.length : 0
    readonly property bool hasSelection: currentIndex >= 0 && currentIndex < count
    readonly property real rowHeight: HopStyle.mobile ? 48 : 40
    readonly property real columnAreaWidth: Math.max(HopStyle.mobile ? 0 : minimumColumnsWidth, frame.width - 2 - (scroll.visible ? scroll.width : 0))
    signal moveRequested(int row, int delta)
    signal removeRequested(int row)
    signal refreshRequested(int row)
    signal cellToggled(int row, string role, bool checked)
    spacing: 8
    Layout.minimumWidth: 0
    Layout.minimumHeight: HopStyle.mobile ? 72 : 164
    Layout.preferredHeight: HopStyle.mobile ? Math.max(72, Math.min(440, list.contentHeight)) : -1
    activeFocusOnTab: true
    Accessible.role: Accessible.Table
    onCountChanged: if (currentIndex >= count)
        currentIndex = count - 1

    function selectRow(row) {
        currentIndex = row >= 0 && row < count ? row : -1;
        forceActiveFocus();
        if (hasSelection)
            list.positionViewAtIndex(currentIndex, ListView.Contain);
    }
    function cellText(row, column, index) {
        return column.role === "row" ? String(index + 1) : String(row[column.role] || "");
    }
    function columnWidth(index) {
        let fixed = 0, weights = 0;
        for (const column of columns) {
            if (column.stretch)
                weights += column.stretch;
            else
                fixed += column.width || 0;
        }
        const column = columns[index];
        return column.stretch ? Math.max(0, columnAreaWidth - fixed) * column.stretch / weights : column.width || 0;
    }
    Keys.onUpPressed: selectRow(Math.max(0, currentIndex - 1))
    Keys.onDownPressed: selectRow(Math.min(count - 1, currentIndex + 1))
    Keys.onPressed: function (event) {
        if (event.key === Qt.Key_Home)
            selectRow(0);
        else if (event.key === Qt.Key_End)
            selectRow(count - 1);
        else if (event.key === Qt.Key_Delete && editingEnabled && removalEnabled && hasSelection)
            removeRequested(currentIndex);
        else {
            event.accepted = false;
            return;
        }
        event.accepted = true;
    }

    RowLayout {
        visible: !HopStyle.mobile
        Layout.fillWidth: true
        spacing: 6
        HopButton {
            objectName: root.objectName + "Up"
            text: "↑"
            iconOnly: true
            enabled: root.movementEnabled && root.hasSelection && root.currentIndex > 0
            Accessible.name: qsTr("Выше")
            ToolTip.visible: hovered
            ToolTip.text: Accessible.name
            onClicked: root.moveRequested(root.currentIndex, -1)
        }
        HopButton {
            objectName: root.objectName + "Down"
            text: "↓"
            iconOnly: true
            enabled: root.movementEnabled && root.hasSelection && root.currentIndex + 1 < root.count
            Accessible.name: qsTr("Ниже")
            ToolTip.visible: hovered
            ToolTip.text: Accessible.name
            onClicked: root.moveRequested(root.currentIndex, 1)
        }
        HopButton {
            objectName: root.objectName + "Remove"
            text: "×"
            iconOnly: true
            Accessible.name: qsTr("Удалить")
            ToolTip.visible: hovered
            ToolTip.text: Accessible.name
            enabled: root.editingEnabled && root.removalEnabled && root.hasSelection
            onClicked: root.removeRequested(root.currentIndex)
        }
        HopRefreshButton {
            objectName: root.objectName + "Refresh"
            visible: root.hasRefreshAction
            text: qsTr("Обновить")
            enabled: root.hasRefreshAction && root.editingEnabled && root.removalEnabled && root.hasSelection && root.rows[root.currentIndex].sourceRule === true && !root.rows[root.currentIndex].updating
            onClicked: root.refreshRequested(root.currentIndex)
        }
        Item {
            Layout.fillWidth: true
        }
    }
    Rectangle {
        id: frame
        Layout.fillWidth: true
        Layout.fillHeight: true
        color: HopStyle.mobile ? "transparent" : HopStyle.background
        border.width: HopStyle.mobile ? 0 : 1
        border.color: HopStyle.border
        radius: HopStyle.radius
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 1
            spacing: 0
            Rectangle {
                id: tableHeader
                visible: !HopStyle.mobile
                Layout.fillWidth: true
                implicitHeight: HopStyle.mobile ? Math.max(36, ...Array.from(headerCells.children).map(cell => cell.implicitHeight + 12)) : 36
                color: HopStyle.section
                clip: true
                Row {
                    id: headerCells
                    x: -list.contentX
                    Repeater {
                        model: root.columns
                        Label {
                            required property var modelData
                            required property int index
                            width: root.columnWidth(index)
                            height: tableHeader.height
                            text: modelData.title
                            color: HopStyle.text
                            font.weight: Font.DemiBold
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 10
                            rightPadding: 10
                            wrapMode: HopStyle.mobile ? Text.Wrap : Text.NoWrap
                            elide: HopStyle.mobile ? Text.ElideNone : Text.ElideRight
                            Rectangle {
                                visible: parent.index > 0
                                width: 1
                                height: parent.height
                                color: HopStyle.border
                            }
                        }
                    }
                }
            }
            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: root.rows
                spacing: HopStyle.mobile ? 8 : 0
                contentWidth: root.columnAreaWidth
                flickableDirection: !HopStyle.mobile && root.minimumColumnsWidth > 0 ? Flickable.AutoFlickIfNeeded : Flickable.VerticalFlick
                currentIndex: root.currentIndex
                keyNavigationEnabled: false
                ScrollBar.vertical: HopScrollBar {
                    id: scroll
                }
                ScrollBar.horizontal: HopScrollBar {
                    policy: !HopStyle.mobile && root.minimumColumnsWidth > 0 && size < 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                }
                delegate: Rectangle {
                    id: tableRow
                    required property var modelData
                    required property int index
                    objectName: root.objectName + "_row_" + index
                    width: root.columnAreaWidth
                    height: HopStyle.mobile ? mobileContent.implicitHeight + 20 : root.rowHeight
                    radius: HopStyle.mobile ? HopStyle.radius : 0
                    color: root.currentIndex === index ? HopStyle.section : rowHover.hovered ? HopStyle.hover : HopStyle.mobile ? HopStyle.surface : index % 2 ? HopStyle.background : HopStyle.surface
                    border.width: root.currentIndex === index ? 1 : 0
                    border.color: HopStyle.accent
                    Accessible.role: Accessible.Row
                    Accessible.selectable: true
                    Accessible.selected: root.currentIndex === index
                    Accessible.name: root.columns.map(column => root.cellText(modelData, column, index)).join(", ")
                    Accessible.onPressAction: root.selectRow(index)
                    HoverHandler {
                        id: rowHover
                    }
                    TapHandler {
                        onTapped: root.selectRow(tableRow.index)
                    }
                    Row {
                        id: cells
                        visible: !HopStyle.mobile
                        Repeater {
                            model: root.columns
                            Item {
                                id: tableCell
                                required property var modelData
                                required property int index
                                width: root.columnWidth(index)
                                height: tableRow.height
                                implicitHeight: cellLabel.implicitHeight + 16
                                Label {
                                    id: cellLabel
                                    objectName: root.objectName + "_" + parent.modelData.role + "_" + tableRow.index
                                    anchors.fill: parent
                                    visible: !parent.modelData.checkbox
                                    text: root.cellText(tableRow.modelData, parent.modelData, tableRow.index)
                                    textFormat: Text.PlainText
                                    color: HopStyle.text
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: 10
                                    rightPadding: 10
                                    wrapMode: HopStyle.mobile ? Text.Wrap : Text.NoWrap
                                    elide: HopStyle.mobile ? Text.ElideNone : parent.modelData.elideMiddle ? Text.ElideMiddle : Text.ElideRight
                                    ToolTip.visible: cellHover.hovered && truncated
                                    ToolTip.text: text
                                    HoverHandler {
                                        id: cellHover
                                    }
                                }
                                Loader {
                                    anchors.centerIn: parent
                                    active: tableCell.modelData.checkbox === true && tableRow.modelData.sourceRule === true
                                    width: item ? item.implicitWidth : 0
                                    height: item ? item.implicitHeight : 0
                                    sourceComponent: HopCheckBox {
                                        id: autoCheck
                                        objectName: root.objectName + "_auto_" + tableRow.index
                                        checked: Boolean(tableRow.modelData[tableCell.modelData.role])
                                        enabled: root.editingEnabled && root.removalEnabled
                                        Accessible.name: tableCell.modelData.title
                                        ToolTip.visible: hovered
                                        ToolTip.text: qsTr("Автоматически обновлять каждый день")
                                        onClicked: {
                                            root.cellToggled(tableRow.index, tableCell.modelData.role, checked);
                                            checked = Qt.binding(function () {
                                                return Boolean(tableRow.modelData[tableCell.modelData.role]);
                                            });
                                        }
                                    }
                                }
                                Rectangle {
                                    visible: parent.index > 0
                                    width: 1
                                    height: parent.height
                                    color: HopStyle.border
                                    opacity: 0.5
                                }
                            }
                        }
                    }
                    ColumnLayout {
                        id: mobileContent
                        visible: HopStyle.mobile
                        x: 12; y: 10
                        width: tableRow.width - 24
                        spacing: 6
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            Label {
                                text: tableRow.index + 1
                                color: HopStyle.muted
                                font.pixelSize: 14
                                Layout.minimumWidth: 16
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                spacing: 4
                                Label {
                                    objectName: root.objectName + "MobileTitle_" + tableRow.index
                                    Layout.fillWidth: true
                                    text: tableRow.modelData[root.mobileTitleRole] || ""
                                    textFormat: Text.PlainText
                                    color: HopStyle.text
                                    font.pixelSize: 16
                                    font.weight: Font.Medium
                                    wrapMode: Text.Wrap
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: root.mobileSubtitleRoles.map(role => tableRow.modelData[role] || "").filter(value => value.length).join(" · ")
                                    visible: text.length > 0
                                    textFormat: Text.PlainText
                                    color: HopStyle.muted
                                    font.pixelSize: 14
                                    wrapMode: Text.Wrap
                                }
                            }
                            HopButton {
                                objectName: root.objectName + "Menu_" + tableRow.index
                                text: "…"
                                iconOnly: true
                                Accessible.name: qsTr("Действия")
                                onClicked: rowMenu.popup()
                                HopMenu {
                                    id: rowMenu
                                    HopMenuItem {
                                        objectName: root.objectName + "MoveUp_" + tableRow.index
                                        text: qsTr("Выше")
                                        enabled: root.movementEnabled && tableRow.index > 0
                                        onTriggered: root.moveRequested(tableRow.index, -1)
                                    }
                                    HopMenuItem {
                                        objectName: root.objectName + "MoveDown_" + tableRow.index
                                        text: qsTr("Ниже")
                                        enabled: root.movementEnabled && tableRow.index + 1 < root.count
                                        onTriggered: root.moveRequested(tableRow.index, 1)
                                    }
                                    HopMenuItem {
                                        text: qsTr("Обновить")
                                        visible: root.hasRefreshAction && tableRow.modelData.sourceRule === true
                                        height: visible ? implicitHeight : 0
                                        enabled: root.editingEnabled && root.removalEnabled && !tableRow.modelData.updating
                                        onTriggered: root.refreshRequested(tableRow.index)
                                    }
                                    HopMenuItem {
                                        text: qsTr("Удалить")
                                        enabled: root.editingEnabled && root.removalEnabled
                                        onTriggered: root.removeRequested(tableRow.index)
                                    }
                                }
                            }
                        }
                        Loader {
                            Layout.fillWidth: true
                            active: HopStyle.mobile && tableRow.modelData.sourceRule === true && root.mobileCheckboxColumn !== null
                            sourceComponent: HopCheckBox {
                                text: root.mobileCheckboxColumn ? root.mobileCheckboxColumn.title : ""
                                checked: Boolean(tableRow.modelData[root.mobileCheckboxColumn.role])
                                enabled: root.editingEnabled && root.removalEnabled
                                onClicked: {
                                    root.cellToggled(tableRow.index, root.mobileCheckboxColumn.role, checked)
                                    checked = Qt.binding(function() { return Boolean(tableRow.modelData[root.mobileCheckboxColumn.role]) })
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: root.mobileDetailRole.length > 0 && text.length > 0
                            text: tableRow.modelData[root.mobileDetailRole] || ""
                            color: HopStyle.muted
                            font.pixelSize: 12
                            wrapMode: Text.Wrap
                        }
                    }
                    Rectangle {
                        visible: !HopStyle.mobile
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: HopStyle.border
                        opacity: 0.5
                    }
                }
                Label {
                    anchors.centerIn: parent
                    width: parent.width - 24
                    visible: root.count === 0
                    text: root.emptyText
                    color: HopStyle.muted
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
