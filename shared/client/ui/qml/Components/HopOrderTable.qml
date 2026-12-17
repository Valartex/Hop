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
    property int dragIndex: -1
    property int dropIndex: -1
    property real dragTranslation: 0
    property real dragPointerY: 0
    property real dragStartY: 0
    property real dragStartContentY: 0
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
    Layout.preferredHeight: HopStyle.mobile ? Math.max(72, Math.min(440, list.contentHeight + 2)) : -1
    activeFocusOnTab: true
    Accessible.role: Accessible.Table
    onCountChanged: if (currentIndex >= count)
        currentIndex = count - 1
    onRowsChanged: cancelDrag()
    onMovementEnabledChanged: if (!movementEnabled) cancelDrag()

    function cancelDrag() {
        dragIndex = -1;
        dropIndex = -1;
        dragTranslation = 0;
    }
    function beginDrag(row, sceneY) {
        dragStartY = sceneY;
        dragStartContentY = list.contentY;
        dragIndex = row;
        dropIndex = row;
        updateDrag(sceneY);
    }
    function updateDrag(sceneY) {
        if (dragIndex < 0) return;
        dragPointerY = sceneY;
        dragTranslation = sceneY - dragStartY + list.contentY - dragStartContentY;
        const source = list.itemAtIndex(dragIndex);
        if (!source) { cancelDrag(); return; }
        const center = list.mapFromItem(null, 0, sceneY).y + list.contentY;
        let destination = dragIndex;
        for (let row = 0; row < count; ++row) {
            const item = list.itemAtIndex(row);
            if (!item) continue;
            if (row < dragIndex && center < item.y + item.height / 2) { destination = row; break; }
            if (row > dragIndex && center > item.y + item.height / 2) destination = row;
        }
        dropIndex = destination;
    }
    function finishDrag() {
        const from = dragIndex, to = dropIndex;
        cancelDrag();
        if (from >= 0 && to >= 0 && from !== to && movementEnabled)
            Qt.callLater(function() { root.moveRequested(from, to - from); });
    }
    Timer {
        interval: 32
        repeat: true
        running: root.dragIndex >= 0
        onTriggered: {
            const localY = list.mapFromItem(null, 0, root.dragPointerY).y;
            const step = localY < 40 ? -8 : localY > list.height - 40 ? 8 : 0;
            if (step) {
                list.contentY = Math.max(list.originY, Math.min(list.originY + Math.max(0, list.contentHeight - list.height), list.contentY + step));
                root.updateDrag(root.dragPointerY);
            }
        }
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
                spacing: HopStyle.mobile ? 8 : 0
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
                    height: HopStyle.mobile ? mobileContent.implicitHeight + 20 : root.rowHeight
                    radius: HopStyle.mobile ? HopStyle.radius : 0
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
                    SwipeDelegate {
                        id: mobileSwipe
                        objectName: root.objectName + "Swipe_" + tableRow.index
                        anchors.fill: parent
                        visible: HopStyle.mobile
                        padding: 0
                        swipe.enabled: root.editingEnabled && root.removalEnabled && root.dragIndex < 0
                        onClicked: root.selectRow(tableRow.index)
                        background: Rectangle {
                            radius: HopStyle.radius
                            color: root.dragIndex === tableRow.index || root.currentIndex === tableRow.index ? HopStyle.section : HopStyle.surface
                            border.width: root.dragIndex === tableRow.index ? 1 : 0
                            border.color: HopStyle.accent
                        }
                        swipe.right: Item {
                            width: 64
                            height: mobileSwipe.height
                            anchors.right: parent.right
                            HopButton {
                                objectName: root.objectName + "Delete_" + tableRow.index
                                anchors.centerIn: parent
                                width: 48; height: 48
                                iconOnly: true
                                iconName: "delete"
                                text: qsTr("Удалить")
                                emphasized: true
                                emphasisColor: HopStyle.danger
                                enabled: root.editingEnabled && root.removalEnabled
                                onClicked: { mobileSwipe.swipe.close(); root.removeRequested(tableRow.index); }
                            }
                        }
                        contentItem: Item {
                            implicitHeight: mobileContent.implicitHeight + 20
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
                                    HopRefreshButton {
                                        visible: root.hasRefreshAction && tableRow.modelData.sourceRule === true
                                        enabled: root.editingEnabled && root.removalEnabled && !tableRow.modelData.updating
                                        onClicked: root.refreshRequested(tableRow.index)
                                    }
                                    Item {
                                        objectName: root.objectName + "Drag_" + tableRow.index
                                        Layout.preferredWidth: 48
                                        Layout.preferredHeight: 48
                                        enabled: root.movementEnabled
                                        opacity: enabled ? 1 : 0.38
                                        activeFocusOnTab: true
                                        Accessible.role: Accessible.Button
                                        Accessible.name: qsTr("Переместить")
                                        Accessible.description: qsTr("Перетащите для изменения порядка")
                                        Keys.onUpPressed: if (tableRow.index > 0) root.moveRequested(tableRow.index, -1)
                                        Keys.onDownPressed: if (tableRow.index + 1 < root.count) root.moveRequested(tableRow.index, 1)
                                        Column {
                                            anchors.centerIn: parent
                                            spacing: 4
                                            Repeater {
                                                model: 3
                                                Rectangle { width: 20; height: 2; radius: 1; color: HopStyle.muted }
                                            }
                                        }
                                        DragHandler {
                                            id: reorderDrag
                                            target: null
                                            enabled: root.movementEnabled
                                            xAxis.enabled: false
                                            grabPermissions: PointerHandler.CanTakeOverFromAnything | PointerHandler.ApprovesCancellation
                                            onActiveChanged: {
                                                if (active) {
                                                    mobileSwipe.swipe.close();
                                                    root.beginDrag(tableRow.index, centroid.scenePosition.y);
                                                } else root.finishDrag();
                                            }
                                            onCentroidChanged: if (active) root.updateDrag(centroid.scenePosition.y)
                                            onCanceled: root.cancelDrag()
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
