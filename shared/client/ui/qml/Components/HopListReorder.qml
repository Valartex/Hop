import QtQuick

QtObject {
    id: root
    property var view: null
    property var keys: []
    property var itemAt: null
    property bool enabled: true
    property string key: ""
    property int from: -1
    property int destination: -1
    property real offset: 0
    property real pointerY: 0
    property real startY: 0
    property real startContentY: 0
    readonly property bool active: from >= 0
    signal moved(string key, int from, int to)
    onEnabledChanged: if (!enabled) cancel()
    onKeysChanged: cancel()

    function cancel() { from = -1; destination = -1; key = ""; offset = 0; }
    function begin(row, sceneY) {
        if (!enabled || !view || row < 0 || row >= keys.length) return;
        startY = sceneY; startContentY = view.contentY;
        key = String(keys[row]); from = row; destination = row;
        update(sceneY);
    }
    function update(sceneY) {
        if (!active || !view || !itemAt) return;
        pointerY = sceneY;
        offset = sceneY - startY + view.contentY - startContentY;
        const position = view.mapFromItem(null, 0, sceneY).y + view.contentY;
        let target = from;
        for (let row = 0; row < keys.length; ++row) {
            const item = itemAt(row);
            if (!item) continue;
            if (row < from && position < item.y + item.height / 2) { target = row; break; }
            if (row > from && position > item.y + item.height / 2) target = row;
        }
        destination = target;
    }
    function finish() {
        const id = key, source = from, target = destination;
        cancel();
        if (enabled && source >= 0 && target >= 0 && source !== target)
            Qt.callLater(function() { root.moved(id, source, target); });
    }
    property Timer scrollTimer: Timer {
        interval: 32; repeat: true; running: root.active
        onTriggered: {
            const localY = root.view.mapFromItem(null, 0, root.pointerY).y;
            const step = localY < 40 ? -8 : localY > root.view.height - 40 ? 8 : 0;
            if (!step) return;
            root.view.contentY = Math.max(root.view.originY,
                Math.min(root.view.originY + Math.max(0, root.view.contentHeight - root.view.height), root.view.contentY + step));
            root.update(root.pointerY);
        }
    }
}
