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
    readonly property int dragIndex: reorder.from
    readonly property int dropIndex: reorder.destination
    readonly property real dragTranslation: reorder.offset
    property string mobileBadgeRole: ""
    property string removalDisabledReason: qsTr("Сначала примените или отмените изменение порядка")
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
    Layout.minimumHeight: HopStyle.mobile ? (count ? 52 : 72) : 164
    Layout.preferredHeight: HopStyle.mobile ? Math.max(count ? 52 : 72, Math.min(440, list.contentHeight + 2)) : -1
    activeFocusOnTab: true
    Accessible.role: Accessible.Table
    onCountChanged: if (currentIndex >= count)
        currentIndex = count - 1
    onRowsChanged: cancelDrag()
    onMovementEnabledChanged: if (!movementEnabled) cancelDrag()

    function cancelDrag() { reorder.cancel(); }
    HopListReorder {
        id: reorder
        view: list
        enabled: root.movementEnabled
        keys: Array.from({length: root.count}, (_, index) => String(index))
        itemAt: function(row) { return list.itemAtIndex(row); }
        onMoved: function(key, from, to) { root.moveRequested(from, to - from); }
    }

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
                objectName: root.objectName + "View"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: root.rows
                spacing: HopStyle.mobile ? 2 : 0
                contentWidth: root.columnAreaWidth
                flickableDirection: !HopStyle.mobile && root.minimumColumnsWidth > 0 ? Flickable.AutoFlickIfNeeded : Flickable.VerticalFlick
                currentIndex: root.currentIndex
                interactive: root.dragIndex < 0 && (!HopStyle.mobile || contentHeight > height + 1)
                cacheBuffer: root.dragIndex >= 0 ? height + Math.abs(root.dragTranslation) : 320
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
                    height: HopStyle.mobile ? Math.max(52, mobileContent.implicitHeight + 4) : root.rowHeight
                    radius: HopStyle.mobile ? 8 : 0
                    color: HopStyle.mobile ? "transparent" : root.currentIndex === index ? HopStyle.section : rowHover.hovered ? HopStyle.hover : index % 2 ? HopStyle.background : HopStyle.surface
                    border.width: !HopStyle.mobile && root.currentIndex === index ? 1 : 0
                    border.color: HopStyle.accent
                    z: root.dragIndex === index ? 2 : 0
                    transform: Translate { y: root.dragIndex === tableRow.index ? root.dragTranslation : 0 }
                    Accessible.role: Accessible.Row
                    Accessible.selectable: true
                    Accessible.selected: root.currentIndex === index
                    Accessible.name: root.columns.map(column => root.cellText(modelData, column, index)).join(", ")
                    Accessible.onPressAction: root.selectRow(index)
                    HoverHandler {
                        id: rowHover
                    }
                    TapHandler {
                        enabled: !HopStyle.mobile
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
                    HopSwipeRow {
                        id: mobileSwipe
                        objectName: root.objectName + "Swipe_" + tableRow.index
                        anchors.fill: parent
                        visible: HopStyle.mobile
                        rowHeight: tableRow.height
                        cornerRadius: 8
                        raised: root.dragIndex === tableRow.index
                        containerColor: raised || root.currentIndex === tableRow.index ? HopStyle.section : HopStyle.surface
                        revealEnabled: root.dragIndex < 0
                        deleteEnabled: root.editingEnabled && root.removalEnabled
                        disabledReason: !enabled || !root.editingEnabled ? qsTr("Дождитесь завершения операции") : root.removalDisabledReason
                        deleteObjectName: root.objectName + "Delete_" + tableRow.index
                        onClicked: root.selectRow(tableRow.index)
                        onRemoveRequested: root.removeRequested(tableRow.index)
                        onBlockedRequested: function(reason) {
                            if (typeof PageController !== "undefined") PageController.showNotificationMessage(reason);
                        }
                        ColumnLayout {
                            id: mobileContent
                            visible: HopStyle.mobile
                            x: 12; y: 2
                            width: tableRow.width - 16
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    text: tableRow.index + 1
                                    color: HopStyle.muted
                                    font.pixelSize: 12
                                    Layout.minimumWidth: 14
                                    Layout.alignment: Qt.AlignVCenter
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    Layout.alignment: Qt.AlignVCenter
                                    Layout.topMargin: 4; Layout.bottomMargin: 4
                                    spacing: 2
                                    Label {
                                        objectName: root.objectName + "MobileTitle_" + tableRow.index
                                        Layout.fillWidth: true
                                        text: tableRow.modelData[root.mobileTitleRole] || ""
                                        textFormat: Text.PlainText
                                        color: HopStyle.text
                                        font.pixelSize: 15
                                        font.weight: Font.Medium
                                        wrapMode: Text.Wrap
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Layout.minimumHeight: 20
                                        spacing: 4
                                        Label {
                                            Layout.fillWidth: true
                                            Layout.minimumWidth: 0
                                            text: root.mobileSubtitleRoles.map(role => tableRow.modelData[role] || "").filter(value => value.length).join(" · ")
                                            visible: text.length > 0
                                            textFormat: Text.PlainText
                                            color: HopStyle.muted
                                            font.pixelSize: 12
                                            wrapMode: Text.Wrap
                                        }
                                        HopStatusChip {
                                            objectName: root.objectName + "Restricted_" + tableRow.index
                                            visible: root.mobileBadgeRole.length > 0 && tableRow.modelData[root.mobileBadgeRole] === true
                                            compact: true; text: qsTr("БС"); description: qsTr("Обход БС")
                                        }
                                    }
                                }
                                HopRefreshButton {
                                    visible: root.hasRefreshAction && tableRow.modelData.sourceRule === true
                                    enabled: root.editingEnabled && root.removalEnabled && !tableRow.modelData.updating
                                    onClicked: root.refreshRequested(tableRow.index)
                                }
                                HopDragHandle {
                                    objectName: root.objectName + "Drag_" + tableRow.index
                                    enabled: root.movementEnabled
                                    onStarted: function(sceneY) { mobileSwipe.swipe.close(); reorder.begin(tableRow.index, sceneY); }
                                    onMoved: function(sceneY) { reorder.update(sceneY); }
                                    onFinished: reorder.finish()
                                    onCanceled: reorder.cancel()
                                    onStepRequested: function(delta) {
                                        if (tableRow.index + delta >= 0 && tableRow.index + delta < root.count)
                                            root.moveRequested(tableRow.index, delta);
                                    }
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                visible: autoUpdate.active || updateDetails.text.length > 0
                                spacing: 8
                                Loader {
                                    id: autoUpdate
                                    Layout.preferredWidth: updateDetails.visible ? Math.min(170, mobileContent.width * 0.55) : mobileContent.width
                                    Layout.minimumWidth: 0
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
                                    id: updateDetails
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    Layout.alignment: Qt.AlignVCenter
                                    visible: root.mobileDetailRole.length > 0 && text.length > 0
                                    text: tableRow.modelData[root.mobileDetailRole] || ""
                                    color: HopStyle.muted
                                    font.pixelSize: 12
                                    wrapMode: Text.Wrap
                                }
                            }
                        }
                    }
                    Rectangle {
                        visible: HopStyle.mobile && root.dragIndex >= 0 && root.dropIndex !== root.dragIndex && root.dropIndex === tableRow.index
                        width: parent.width
                        height: 3
                        y: root.dropIndex < root.dragIndex ? -5 : parent.height + 2
                        color: HopStyle.accent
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
