import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Style 1.0

ColumnLayout {
    id: root
    Layout.minimumWidth: 0
    property var catalog
    property bool selectionLocked: false
    readonly property var modeValues: [0, 2, 3, 4]
    readonly property bool usesPool: !root.catalog || root.catalog.mode < 3
    readonly property var preferences: typeof RefreshPreferences !== "undefined" ? RefreshPreferences : null
    readonly property bool countryInPool: !!root.catalog && (root.catalog.priorities || []).some(item => item.kind === "country" && item.key === country.currentValue)
    spacing: HopStyle.mobile ? 8 : 12
    component PolicyLabel: Label {
        color: HopStyle.text
    }
    HopComboBox {
        objectName: "hopSelectionMode"
        Layout.fillWidth: true
        model: [qsTr("Ручной выбор"), qsTr("Автоматически — по порядку пула"), qsTr("Все локации — по порядку списка"), qsTr("Все локации — по наименьшему времени ответа")]
        currentIndex: root.catalog ? root.modeValues.indexOf(root.catalog.mode) : 0
        onActivated: if (root.catalog)
            root.catalog.mode = root.modeValues[currentIndex]
    }
    HopSettingsGroup {
        objectName: "hopNetworkSelectionGroup"
        title: qsTr("Смена сети")
        visible: HopStyle.mobile
        Layout.fillWidth: true
        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            HopSwitch {
                objectName: "hopSwitchOnNetworkChange"
                Layout.fillWidth: true
                text: qsTr("Выбирать локацию при смене сети")
                checked: root.catalog ? root.catalog.switchOnNetworkChange : false
                enabled: root.catalog !== null
                onClicked: {
                    root.catalog.switchOnNetworkChange = checked
                    checked = Qt.binding(function() { return root.catalog.switchOnNetworkChange })
                }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: HopStyle.muted
                text: qsTr("При автовыборе Wi-Fi использует обычные локации, мобильная сеть — профили обхода из автопула.")
            }
            HopComboBox {
                id: restrictedMode
                objectName: "hopRestrictedNetworkMode"
                visible: !root.catalog || !root.catalog.switchOnNetworkChange || root.catalog.mode < 2
                Layout.fillWidth: true
                model: [qsTr("Обычное подключение"), qsTr("Только профили обхода белых списков"), qsTr("Автоматически при недоступности")]
                currentIndex: root.catalog ? root.catalog.restrictedMode : 0
                enabled: root.catalog !== null && !(root.catalog.switchOnNetworkChange && root.catalog.mode >= 2) && !root.selectionLocked
                onActivated: if (root.catalog) root.catalog.restrictedMode = currentIndex
            }
            Label {
                visible: restrictedMode.visible
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: HopStyle.muted
                text: root.catalog && root.catalog.restrictedMode === 2
                    ? qsTr("Сначала обычные локации, затем отмеченные профили обхода из автопула.")
                    : qsTr("Профили обхода отмечаются в меню локации.")
            }
        }
    }
    GridLayout {
        columns: HopStyle.mobile && root.width >= 320 ? 2 : 1
        Layout.alignment: Qt.AlignLeft
        Layout.fillWidth: HopStyle.mobile
        Layout.preferredWidth: HopStyle.mobile ? root.width : Math.min(HopStyle.settingsControlWidth, root.width)
        Layout.maximumWidth: root.width
        Layout.fillHeight: false
        columnSpacing: 12
        rowSpacing: 12
        ColumnLayout {
            objectName: "hopLatencyThresholdGroup"
            Layout.preferredWidth: HopStyle.mobile ? (root.width - 12) / 2 : -1
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.alignment: Qt.AlignTop
            spacing: 6
            PolicyLabel {
                id: thresholdCaption
                objectName: "hopLatencyThresholdLabel"
                Layout.preferredHeight: HopStyle.mobile ? Math.max(thresholdCaption.implicitHeight, durationCaption.implicitHeight) : -1
                text: qsTr("Задержка ответа, мс")
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            HopTextField {
                objectName: "hopLatencyThreshold"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: root.preferences ? root.preferences.latencyThreshold : 1500
                validator: IntValidator {
                    bottom: 1
                    top: 10000
                }
                onEditingFinished: {
                    if (acceptableInput && root.preferences)
                        root.preferences.latencyThreshold = Number(text);
                    text = root.preferences ? root.preferences.latencyThreshold : 1500;
                }
            }
        }
        ColumnLayout {
            objectName: "hopLatencyDurationGroup"
            Layout.preferredWidth: HopStyle.mobile ? (root.width - 12) / 2 : -1
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.alignment: Qt.AlignTop
            spacing: 6
            PolicyLabel {
                id: durationCaption
                objectName: "hopLatencyDurationLabel"
                Layout.preferredHeight: HopStyle.mobile ? Math.max(thresholdCaption.implicitHeight, durationCaption.implicitHeight) : -1
                text: qsTr("Длительность задержки, с")
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            HopTextField {
                objectName: "hopLatencyDuration"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: root.preferences ? root.preferences.latencySeconds : 60
                validator: IntValidator {
                    bottom: 15
                    top: 3600
                }
                onEditingFinished: {
                    if (acceptableInput && root.preferences)
                        root.preferences.latencySeconds = Number(text);
                    text = root.preferences ? root.preferences.latencySeconds : 60;
                }
            }
        }
    }
    HopOrderTable {
        id: poolTable
        visible: root.usesPool
        objectName: "hopPriorityList"
        Layout.fillWidth: true
        Layout.fillHeight: !HopStyle.mobile
        rows: root.catalog ? root.catalog.priorities : []
        mobileTitleRole: "locationName"
        mobileSubtitleRoles: ["serviceName"]
        mobileBadgeRole: "restrictedNetwork"
        columns: [
            {
                title: HopStyle.mobile ? qsTr("№") : qsTr("Приоритет"),
                role: "row",
                width: HopStyle.mobile ? 44 : 100
            },
            {
                title: qsTr("Подписка"),
                role: "serviceName",
                width: HopStyle.mobile ? 104 : root.width < 600 ? 140 : 220
            },
            {
                title: qsTr("Локация или страна"),
                role: "locationName",
                stretch: 1
            }
        ]
        editingEnabled: root.catalog !== null && root.catalog !== undefined
        emptyText: qsTr("Пул пуст. Добавьте страну здесь или локацию через меню «…» в разделе «Подключения».")
        onMoveRequested: function (row, delta) {
            if (root.catalog.movePriority(row, row + delta))
                poolTable.currentIndex = row + delta;
        }
        onRemoveRequested: function (row) {
            if (!root.catalog.removePriority(row) && typeof PageController !== "undefined")
                PageController.showNotificationMessage(qsTr("Не удалось удалить элемент автопула"));
        }
    }
    PolicyLabel {
        visible: HopStyle.mobile && root.usesPool
        Layout.fillWidth: true
        text: qsTr("Страна для автопула")
        color: HopStyle.muted
    }
    GridLayout {
        columns: 2
        visible: root.usesPool
        Layout.fillWidth: true
        Layout.fillHeight: false
        HopComboBox {
            id: country
            objectName: "hopPoolCountry"
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Accessible.name: qsTr("Страна для автопула")
            model: root.catalog ? root.catalog.countries : []
            textRole: "label"
            valueRole: "code"
        }
        HopButton {
            objectName: "hopTogglePoolCountry"
            Layout.alignment: Qt.AlignBottom
            Layout.minimumWidth: 0
            text: root.countryInPool ? qsTr("Убрать страну из пула") : qsTr("Добавить страну в пул")
            displayText: root.countryInPool ? "×" : "+"
            Accessible.name: text
            iconOnly: true
            enabled: country.count > 0
            onClicked: root.catalog.toggleCountry(country.currentValue)
            ToolTip.visible: hovered
            ToolTip.text: text
        }
    }
    Item {
        visible: !root.usesPool
        Layout.fillHeight: true
    }
}
