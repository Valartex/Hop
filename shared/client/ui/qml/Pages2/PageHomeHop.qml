import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import PageEnum 1.0
import Style 1.0

import "../Controls2"
import "../Components"

PageType {
    id: root
    objectName: "hopHomePage"

    readonly property bool selectionLocked: ConnectionController.isConnected || ConnectionController.isConnectionInProgress
                                           || ConnectionController.isDisconnecting
                                           || (root.locationSession && root.locationSession.running)
    readonly property var healthController: typeof EndpointHealth === "undefined" ? null : EndpointHealth
    readonly property var locations: typeof Locations === "undefined" ? null : Locations
    readonly property var locationSession: typeof LocationSession === "undefined" ? null : LocationSession

    readonly property var actions: typeof ConnectionActions === "undefined" ? null : ConnectionActions

    function openServerDetails(id) {
        if (!root.locations) return
        serviceDialog.currentId = id
        serviceDialog.info = root.locations.serviceInfo(id)
        serviceDialog.open()
    }

    function openLocationStatistics(id) {
        if (!root.locations || !root.locations.marks[id]) return
        locationStatistics.locationId = id
        locationStatistics.info = root.locations.marks[id]
        locationStatistics.notice = root.actions ? (root.actions.locationActions[id] || {}).notice || "" : ""
        locationStatistics.open()
    }
    function checkLocation(id) {
        if (root.actions && !root.actions.checkLocation(id))
            PageController.showNotificationMessage(root.actions.lastError)
    }

    Connections {
        target: root.locations
        function onCatalogChanged() {
            if (serviceDialog.visible) serviceDialog.info = root.locations.serviceInfo(serviceDialog.currentId)
            if (locationStatistics.visible) {
                if (!root.locations.marks[locationStatistics.locationId]) locationStatistics.close()
                else locationStatistics.info = root.locations.marks[locationStatistics.locationId]
            }
        }
    }

    Connections {
        target: ConnectionController
        function onPreparingConfig() {
            PageController.showNotificationMessage(qsTr("Нельзя отключиться во время подготовки конфигурации"))
        }
    }

    Connections {
        target: root.locationSession
        function onPreparationFailed(message) { PageController.showErrorMessage(message) }
        function onNetworkSwitchUnavailable(message) { PageController.showNotificationMessage(message) }
    }

    HopDashboard {
        anchors.fill: parent
        locationCatalog: root.locations
        serverModel: typeof LocationSearch !== "undefined" ? LocationSearch : root.locations ? root.locations : ServersModel
        selectedServerId: root.locations ? root.locations.selectedId : ServersUiController.defaultServerId
        selectedServerName: root.locations ? root.locations.selectedName : ServersUiController.defaultServerName
        selectedProtocol: root.locations ? root.locations.selectedProtocol : ServersUiController.defaultServerDefaultContainerName
        connected: ConnectionController.isConnected
            && (!root.locationSession || !root.locationSession.running || root.locationSession.verified)
        connectAvailable: !root.locations || root.locations.mode >= 2 || !root.locations.marks[root.locations.selectedId]
                          || root.locations.marks[root.locations.selectedId].available !== false
        connecting: ConnectionController.isConnectionInProgress || (root.locationSession && root.locationSession.running && !root.locationSession.verified)
        disconnecting: ConnectionController.isDisconnecting
        cancelling: ConnectionController.isCancelling
        protectionActive: ConnectionController.trafficProtectionActive === true
        protectionServiceAvailable: ConnectionController.protectionServiceAvailable === true
        subscriptionCount: HttpSubscriptions.sourceCount + (root.locations ? root.locations.apiServiceCount : 0)
        subscriptionsBusy: HttpSubscriptions.busy || (root.locationSession && root.locationSession.refreshing)
        healthStatuses: root.actions ? root.actions.healthStatuses : ({})
        serviceActions: root.actions ? root.actions.serviceActions : ({})
        serviceStatuses: root.actions ? root.actions.serviceStatuses : ({})
        activeLocationId: root.locationSession && root.locationSession.running ? root.locationSession.activeId : selectedServerId
        locationActions: root.actions ? root.actions.locationActions : ({})
        healthBusy: root.healthController ? root.healthController.busy : false
        healthAvailable: root.healthController ? root.healthController.available : false
        locationsAvailable: root.locations !== null
        locationMarks: root.locations ? root.locations.marks : ({})
        serviceNames: root.locations ? root.locations.services : ({})
        selectionStatus: root.locationSession && root.locationSession.running ? root.locationSession.status : ""
        trafficRates: root.locationSession ? root.locationSession.trafficRates : ({})
        splitTunnelingEnabled: typeof RoutingPolicy !== "undefined" ? RoutingPolicy.enabled : IpSplitTunnelingController.isSplitTunnelingEnabled
                               || AppSplitTunnelingController.isSplitTunnelingEnabled
                               || ServersUiController.isDefaultServerDefaultContainerHasSplitTunneling
        warningText: root.locationSession && root.locationSession.networkSwitchWarning
                     ? root.locationSession.networkSwitchWarning : ServersUiController.defaultServerHasOutdatedAwgContainer
                     ? qsTr("Конфигурация AmneziaWG устарела. Для AmneziaWG 3.1 требуется обновление конфигурации сервера.")
                     : ""

        searchText: typeof LocationSearch !== "undefined" ? LocationSearch.query : ""
        onSearchRequested: function(query) { if (typeof LocationSearch !== "undefined") LocationSearch.query = query }
        onConnectRequested: ConnectionController.connectButtonClicked()
        onReleaseProtectionRequested: ConnectionController.releaseTrafficProtection()
        onAddRequested: addDialog.open()
        onBackupRequested: PageController.goToPage(PageEnum.PageSettingsBackup)
        onRefreshRequested: if (root.actions) root.actions.refreshAll()
        onServiceRefreshRequested: function(id) { if (root.actions && !root.actions.refreshService(id)) PageController.showErrorMessage(root.actions.lastError) }
        onServiceHealthRequested: function(id) { if (root.actions && !root.actions.checkServiceLocations(id)) PageController.showNotificationMessage(root.actions.lastError) }
        onServiceRemoveRequested: function(id) {
            removeDialog.serviceId = id
            removeDialog.serviceName = (root.locations.serviceInfo(id) || {}).name || id
            removeDialog.open()
        }
        onServiceMoveRequested: function(id, destination) {
            if (root.locations && !root.locations.moveService(id, destination))
                PageController.showNotificationMessage(qsTr("Не удалось сохранить порядок подписок"))
        }
        onHealthCancelRequested: if (root.actions) root.actions.cancelChecks()
        onPoolLocationRequested: function(id) { if (root.locations) root.locations.toggleMembership(id) }
        onRestrictedLocationRequested: function(id, enabled) { if (root.locations) root.locations.setRestrictedLocation(id, enabled) }
        onSelectRequested: function(row) {
            if (!root.selectionLocked) {
                if (root.locations) root.locations.selectRow(typeof LocationSearch !== "undefined" ? LocationSearch.sourceRow(row) : row)
                else ServersUiController.setDefaultServerAtIndex(row)
            }
        }
        onDetailsRequested: function(serverId) { root.openServerDetails(serverId) }
        onLocationStatsRequested: function(id) { root.openLocationStatistics(id) }
        onLocationHealthRequested: function(id) { root.checkLocation(id) }
    }

    Connections {
        target: ConnectionController
        function onProtectionRecoveryRequired() {
            PageController.showErrorMessage(qsTr("Служба Hop недоступна. Запустите службу или утилиту hop_guard_recover.exe с параметром --clear-hop-protection от администратора, чтобы снять сохранённую защиту."))
        }
    }

    HopDialog {
        id: addDialog
        objectName: "hopAddConnectionDialog"
        title: qsTr("Добавить подключение")
        modal: true
        anchors.centerIn: HopStyle.mobile ? null : parent
        width: Math.min(560, root.width - 32)

        function selectConfigurationFile(file) {
            if (!file) return
            configurationFile.text = file
            subscriptionLink.clear()
            subscriptionName.clear()
        }

        function submit() {
            const file = configurationFile.text.trim()
            if (file.length > 0) {
                if (!ImportController.extractConfigFromFile(file)) return
                addDialog.close()
                configurationFile.clear()
                PageController.goToPage(PageEnum.PageSetupWizardViewConfig)
            } else if (ConnectionImport.prepareConnectionImport(subscriptionLink.text.trim(), subscriptionName.text)) {
                addDialog.close()
                subscriptionLink.clear()
                subscriptionName.clear()
            }
        }

        ScrollView {
            id: addScroll
            width: parent.width
            height: Math.min(implicitHeight, parent.height)
            implicitHeight: addForm.implicitHeight
            contentWidth: availableWidth
            clip: true
        ColumnLayout {
            id: addForm
            width: addScroll.availableWidth
            spacing: 12
            Label {
                text: qsTr("Ссылка подписки или ключ конфигурации")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            HopTextField {
                id: subscriptionLink
                objectName: "hopSubscriptionLink"
                Layout.fillWidth: true
                placeholderText: "https://… / vpn://… / vless://…"
                echoMode: TextInput.Password
                selectByMouse: true
                enabled: !HttpSubscriptions.busy
                onTextEdited: configurationFile.clear()
            }
            HopTextField {
                id: subscriptionName
                Layout.fillWidth: true
                visible: subscriptionLink.text.trim().startsWith("https://")
                placeholderText: qsTr("Название сервиса, например BlancVPN")
                maximumLength: 120
            }
            Label {
                text: qsTr("Файл конфигурации")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            GridLayout {
                columns: HopStyle.mobile ? 1 : 2
                Layout.fillWidth: true
                columnSpacing: 8
                rowSpacing: 8
                HopTextField {
                    id: configurationFile
                    objectName: "hopConfigurationFile"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    visible: !HopStyle.mobile
                    placeholderText: qsTr("Путь к файлу")
                    enabled: !HttpSubscriptions.busy
                    onTextEdited: {
                        subscriptionLink.clear()
                        subscriptionName.clear()
                    }
                }
                HopButton {
                    objectName: "hopChooseConfigurationFile"
                    text: qsTr("Выбрать файл…")
                    Layout.fillWidth: HopStyle.mobile
                    enabled: !HttpSubscriptions.busy
                    onClicked: Qt.callLater(function() {
                        const file = SystemController.getFileName(qsTr("Открыть конфигурацию"), "Config files (*.vpn *.conf *.json *.ovpn)")
                        addDialog.selectConfigurationFile(file)
                        if (HopStyle.mobile) Qt.callLater(function() { addDialog.open() })
                    })
                }
                Label {
                    Layout.fillWidth: true
                    visible: HopStyle.mobile && configurationFile.text.length > 0
                    text: configurationFile.text.length ? SystemController.getFileDisplayName(configurationFile.text) : ""
                    textFormat: Text.PlainText
                    color: HopStyle.text
                    wrapMode: Text.Wrap
                }
            }
        }
        }

        footer: DialogButtonBox {
            background: Item {}
            alignment: HopStyle.mobile ? Qt.AlignHCenter : Qt.AlignRight
            standardButtons: HopStyle.mobile ? Dialog.NoButton : Dialog.Cancel
            delegate: HopButton { implicitWidth: 160; displayText: qsTr("Отмена") }
            HopButton {
                text: qsTr("Добавить")
                implicitWidth: HopStyle.mobile ? Math.max(112, addDialog.availableWidth) : 160
                emphasized: HopStyle.mobile
                objectName: "hopSubscriptionAdd"
                Accessible.name: text
                ToolTip.visible: hovered
                ToolTip.text: text
                enabled: (subscriptionLink.text.trim().length > 0 || configurationFile.text.trim().length > 0) && !HttpSubscriptions.busy
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: addDialog.submit()
            }
        }
    }

    HopLocationStatsDialog {
        id: locationStatistics
        controller: root.healthController
        checkAvailable: root.actions ? (root.actions.locationActions[locationId] || {}).canCheck === true : false
        onCheckRequested: root.checkLocation(locationId)
        Connections {
            target: root.healthController
            function onHistoryChanged() {
                const state = (root.healthController.statuses[locationStatistics.locationId] || {}).state
                if (locationStatistics.visible && !locationStatistics.info.api && ["reachable", "unreachable", "stale"].indexOf(state) >= 0)
                    locationStatistics.notice = ""
            }
        }
    }

    HopServiceDialog {
        id: serviceDialog
        property string currentId: ""
        anchors.centerIn: HopStyle.mobile ? null : parent
        catalogState: root.locationSession ? root.locationSession.catalogStatuses[info.serverId] || ({}) : ({})
        busy: HttpSubscriptions.busy || (root.locationSession && root.locationSession.refreshing)
        onRefreshRequested: if (root.actions && !root.actions.refreshService(currentId)) PageController.showErrorMessage(root.actions.lastError)
    }

    HopDialog {
        id: removeDialog
        objectName: "hopRemoveServiceDialog"
        property string serviceId: ""
        property string serviceName: ""
        title: qsTr("Удалить подписку?")
        modal: true
        anchors.centerIn: HopStyle.mobile ? null : parent
        width: Math.min(460, root.width - 32)
        Label {
            width: parent.width
            text: root.locations && root.locations.serviceInfo(removeDialog.serviceId).kind === "api"
                ? qsTr("Отвязать это приложение от «%1» у провайдера и удалить подписку из Hop? Другие устройства и выгруженные файлы не затрагиваются.").arg(removeDialog.serviceName)
                : qsTr("Удалить «%1» и её локации из Hop? Данные у провайдера останутся без изменений.").arg(removeDialog.serviceName)
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }
        footer: DialogButtonBox {
            background: Item {}
            HopButton { objectName: "hopConfirmRemoveService"; text: qsTr("Удалить"); implicitWidth: HopStyle.mobile ? 112 : 160; emphasized: HopStyle.mobile; emphasisColor: HopStyle.danger; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole }
            HopButton { visible: !HopStyle.mobile; text: qsTr("Отмена"); implicitWidth: HopStyle.mobile ? 112 : 160; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
        }
        onAccepted: if (root.actions && !root.actions.removeService(serviceId)) PageController.showErrorMessage(root.actions.lastError)
    }
}
