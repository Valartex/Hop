#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTest>
#include <QUuid>
#include "core/locations/endpointHealthController.h"
#include "core/controllers/selfhosted/importController.h"
#include "core/utils/networkUtilities.h"
#include "core/locations/refreshPreferences.h"
#include "core/locations/locationCoordinator.h"
#include "core/subscriptions/httpSubscriptionsController.h"
#include "ui/controllers/connectionsPageController.h"
#include "core/controllers/api/subscriptionController.h"
#include <QTemporaryDir>

namespace {
QJsonObject config(ImportController &importer, bool ok, int delay = 20)
{
    auto imported = importer.extractConfigFromData(QStringLiteral("vless://00000000-0000-4000-8000-000000000001@127.0.0.1:9?security=none&type=tcp#Test"));
    auto native = amnezia::NativeServerConfig::fromJson(imported.config);
    auto container = native.containerConfig(native.defaultContainer);
    auto *xray = container.getXrayProtocolConfig();
    auto json = QJsonDocument::fromJson(xray->clientConfig->nativeConfig.toUtf8()).object();
    json.insert(QStringLiteral("probeTestPass"), ok);
    json.insert(QStringLiteral("probeTestDelay"), delay);
    xray->clientConfig->nativeConfig = QString::fromUtf8(QJsonDocument(json).toJson(QJsonDocument::Compact));
    native.updateContainerConfig(native.defaultContainer, container);
    native.subscription = { { QStringLiteral("sourceId"), QStringLiteral("test") } };
    return native.toJson();
}
QString helper() { return QCoreApplication::applicationDirPath() + QStringLiteral("/hop_fake_endpoint_probe.exe"); }
QJsonObject awgConfig(ImportController &importer)
{
    const auto key = QString::fromLatin1(QByteArray(32, 1).toBase64());
    const auto text = QStringLiteral("[Interface]\nPrivateKey = %1\nAddress = 10.77.0.2/32\nDNS = 10.77.0.1\nJc = 2\nJmin = 40\nJmax = 128\nS1 = 64\nS2 = 80\nS3 = 64\nS4 = 64\nH1 = 101001\nH2 = 202001\nH3 = 303001\nH4 = 404001\n[Peer]\nPublicKey = %1\nAllowedIPs = 10.77.0.1/32\nEndpoint = 192.0.2.1:51820\n").arg(key);
    auto native = amnezia::NativeServerConfig::fromJson(importer.extractConfigFromData(text).config);
    auto container = native.containerConfig(native.defaultContainer);
    if (auto *awg = container.getAwgProtocolConfig(); awg && awg->clientConfig) {
        awg->clientConfig->nativeConfig += QStringLiteral("\n# HopProbePass\n# HopProbeSlow\n");
        native.updateContainerConfig(native.defaultContainer, container);
    }
    native.subscription = { { QStringLiteral("sourceId"), QStringLiteral("awg-test") } };
    return native.toJson();
}
}

class TestEndpointHealth : public QObject {
    Q_OBJECT
private slots:
    void subscriptionChecksStayWithinTheSelectedService()
    {
        SecureQSettings settings("Hop-Subscription-Checks", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); SecureAppSettingsRepository app(&settings);
        ImportController importer(&servers, &app);
        const auto makeConfig = [&](const QString &source) {
            auto value = config(importer, true, 100);
            value.insert("hopSubscription", QJsonObject{{"sourceId", source}, {"sourceName", source}});
            return value;
        };
        QVERIFY(servers.applyNativeSubscriptionSnapshot("first", {{"a", makeConfig("first")}, {"b", makeConfig("first")}}));
        QVERIFY(servers.applyNativeSubscriptionSnapshot("second", {{"c", makeConfig("second")}}));
        hop::LocationCatalog catalog(&servers, &settings);
        QVERIFY(catalog.entry("a")); QVERIFY(catalog.entry("c"));
        const auto first = catalog.entry("a")->serviceId;
        const auto second = catalog.entry("c")->serviceId;
        QVERIFY(first != second);
        QVERIFY(catalog.setServiceExpanded(first, false));
        VpnConnection vpn(nullptr, nullptr); ConnectionController connection(&servers, &app, &vpn);
        hop::HttpSubscriptionsController http(&servers, &importer, &connection);
        hop::LocationCoordinator session(&catalog, &servers, &app, &connection, &vpn);
        hop::EndpointHealthController health(&servers, nullptr, helper());
        hop::ConnectionsPageController actions(&servers, &http, &catalog, &session, &health, &connection);
        QVERIFY(actions.serviceActions().value(first).toMap().value("canCheck").toBool());
        QVERIFY(actions.checkServiceLocations(first));
        QVERIFY(health.isBusy());
        QVERIFY(actions.serviceActions().value(first).toMap().value("checking").toBool());
        QVERIFY(!actions.serviceActions().value(second).toMap().value("checking").toBool());
        QVERIFY(!actions.serviceActions().value(second).toMap().value("canCheck").toBool());
        QVERIFY(!actions.checkServiceLocations(second));
        QVERIFY(actions.serviceActions().value(first).toMap().value("checking").toBool());
        QVERIFY(!health.statuses().contains("c"));
        QTRY_VERIFY(!health.isBusy());
        QVERIFY(!actions.serviceActions().value(first).toMap().value("checking").toBool());
        QVERIFY(actions.serviceActions().value(second).toMap().value("canCheck").toBool());
        QCOMPARE(health.history("a").value("count").toInt(), 1);
        QCOMPARE(health.history("b").value("count").toInt(), 1);
        QCOMPARE(health.history("c").value("count").toInt(), 0);
        QVERIFY(actions.checkServiceLocations(second));
        QVERIFY(actions.serviceActions().value(second).toMap().value("checking").toBool());
        QVERIFY(!actions.serviceActions().value(first).toMap().value("checking").toBool());
        actions.cancelChecks();
        QVERIFY(!health.isBusy());
        QVERIFY(!actions.serviceActions().value(second).toMap().value("checking").toBool());
        QVERIFY(actions.serviceActions().value(second).toMap().value("canCheck").toBool());
        QVERIFY(actions.checkServiceLocations(second)); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("c").value("count").toInt(), 1);
        QCOMPARE(health.history("a").value("count").toInt(), 1);
        QVERIFY(!actions.checkServiceLocations("missing"));
        QVERIFY(!actions.checkServiceLocations(QString()));
        QVERIFY(!health.isBusy());
    }

    void providerDiagnosticsAtFullQuotaKeepKeysAndNeverExportFiles()
    {
        SecureQSettings settings("Hop-Provider-Contract", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); SecureAppSettingsRepository appSettings(&settings);
        const auto identity = appSettings.getInstallationUuid(true);
        ImportController importer(&servers, nullptr);
        const auto native = amnezia::NativeServerConfig::fromJson(awgConfig(importer));
        amnezia::ApiV2ServerConfig api {};
        api.configVersion = serverConfigUtils::ConfigSource::AmneziaGateway;
        api.defaultContainer = native.defaultContainer; api.containers = native.containers;
        api.apiConfig.serviceType = "external-premium"; api.apiConfig.serviceProtocol = "awg"; api.apiConfig.serverCountryCode = "nl";
        for (const auto &country : { "nl", "de", "fr" }) { api.apiConfig.availableCountries.append(QJsonObject { { "server_country_code", country } }); }
        servers.addServer("api", api.toJson(), serverConfigUtils::ConfigType::ExternalPremium);
        SubscriptionController::ProtocolData originalKeys; QVERIFY(SubscriptionController::diagnosticProtocolData(api, originalKeys));
        const auto otherIdentity = QUuid::createUuid().toString(QUuid::WithoutBraces);
        QJsonArray assets { QJsonObject { { "source_type", "gateway_account" }, { "installation_uuid", identity }, { "server_country_code", "nl" } },
            QJsonObject { { "source_type", "gateway_account" }, { "installation_uuid", otherIdentity }, { "server_country_code", "nl" } } };
        for (int index = 0; index < 5; ++index) { assets.append(QJsonObject { { "source_type", "native" }, { "server_country_code", QString::number(index) } }); }
        int used = 7;
        bool changeCounter = false;
        int accountReads = 0;
        int failedConfigs = 0;
        QList<QPair<QString, QJsonObject>> requests;
        SubscriptionController subscription(&servers, &appSettings, [&](const QString &endpoint, const QJsonObject &payload, QByteArray &response) {
            requests.append({ endpoint, payload });
            if (endpoint.endsWith("v1/account_info")) {
                const int reportedCount = used + (changeCounter && accountReads++ > 0 ? 1 : 0);
                response = QJsonDocument(QJsonObject { { "active_device_count", reportedCount }, { "issued_configs", assets } }).toJson();
            } else if (endpoint.endsWith("v1/config")) {
                if (failedConfigs > 0) { --failedConfigs; return amnezia::ErrorCode::ApiConfigDownloadError; }
                auto updated = *servers.apiV2Config("api"); updated.apiConfig.serverCountryCode = payload.value("server_country_code").toString();
                updated.apiConfig.publicKey.expiresAt = QDateTime::currentDateTimeUtc().addSecs(300).toString(Qt::ISODate);
                auto own = assets[0].toObject(); own.insert("server_country_code", updated.apiConfig.serverCountryCode); assets[0] = own;
                const auto encoded = "vpn://" + QJsonDocument(updated.toJson()).toJson(QJsonDocument::Compact).toBase64(QByteArray::Base64UrlEncoding);
                response = QJsonDocument(QJsonObject { { "config", QString::fromLatin1(encoded) } }).toJson();
            } else if (endpoint.endsWith("v1/revoke_config")) {
                QJsonArray retained;
                for (const auto &entry : assets) {
                    if (entry.toObject().value("installation_uuid") != payload.value("installation_uuid")) { retained.append(entry); }
                }
                assets = retained; used = 6; response = "{}";
            } else { return amnezia::ErrorCode::InternalError; }
            return amnezia::ErrorCode::NoError;
        });
        for (const auto &country : { "de", "fr" }) {
            QString detail; bool stop = true;
            QCOMPARE(subscription.prepareDiagnosticProfile("api", country, detail, &stop), amnezia::ErrorCode::NoError); QVERIFY(!stop);
            QCOMPARE(used, 7); QCOMPARE(assets.size(), 7);
        }
        int configs = 0;
        for (const auto &request : requests) {
            QCOMPARE(request.second.value("installation_uuid").toString(), identity);
            QVERIFY(!request.first.contains("native_config"));
            if (request.first.endsWith("v1/config")) {
                ++configs;
                QCOMPARE(request.second.value("public_key").toString(), originalKeys.wireGuardClientPubKey);
                QVERIFY(!request.second.contains("is_connect_event"));
            }
        }
        QCOMPARE(configs, 2);
        SubscriptionController::ProtocolData afterKeys; QVERIFY(SubscriptionController::diagnosticProtocolData(*servers.apiV2Config("api"), afterKeys));
        QCOMPARE(afterKeys.wireGuardClientPrivKey, originalKeys.wireGuardClientPrivKey);
        failedConfigs = 1; requests.clear(); QString retryDetail;
        QCOMPARE(subscription.prepareDiagnosticProfile("api", "fr", retryDetail), amnezia::ErrorCode::NoError);
        QCOMPARE(requests.size(), 4); QCOMPARE(requests[1].second, requests[2].second); QCOMPARE(used, 7);
        const auto beforeRejected = servers.apiV2Config("api")->toJson();
        changeCounter = true; accountReads = 0; bool stopService = false; QString rejection;
        QVERIFY(subscription.prepareDiagnosticProfile("api", "de", rejection, &stopService) != amnezia::ErrorCode::NoError);
        QVERIFY(stopService); QVERIFY(!rejection.isEmpty()); QCOMPARE(servers.apiV2Config("api")->toJson(), beforeRejected);
        changeCounter = false;
        // Истёкший профиль обновляется в выбранной стране, а не через автовыбор API.
        auto expired = *servers.apiV2Config("api"); expired.apiConfig.publicKey.expiresAt = "2020-01-01T00:00:00Z";
        servers.editServer("api", expired.toJson(), servers.serverKind("api"));
        requests.clear(); QCOMPARE(subscription.validateAndUpdateConfig("api", true), amnezia::ErrorCode::NoError);
        QCOMPARE(requests.first().second.value("server_country_code").toString(), QString("fr"));
        auto refreshed = *servers.apiV2Config("api"); refreshed.apiConfig.profileRefreshRequired = true;
        servers.editServer("api", refreshed.toJson(), servers.serverKind("api"));
        requests.clear(); QCOMPARE(subscription.validateAndUpdateConfig("api", true), amnezia::ErrorCode::NoError);
        QVERIFY(!requests.isEmpty()); QCOMPARE(requests.first().second.value("server_country_code").toString(), QString("fr"));
        QVERIFY(!servers.apiV2Config("api")->apiConfig.profileRefreshRequired);
        // Неизвестный UUID не получает профиль даже при наличии действующего ключа подписки.
        settings.setValue("Conf/installationUuid", QUuid::createUuid().toString(QUuid::WithoutBraces)); requests.clear();
        QString detail; QVERIFY(subscription.prepareDiagnosticProfile("api", "de", detail) != amnezia::ErrorCode::NoError);
        QCOMPARE(requests.size(), 1); QVERIFY(requests.first().first.endsWith("v1/account_info"));
        settings.setValue("Conf/installationUuid", identity);
        auto secondCountry = assets[0].toObject(); secondCountry.insert("server_country_code", "de"); assets.append(secondCountry);
        requests.clear(); QCOMPARE(subscription.unlinkCurrentRegistration("api"), amnezia::ErrorCode::NoError);
        QCOMPARE(used, 6);
        for (const auto &request : requests) {
            if (request.first.endsWith("v1/revoke_config")) { QCOMPARE(request.second.value("installation_uuid").toString(), identity); }
        }
        QCOMPARE(assets.size(), 6);
    }

    void allPremiumCountriesReuseOneIdentityAndKeepWorkingProfile()
    {
        QTemporaryDir directory; QVERIFY(directory.isValid());
        const auto auditPath = directory.filePath("requests.jsonl");
        qputenv("HOP_FAKE_PROVIDER_AUDIT", auditPath.toUtf8());
        const auto cleanup = qScopeGuard([] { qunsetenv("HOP_FAKE_PROVIDER_AUDIT"); });
        SecureQSettings settings("Hop-All-Premium-Probes", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); SecureAppSettingsRepository appSettings(&settings);
        const auto identity = appSettings.getInstallationUuid(true);
        ImportController importer(&servers, nullptr);
        const auto native = amnezia::NativeServerConfig::fromJson(awgConfig(importer));
        amnezia::ApiV2ServerConfig api {};
        api.configVersion = serverConfigUtils::ConfigSource::AmneziaGateway;
        api.defaultContainer = native.defaultContainer; api.containers = native.containers; api.hostName = native.hostName;
        api.apiConfig.serviceType = "external-premium"; api.apiConfig.serviceProtocol = "awg"; api.apiConfig.serverCountryCode = "nl";
        api.apiConfig.activeDeviceCount = 7; api.apiConfig.maxDeviceCount = 7;
        for (const auto &country : { "nl", "de", "fr" }) {
            api.apiConfig.availableCountries.append(QJsonObject { { "server_country_code", country } });
        }
        servers.addServer("api", api.toJson(), serverConfigUtils::ConfigType::ExternalPremium);
        const auto original = servers.apiV2Config("api")->toJson();
        QSignalSpy edits(&servers, &SecureServersRepository::serverEdited);
        hop::EndpointHealthController health(&servers, nullptr, helper(), helper());
        health.configureProvider(&appSettings, QCoreApplication::applicationDirPath() + "/hop_fake_provider.exe");
        QVERIFY(health.canCheckLocation("api|de"));
        health.checkAll();
        QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 10000);
        for (const auto &country : { "nl", "de", "fr" }) {
            const auto id = QString("api|") + country;
            QCOMPARE(health.statuses().value(id).toMap().value("state").toString(), QString("reachable"));
            QCOMPARE(health.history(id).value("count").toInt(), 1);
        }
        QCOMPARE(edits.size(), 0); QCOMPARE(servers.apiV2Config("api")->toJson(), original);
        QCOMPARE(appSettings.getInstallationUuid(false), identity);
        QFile audit(auditPath); QVERIFY(audit.open(QIODevice::ReadOnly));
        const auto requests = audit.readAll().trimmed().split('\n'); QCOMPARE(requests.size(), 2);
        for (const auto &line : requests) {
            const auto request = QJsonDocument::fromJson(line).object();
            QCOMPARE(request.value("action").toString(), QString("probe"));
            QCOMPARE(request.value("installation").toString(), identity);
            QVERIFY(request.value("country") != "nl");
        }
        // Другой сервер можно измерять при активной NL; второй туннель NL с тем же ключом запрещён.
        health.setTunnelActive(true, "api|nl");
        QVERIFY(!health.canCheckLocation("api|nl")); QVERIFY(health.canCheckLocation("api|de"));
        QVERIFY(health.checkLocation("api|de")); QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 4000);
        QCOMPARE(health.history("api|de").value("count").toInt(), 2);
        QCOMPARE(servers.apiV2Config("api")->toJson(), original);
    }

    void apiPreparationFailureAndCancellationDoNotBecomeLatencySamples()
    {
        for (const auto &description : { "probe-unverified", "probe-rekey", "probe-error", "probe-slow" }) {
            SecureQSettings settings("Hop-Probe-Rejection", "memory", nullptr, true, false);
            SecureServersRepository servers(&settings); SecureAppSettingsRepository appSettings(&settings);
            ImportController importer(&servers, nullptr);
            const auto native = amnezia::NativeServerConfig::fromJson(awgConfig(importer));
            amnezia::ApiV2ServerConfig api {};
            api.configVersion = serverConfigUtils::ConfigSource::AmneziaGateway; api.description = description;
            api.defaultContainer = native.defaultContainer; api.containers = native.containers;
            api.apiConfig.serviceType = "external-premium"; api.apiConfig.serviceProtocol = "awg"; api.apiConfig.serverCountryCode = "nl";
            api.apiConfig.availableCountries = QJsonArray { QJsonObject { { "server_country_code", "de" } } };
            servers.addServer("api", api.toJson(), serverConfigUtils::ConfigType::ExternalPremium);
            const auto original = servers.apiV2Config("api")->toJson();
            hop::EndpointHealthController health(&servers, nullptr, helper(), helper());
            health.configureProvider(&appSettings, QCoreApplication::applicationDirPath() + "/hop_fake_provider.exe");
            QVERIFY(!health.canCheckLocation("api|de")); QVERIFY(!health.checkLocation("api|de"));
            QVERIFY(appSettings.getInstallationUuid(false).isEmpty());
            appSettings.getInstallationUuid(true);
            QVERIFY(health.checkLocation("api|de"));
            if (QString(description) == "probe-slow") { health.cancel(); }
            QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 4000);
            QCOMPARE(health.history("api|de").value("count").toInt(), 0);
            QCOMPARE(servers.apiV2Config("api")->toJson(), original);
            if (QString(description) != "probe-slow") { QCOMPARE(health.statuses().value("api|de").toMap().value("state").toString(), QString("error")); }
        }
    }

    void providerPreparationOverlapsRunningProbe()
    {
        SecureQSettings settings("Hop-Probe-Pipeline", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); SecureAppSettingsRepository appSettings(&settings);
        appSettings.getInstallationUuid(true);
        ImportController importer(&servers, nullptr);
        const auto native = amnezia::NativeServerConfig::fromJson(awgConfig(importer));
        amnezia::ApiV2ServerConfig api {};
        api.configVersion = serverConfigUtils::ConfigSource::AmneziaGateway;
        api.defaultContainer = native.defaultContainer; api.containers = native.containers;
        api.description = "probe-slow";
        api.apiConfig.serviceType = "external-premium"; api.apiConfig.serviceProtocol = "awg"; api.apiConfig.serverCountryCode = "nl";
        for (const auto &country : { "nl", "de" }) { api.apiConfig.availableCountries.append(QJsonObject { { "server_country_code", country } }); }
        servers.addServer("api", api.toJson(), serverConfigUtils::ConfigType::ExternalPremium);
        hop::EndpointHealthController health(&servers, nullptr, helper(), helper());
        health.configureProvider(&appSettings, QCoreApplication::applicationDirPath() + "/hop_fake_provider.exe");
        health.checkAll();
        const auto overlaps = [&]() {
            bool provider = false, probe = false;
            for (auto *process : health.findChildren<QProcess *>()) {
                if (process->state() == QProcess::NotRunning) { continue; }
                provider |= process->program().contains("fake_provider");
                probe |= process->program() == helper();
            }
            return provider && probe;
        };
        QTRY_VERIFY_WITH_TIMEOUT(overlaps(), 1200);
        QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 6000);
        QCOMPARE(health.statuses().value("api|nl").toMap().value("state").toString(), QString("reachable"));
        QCOMPARE(health.statuses().value("api|de").toMap().value("state").toString(), QString("reachable"));
    }

    void cachedApiLocationIsMeasuredWithoutChangingSubscription()
    {
        SecureQSettings settings("Hop-Cached-Api-Health", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); ImportController importer(&servers, nullptr);
        const auto native = amnezia::NativeServerConfig::fromJson(config(importer, true));
        amnezia::ApiV2ServerConfig api {};
        api.configVersion = serverConfigUtils::ConfigSource::AmneziaGateway;
        api.defaultContainer = native.defaultContainer; api.containers = native.containers;
        api.hostName = native.hostName; api.apiConfig.serverCountryCode = "nl";
        api.apiConfig.serviceType = "external-premium"; api.apiConfig.serviceProtocol = "vless";
        servers.addServer("api", api.toJson(), serverConfigUtils::ConfigType::ExternalPremium);
        const auto before = servers.apiV2Config("api")->toJson();
        QSignalSpy changed(&servers, &SecureServersRepository::serverEdited);
        hop::EndpointHealthController health(&servers, nullptr, helper());
        SecureAppSettingsRepository app(&settings);
        hop::LocationCatalog catalog(&servers, &settings);
        VpnConnection vpn(nullptr, nullptr);
        ConnectionController connection(&servers, &app, &vpn);
        hop::HttpSubscriptionsController subscriptions(&servers, &importer, &connection);
        hop::LocationCoordinator session(&catalog, &servers, &app, &connection, &vpn);
        hop::ConnectionsPageController actions(&servers, &subscriptions, &catalog, &session, &health, &connection);
        emit session.locationHealth("api|nl", "unreachable");
        QCOMPARE(actions.healthStatuses().value("api|nl").toMap().value("state").toString(), QStringLiteral("unreachable"));
        QVERIFY(health.canCheckLocation("api|nl"));
        QVERIFY(!health.canCheckLocation("api|de"));
        QVERIFY(!health.checkLocation("api|de"));
        QVERIFY(!health.statuses().contains("api|de"));
        QVERIFY(actions.checkLocation("api|nl"));
        QCOMPARE(actions.healthStatuses().value("api|nl").toMap().value("state").toString(), QStringLiteral("checking"));
        QTRY_VERIFY(!health.isBusy());
        QCOMPARE(actions.healthStatuses().value("api|nl").toMap().value("latencyMs").toInt(), 42);
        QCOMPARE(health.statuses().value("api|nl").toMap().value("latencyMs").toInt(), 42);
        QCOMPARE(health.history("api|nl").value("count").toInt(), 1);
        health.checkAll(); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("api|nl").value("count").toInt(), 2);
        QCOMPARE(servers.apiV2Config("api")->toJson(), before);
        QCOMPARE(changed.count(), 0);
    }

    void failoverDoesNotRefreshHttpOrApiSubscriptions()
    {
        SecureQSettings settings("Hop-Failover-No-Refresh", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); SecureAppSettingsRepository app(&settings);
        ImportController importer(&servers, &app);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", {{"a", config(importer, true)}}));
        auto native = *servers.nativeConfig("a");
        native.subscription.insert("sourceUrl", "https://subscriptions.invalid/test");
        servers.editServer("a", native.toJson(), serverConfigUtils::ConfigType::Native);
        amnezia::ApiV2ServerConfig api {};
        api.configVersion = serverConfigUtils::ConfigSource::AmneziaGateway;
        api.defaultContainer = native.defaultContainer; api.containers = native.containers;
        api.apiConfig.serverCountryCode = "nl"; api.apiConfig.serviceType = "external-premium";
        api.apiConfig.serviceProtocol = "vless";
        api.apiConfig.availableCountries = QJsonArray{QJsonObject{{"server_country_code", "nl"}}};
        servers.addServer("api", api.toJson(), serverConfigUtils::ConfigType::ExternalPremium);
        VpnConnection vpn(nullptr, nullptr); ConnectionController connection(&servers, &app, &vpn);
        hop::HttpSubscriptionsController http(&servers, &importer, &connection, nullptr, "hop-missing-test-helper.exe");
        QCOMPARE(http.sourceCount(), 1);
        hop::LocationCatalog catalog(&servers, &settings);
        hop::LocationCoordinator session(&catalog, &servers, &app, &connection, &vpn, nullptr, "hop-missing-test-helper.exe", helper());
        hop::EndpointHealthController health(&servers, nullptr, helper());
        hop::ConnectionsPageController actions(&servers, &http, &catalog, &session, &health, &connection);
        hop::RefreshPreferences preferences(&settings, &http, &session, &health);
        preferences.setSubscriptionMinutes(0);
        // Исполнители отключены: проверяем реальные связи контроллеров без изменения системной сети.
        QObject::disconnect(&session, &hop::SelectionSession::attemptRequested, &session, nullptr);
        QObject::disconnect(&session, &hop::SelectionSession::healthRequested, &session, nullptr);
        QObject::disconnect(&session, &hop::SelectionSession::disconnectRequested, &session, nullptr);
        QObject::disconnect(&session, &hop::SelectionSession::suspendRequested, &session, nullptr);
        QVERIFY(catalog.toggleLocation("a")); QVERIFY(catalog.toggleLocation("api|nl"));
        catalog.setMode(hop::LocationCatalog::Automatic); QVERIFY(catalog.select("a"));
        QSignalSpy edits(&servers, &SecureServersRepository::serverEdited);
        QSignalSpy httpUpdates(&http, &hop::HttpSubscriptionsController::sourceRefreshFinished);
        QSignalSpy apiUpdates(&session, &hop::LocationCoordinator::catalogRefreshFinished);
        QSignalSpy attempts(&session, &hop::SelectionSession::attemptRequested);
        session.start(); QCOMPARE(session.activeId(), QString("a"));
        session.transportConnected(session.token()); session.healthResult(session.token(), true, true, true, 100);
        session.setLatencyPolicy(1, 200);
        session.healthResult(session.token(), false); QTest::qWait(5); session.healthResult(session.token(), false);
        QCOMPARE(session.state(), hop::SelectionSession::Suspending);
        QVERIFY(!http.isBusy()); QVERIFY(!session.refreshing());
        session.suspended(session.token(), true);
        QTRY_COMPARE(attempts.count(), 2); QCOMPARE(session.activeId(), QString("api|nl"));
        session.transportFailed(session.token(), "unavailable");
        QCOMPARE(session.state(), hop::SelectionSession::Suspending);
        session.suspended(session.token(), true);
        QTRY_COMPARE(session.state(), hop::SelectionSession::Backoff);
        QCOMPARE(attempts.count(), 2); QCOMPARE(edits.count(), 0);
        QCOMPARE(httpUpdates.count(), 0); QCOMPARE(apiUpdates.count(), 0);
        QVERIFY(!http.isBusy()); QVERIFY(!session.refreshing());
        QVERIFY(!servers.apiV2Config("api")->apiConfig.profileRefreshRequired);
        session.stop();
    }

    void collectionToggleDoesNotDisableScheduledStatusChecks()
    {
        SecureQSettings settings("Hop-Latency-Statistics", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); SecureAppSettingsRepository app(&settings);
        ImportController importer(&servers, &app);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", {{"a", config(importer, true)}, {"b", config(importer, true)}}));
        VpnConnection vpn(nullptr, nullptr); ConnectionController connection(&servers, &app, &vpn);
        hop::HttpSubscriptionsController http(&servers, &importer, &connection, nullptr, "hop-missing-test-helper.exe");
        hop::LocationCatalog catalog(&servers, &settings);
        hop::LocationCoordinator session(&catalog, &servers, &app, &connection, &vpn, nullptr, "hop-missing-test-helper.exe", helper());
        hop::EndpointHealthController health(&servers, nullptr, helper());
        hop::RefreshPreferences preferences(&settings, &http, &session, &health);
        preferences.setSubscriptionMinutes(0); preferences.setHealthMinutes(1);
        auto *timer = health.findChild<QTimer *>("hopHealthRefreshTimer"); QVERIFY(timer);
        QVERIFY(QMetaObject::invokeMethod(timer, "timeout")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.statuses().value("a").toMap().value("latencyMs").toInt(), 42);
        QCOMPARE(health.statuses().value("b").toMap().value("latencyMs").toInt(), 42);
        QCOMPARE(health.history("a").value("count").toInt(), 1);
        QCOMPARE(health.history("b").value("count").toInt(), 1);
        preferences.setCollectLatencyStatistics(false);
        QVERIFY(timer->isActive()); QCOMPARE(timer->interval(), 60000);
        QVERIFY(QMetaObject::invokeMethod(timer, "timeout")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("a").value("count").toInt(), 1);
        QCOMPARE(health.history("b").value("count").toInt(), 1);
        preferences.setHealthMinutes(0); QVERIFY(!timer->isActive());
        preferences.setCollectLatencyStatistics(true); QVERIFY(!timer->isActive());
        QVERIFY(!health.isBusy());
    }
    void collectionRecordsManualAndConnectedSamplesAndPreservesHistory()
    {
        SecureQSettings settings("Hop-Latency-Statistics", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); SecureAppSettingsRepository app(&settings);
        ImportController importer(&servers, &app);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", {{"a", config(importer, true)}, {"b", config(importer, true)}}));
        VpnConnection vpn(nullptr, nullptr); ConnectionController connection(&servers, &app, &vpn);
        hop::HttpSubscriptionsController http(&servers, &importer, &connection, nullptr, "hop-missing-test-helper.exe");
        hop::LocationCatalog catalog(&servers, &settings);
        hop::LocationCoordinator session(&catalog, &servers, &app, &connection, &vpn, nullptr, "hop-missing-test-helper.exe", helper());
        hop::EndpointHealthController health(&servers, nullptr, helper());
        // Машина состояний работает без исполнителей: системный VPN в тесте не запускается.
        QObject::disconnect(&session, &hop::SelectionSession::attemptRequested, &session, nullptr);
        QObject::disconnect(&session, &hop::SelectionSession::healthRequested, &session, nullptr);
        QObject::disconnect(&session, &hop::SelectionSession::disconnectRequested, &session, nullptr);
        QObject::disconnect(&session, &hop::SelectionSession::suspendRequested, &session, nullptr);
        QObject::connect(&session, &hop::LocationCoordinator::locationSampled, &health, &hop::EndpointHealthController::recordSample);
        hop::RefreshPreferences preferences(&settings, &http, &session, &health);
        preferences.setSubscriptionMinutes(0);
        QVERIFY(health.checkLocation("a")); QTRY_VERIFY(!health.isBusy());
        QVERIFY(health.checkLocation("b")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("a").value("count").toInt(), 1);
        QCOMPARE(health.history("b").value("count").toInt(), 1);
        QVERIFY(catalog.select("a")); session.start(); session.transportConnected(session.token());
        session.locationSampled("a", 100);
        QCOMPARE(health.history("a").value("count").toInt(), 2);
        preferences.setCollectLatencyStatistics(false);
        session.locationSampled("a", 130);
        QVERIFY(health.checkLocation("b")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.statuses().value("b").toMap().value("latencyMs").toInt(), 42);
        QCOMPARE(health.history("a").value("count").toInt(), 2);
        QCOMPARE(health.history("b").value("count").toInt(), 1);
        session.healthResult(session.token(), true, true, true, 130);
        QCOMPARE(session.state(), hop::SelectionSession::Healthy);
        preferences.setCollectLatencyStatistics(true);
        QVERIFY(!health.isBusy());
        session.locationSampled("a", 140);
        QCOMPARE(health.history("a").value("count").toInt(), 3);
        session.stop();
        QVERIFY(health.checkLocation("b")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("b").value("count").toInt(), 2);
        QCOMPARE(health.history("a").value("count").toInt(), 3);
    }
    void collectionPreferenceKeepsLegacyDisabledAndPersistsBoolean()
    {
        for (int legacyScope : {0, 1, 2, 3}) {
            SecureQSettings settings("Hop-Active-Statistics", "memory", nullptr, true, false);
            SecureServersRepository servers(&settings); SecureAppSettingsRepository app(&settings);
            ImportController importer(&servers, &app);
            QVERIFY(servers.applyNativeSubscriptionSnapshot("test", {{"a", config(importer, true)}, {"b", config(importer, true)}}));
            VpnConnection vpn(nullptr, nullptr); ConnectionController connection(&servers, &app, &vpn);
            hop::HttpSubscriptionsController http(&servers, &importer, &connection, nullptr, "hop-missing-test-helper.exe");
            hop::LocationCatalog catalog(&servers, &settings);
            hop::LocationCoordinator session(&catalog, &servers, &app, &connection, &vpn, nullptr, "hop-missing-test-helper.exe", helper());
            hop::EndpointHealthController health(&servers, nullptr, helper());
            settings.setValue("Conf/hopHealthScope", legacyScope);
            hop::RefreshPreferences preferences(&settings, &http, &session, &health);
            QCOMPARE(preferences.collectLatencyStatistics(), legacyScope != 3);
            const bool changed = !preferences.collectLatencyStatistics();
            preferences.setCollectLatencyStatistics(changed);
            hop::RefreshPreferences restored(&settings, &http, &session, &health);
            QCOMPARE(restored.collectLatencyStatistics(), changed);
        }
    }
    void historyScopeFiltersStorageButKeepsLiveResults()
    {
        SecureQSettings settings("Hop-Health-Scope", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); ImportController importer(&servers, nullptr);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", {{"a", config(importer, true)}, {"b", config(importer, true)}}));
        hop::EndpointHealthController health(&servers, nullptr, helper());
        health.setHistorySelection({"a"}, false);
        health.checkLocations({"a", "b"}); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("a").value("count").toInt(), 1);
        QCOMPARE(health.history("b").value("count").toInt(), 0);
        QCOMPARE(health.statuses().value("b").toMap().value("latencyMs").toInt(), 42);
        health.setHistorySelection({}, false);
        health.recordSample("a", 100);
        QCOMPARE(health.history("a").value("count").toInt(), 1);
        health.setHistorySelection({}, true); health.recordSample("b", 200);
        QCOMPARE(health.history("b").value("count").toInt(), 1);
    }
    void historyBoundsStatisticsAndPeriod() {
        hop::LocationHealthHistory history;
        history.record("a", 10, 1000); history.record("a", -1, 2000); history.record("a", 30, 3000);
        const auto stats = history.statistics("a");
        QCOMPARE(stats.value("count").toInt(), 3); QCOMPARE(stats.value("failures").toInt(), 1);
        QCOMPARE(stats.value("minimum").toInt(), 10); QCOMPARE(stats.value("maximum").toInt(), 30);
        QCOMPARE(stats.value("average").toDouble(), 20.0);
        QCOMPARE(history.statistics("a", 2500).value("count").toInt(), 1);
        QCOMPARE(history.statistics("missing").value("average").toInt(), -1);
        for (int index = 0; index < 300; ++index) { history.record("b", 42, 4000 + index); }
        QCOMPARE(history.statistics("b").value("count").toInt(), hop::LocationHealthHistory::perLocationLimit);
        history.retain({"a"}); QCOMPARE(history.count(), 3);
        history.record("c", 5, hop::LocationHealthHistory::retentionMs + 4000);
        QCOMPARE(history.count(), 1);
        for (int index = 0; index < hop::LocationHealthHistory::totalLimit + 10; ++index) {
            history.record(QString::number(index), 1, hop::LocationHealthHistory::retentionMs + 5000 + index);
        }
        QCOMPARE(history.count(), hop::LocationHealthHistory::totalLimit);
        history.retain({}); QCOMPARE(history.count(), 0);
    }
    void checksOneLocationAndAccumulatesOnlyFinishedMeasurements() {
        SecureQSettings settings("Hop-Location-Check", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); ImportController importer(&servers, nullptr);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", { {"yes", config(importer, true)}, {"no", config(importer, false)}, {"slow", config(importer, true, 1500)} }));
        hop::EndpointHealthController health(&servers, nullptr, helper());
        QVERIFY(health.checkLocation("yes")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.statuses().size(), 1); QCOMPARE(health.history("yes").value("count").toInt(), 1);
        QVERIFY(health.checkLocation("no")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("no").value("failures").toInt(), 1);
        QVERIFY(health.checkLocation("yes")); QTRY_VERIFY(!health.isBusy());
        QCOMPARE(health.history("yes").value("count").toInt(), 2);
        QVERIFY(health.checkLocation("slow")); health.cancel();
        QCOMPARE(health.history("slow").value("count").toInt(), 0);
        QVERIFY(!health.checkLocation("missing"));
        health.retainHistory({"yes"}); QCOMPARE(health.history("no").value("count").toInt(), 0);
    }
    void scheduledCheckUsesBoundedProbeAndCanBeDisabled()
    {
        SecureQSettings settings("Hop-Scheduled-Health", "memory", nullptr, false, false);
        SecureServersRepository servers(&settings);
        ImportController importer(&servers, nullptr);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", { { "yes", config(importer, true) } }));
        hop::EndpointHealthController health(&servers, nullptr, helper());
        health.setRefreshIntervalMinutes(5);
        auto *timer = health.findChild<QTimer *>("hopHealthRefreshTimer"); QVERIFY(timer);
        connect(&health, &hop::EndpointHealthController::scheduledCheckRequested, &health, &hop::EndpointHealthController::checkAll);
        QVERIFY(timer->isActive()); QCOMPARE(timer->interval(), 300000);
        QVERIFY(QMetaObject::invokeMethod(timer, "timeout"));
        QTRY_COMPARE(health.statuses().value("yes").toMap().value("latencyMs").toInt(), 42);
        health.setRefreshIntervalMinutes(0); QVERIFY(!timer->isActive());
    }
    void windowsRouteSelectionDoesNotModifyNetwork()
    {
        const auto loopback = NetworkUtilities::getGatewayAndIfaceTo(QHostAddress::LocalHost);
        QVERIFY(loopback.second.isValid());
        QCOMPARE(loopback.first, QStringLiteral("0.0.0.0"));
        QVERIFY(NetworkUtilities::getGatewayAndIfaceTo(QHostAddress::LocalHostIPv6).first.isEmpty());
    }
    void resultsAndUnsupported()
    {
        SecureQSettings settings(QStringLiteral("Hop-HealthTests-") + QUuid::createUuid().toString(), "isolated", nullptr, false);
        const auto cleanup = qScopeGuard([&]() { settings.clearSettings(); });
        SecureServersRepository servers(&settings);
        ImportController importer(&servers, nullptr);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", { { "yes", config(importer, true) }, { "no", config(importer, false) } }));
        hop::EndpointHealthController health(&servers, nullptr, helper());
        QVERIFY(health.available());
        health.checkAll();
        QVERIFY(health.isBusy());
        health.checkAll();
        QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 5000);
        QCOMPARE(health.statuses().value("yes").toMap().value("state").toString(), QStringLiteral("reachable"));
        QCOMPARE(health.statuses().value("yes").toMap().value("latencyMs").toInt(), 42);
        QCOMPARE(health.statuses().value("no").toMap().value("state").toString(), QStringLiteral("unreachable"));
        QCOMPARE(health.statuses().value("no").toMap().value("latencyMs").toInt(), -1);
        health.cancel();
        QVERIFY(!health.isBusy());
    }
    void subscriptionMutationCancelsOldGeneration()
    {
        SecureQSettings settings(QStringLiteral("Hop-HealthTests-") + QUuid::createUuid().toString(), "isolated", nullptr, false);
        const auto cleanup = qScopeGuard([&]() { settings.clearSettings(); });
        SecureServersRepository servers(&settings);
        ImportController importer(&servers, nullptr);
        QVector<QPair<QString, QJsonObject>> batch;
        for (int i = 0; i < 12; ++i) { batch.append({ QString::number(i), config(importer, true, 1500) }); }
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", batch));
        hop::EndpointHealthController health(&servers, nullptr, helper());
        health.checkAll();
        QTRY_COMPARE(health.findChildren<QProcess *>().size(), 2);
        QVERIFY(health.isBusy());
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", { { "new", config(importer, false) } }));
        QVERIFY(!health.isBusy());
        QVERIFY(health.statuses().isEmpty());
        QTest::qWait(100);
        QVERIFY(health.statuses().isEmpty());
        health.checkAll();
        QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 5000);
        QCOMPARE(health.statuses().size(), 1);
        QCOMPARE(health.statuses().value("new").toMap().value("state").toString(), QStringLiteral("unreachable"));
    }
    void missingHelperDoesNotProduceFalseFailure()
    {
        SecureQSettings settings(QStringLiteral("Hop-HealthTests-") + QUuid::createUuid().toString(), "isolated", nullptr, false);
        const auto cleanup = qScopeGuard([&]() { settings.clearSettings(); });
        SecureServersRepository servers(&settings);
        hop::EndpointHealthController health(&servers, nullptr, helper() + QStringLiteral(".missing"));
        QVERIFY(!health.available());
        health.checkAll();
        QVERIFY(!health.isBusy());
        QVERIFY(health.statuses().isEmpty());
    }
    void awgIsSerialAndCancelledBeforeWorkingTunnel()
    {
        SecureQSettings settings("Hop-AwgHealth", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings);
        ImportController importer(&servers, nullptr);
        const auto profile = awgConfig(importer);
        QVERIFY(amnezia::NativeServerConfig::fromJson(profile).containerConfig(amnezia::NativeServerConfig::fromJson(profile).defaultContainer).getAwgProtocolConfig());
        QVERIFY(servers.applyNativeSubscriptionSnapshot("awg-test", { { "a", profile }, { "b", profile }, { "c", profile } }));
        hop::EndpointHealthController health(&servers, nullptr, helper(), helper());
        health.checkAll();
        const auto running = [&]() { int count = 0; for (auto *process : health.findChildren<QProcess *>()) { count += process->state() != QProcess::NotRunning; } return count; };
        QTRY_COMPARE_WITH_TIMEOUT(running(), 1, 1000);
        QTest::qWait(100); QCOMPARE(running(), 1);
        health.setTunnelActive(true);
        QVERIFY(!health.isBusy()); QTRY_COMPARE(running(), 0);
        for (const auto &id : { "a", "b", "c" }) { QCOMPARE(health.statuses().value(id).toMap().value("state").toString(), QStringLiteral("deferred")); }
        health.checkAll(); QVERIFY(!health.isBusy()); QCOMPARE(running(), 0);
        health.setTunnelActive(false);
        health.checkAll();
        QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 7000);
        for (const auto &id : { "a", "b", "c" }) { QCOMPARE(health.statuses().value(id).toMap().value("state").toString(), QStringLiteral("reachable")); }
    }

    void differentAwgPeersRunInParallelWithBoundedConcurrency()
    {
        SecureQSettings settings("Hop-Awg-Parallel", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); ImportController importer(&servers, nullptr);
        QVector<QPair<QString, QJsonObject>> profiles;
        const auto originalKey = QString::fromLatin1(QByteArray(32, 1).toBase64());
        for (int index = 0; index < 5; ++index) {
            auto native = amnezia::NativeServerConfig::fromJson(awgConfig(importer));
            auto container = native.containerConfig(native.defaultContainer);
            container.getAwgProtocolConfig()->clientConfig->nativeConfig.replace("PublicKey = " + originalKey,
                "PublicKey = " + QString::fromLatin1(QByteArray(32, char(index + 2)).toBase64()));
            native.updateContainerConfig(native.defaultContainer, container);
            profiles.append({ QString::number(index), native.toJson() });
        }
        QVERIFY(servers.applyNativeSubscriptionSnapshot("awg-test", profiles));
        hop::EndpointHealthController health(&servers, nullptr, helper(), helper());
        const auto running = [&]() {
            int count = 0;
            for (auto *process : health.findChildren<QProcess *>()) { count += process->state() != QProcess::NotRunning; }
            return count;
        };
        int maximum = 0;
        connect(&health, &hop::EndpointHealthController::changed, &health, [&] { maximum = qMax(maximum, running()); });
        health.checkAll();
        QTRY_COMPARE_WITH_TIMEOUT(running(), 4, 1200);
        QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 7000);
        QCOMPARE(maximum, 4);
        for (int index = 0; index < 5; ++index) {
            QCOMPARE(health.statuses().value(QString::number(index)).toMap().value("state").toString(), QString("reachable"));
        }
    }

    void localAwgNetworkFailureDoesNotBecomeServerDowntime()
    {
        SecureQSettings settings("Hop-Awg-Network-Error", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); ImportController importer(&servers, nullptr);
        auto native = amnezia::NativeServerConfig::fromJson(awgConfig(importer));
        auto container = native.containerConfig(native.defaultContainer);
        container.getAwgProtocolConfig()->clientConfig->nativeConfig += "\n# HopProbeNetworkError\n";
        native.updateContainerConfig(native.defaultContainer, container);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("awg-test", {{"location", native.toJson()}}));
        hop::EndpointHealthController health(&servers, nullptr, helper(), helper());
        QVERIFY(health.checkLocation("location")); QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 2000);
        const auto result = health.statuses().value("location").toMap();
        QCOMPARE(result.value("state").toString(), QString("error"));
        QVERIFY(!result.value("detail").toString().isEmpty());
        QCOMPARE(health.history("location").value("count").toInt(), 0);
    }

    void batchDeadlineDoesNotDeclareUncheckedLocationsUnavailable()
    {
        SecureQSettings settings("Hop-Health-Deadline", "memory", nullptr, true, false);
        SecureServersRepository servers(&settings); ImportController importer(&servers, nullptr);
        QVERIFY(servers.applyNativeSubscriptionSnapshot("test", {{"a", config(importer, true, 1500)}, {"b", config(importer, true, 1500)}, {"c", config(importer, true, 1500)}}));
        hop::EndpointHealthController health(&servers, nullptr, helper());
        health.checkAll();
        auto *deadline = health.findChild<QTimer *>("hopHealthBatchDeadline"); QVERIFY(deadline);
        QVERIFY(deadline->isActive()); QCOMPARE(deadline->interval(), 240000);
        deadline->setInterval(50);
        QTRY_VERIFY_WITH_TIMEOUT(!health.isBusy(), 2000);
        for (const auto &id : {"a", "b", "c"}) {
            const auto result = health.statuses().value(id).toMap();
            QCOMPARE(result.value("state").toString(), QString("error"));
            QVERIFY(!result.value("detail").toString().isEmpty());
            QCOMPARE(health.history(id).value("count").toInt(), 0);
        }
    }
};
QTEST_GUILESS_MAIN(TestEndpointHealth)
#include "testEndpointHealth.moc"
