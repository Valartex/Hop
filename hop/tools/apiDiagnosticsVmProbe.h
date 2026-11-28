#pragma once
#include <QEventLoop>
#include <QSettings>
#include <tlhelp32.h>
#include "core/locations/apiDeviceRegistration.h"
#include "core/locations/endpointHealthController.h"
#include "core/locations/apiCatalogSnapshot.h"
#include "core/controllers/connectionController.h"
#include "core/utils/constants/configKeys.h"
#include "vpnConnection.h"
#include "core/controllers/gatewayController.h"
#include "core/utils/constants/apiConstants.h"

// Проверяем существующую регистрацию гостевого Hop. Не выдаём .conf, не
// создаём тестовый UUID и не отзываем чужие подключения ради испытания.
inline bool guestHopProcessIsRunning()
{
    const auto processes = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (processes == INVALID_HANDLE_VALUE) { return true; }
    const auto closeProcesses = qScopeGuard([&] { CloseHandle(processes); });
    PROCESSENTRY32W process {}; process.dwSize = sizeof(process);
    if (Process32FirstW(processes, &process)) {
        do {
            if (QString::fromWCharArray(process.szExeFile).compare(QStringLiteral("Hop.exe"), Qt::CaseInsensitive) == 0) {
                return true;
            }
        } while (Process32NextW(processes, &process));
    }
    return false;
}

inline QTextStream *& apiDiagnosticsOutput() { static QTextStream *stream = nullptr; return stream; }

inline int probeApiDiagnosticsInVm(const QString &input, QTextStream &output)
{
    apiDiagnosticsOutput() = &output;
    const auto logger = qInstallMessageHandler([](QtMsgType, const QMessageLogContext &, const QString &message) {
        if (message.startsWith(QStringLiteral("Hop diagnostic profile")) && apiDiagnosticsOutput()) { *apiDiagnosticsOutput() << message << Qt::endl; }
    });
    const auto restore = qScopeGuard([&] { apiDiagnosticsOutput() = nullptr; qInstallMessageHandler(logger); });
    if (guestHopProcessIsRunning()) { output << "Close Hop in guest before testing the saved registration; no slots allocated" << Qt::endl; return 6; }
    QSettings raw(QStringLiteral("Hop"), QStringLiteral("Hop"));
    if (!raw.contains(QStringLiteral("Servers/serversList"))) { output << "No saved guest Hop subscriptions; no slots allocated" << Qt::endl; return 6; }
    SecureQSettings saved(QStringLiteral("Hop"), QStringLiteral("Hop"));
    const auto identity = saved.value(QStringLiteral("Conf/installationUuid")).toString();
    if (QUuid(identity).isNull()) { return 6; }
    const auto envelope = QJsonDocument::fromJson(QByteArray::fromBase64(input.section('\n', 0, 0).mid(6).toLatin1(), QByteArray::Base64UrlEncoding)).object();
    if (QUuid(envelope.value(QStringLiteral("forbidInstallation")).toString()) == QUuid(identity)) {
        output << "Guest registration matches the host; refused without API profile requests" << Qt::endl; return 6;
    }
    const auto entries = QJsonDocument::fromJson(saved.value(QStringLiteral("Servers/serversList")).toByteArray()).array();
    QJsonObject source;
    for (const auto &entry : entries) {
        const auto api = amnezia::ApiV2ServerConfig::fromJson(entry.toObject());
        if (api.hasContainers() && (api.isPremium() || api.isExternalPremium()) && api.serviceProtocol() == QLatin1String("awg")) { source = entry.toObject(); break; }
    }
    if (source.isEmpty()) { output << "No saved Premium profile in guest; no slots allocated" << Qt::endl; return 6; }
    SecureQSettings memory(QStringLiteral("Hop-VM-API-Diagnostics"), QStringLiteral("memory"), nullptr, true, false);
    memory.setValue(QStringLiteral("Conf/installationUuid"), identity);
    SecureServersRepository servers(&memory); SecureAppSettingsRepository appSettings(&memory);
    const auto id = servers.addServer(QStringLiteral("diagnostics"), source, serverConfigUtils::configTypeFromJson(source));
    SubscriptionController subscription(&servers, &appSettings);
    if (input.contains(QStringLiteral("# HopApiDiagnosticsSavedOnly"))) {
        const auto current = servers.apiV2Config(id);
        auto text = current->containerConfig(current->defaultContainer).protocolConfig.nativeConfig();
        const auto dns = current->getDnsPair(QStringLiteral("1.1.1.1"), QStringLiteral("8.8.8.8"));
        text.replace(QStringLiteral("$PRIMARY_DNS"), dns.first); text.replace(QStringLiteral("$SECONDARY_DNS"), dns.second);
        QProcess probe; probe.start(QCoreApplication::applicationDirPath() + QStringLiteral("/hop_awg_probe.exe"));
        if (!probe.waitForStarted(2000)) { return 6; }
        probe.write(QJsonDocument(QJsonObject { { QStringLiteral("config"), text } }).toJson(QJsonDocument::Compact) + '\n');
        probe.closeWriteChannel();
        if (!probe.waitForFinished(14000)) { probe.kill(); probe.waitForFinished(1000); return 6; }
        output << "Saved profile probe, no API requests: " << probe.readAllStandardOutput() << Qt::endl;
        return probe.exitCode();
    }
    QJsonObject account;
    auto error = subscription.getAccountInfo(id, account);
    const auto before = hop::ApiDeviceRegistration::read(account);
    output << "Account preflight: " << int(error) << "; occupied slots: " << before.used << "; existing registration: " << before.contains(identity) << Qt::endl;
    if (error != amnezia::ErrorCode::NoError || !before.contains(identity)) { return 6; }
    QString detail;
    const auto countries = hop::readApiCountries(account, detail);
    auto api = *servers.apiV2Config(id); api.apiConfig.availableCountries = countries;
    servers.editServer(id, api.toJson(), servers.serverKind(id));
    output << "Available countries: " << countries.size() << Qt::endl;
    QStringList countryCodes;
    for (const auto &item : countries) { countryCodes.append(item.toObject().value(apiDefs::key::serverCountryCode).toString()); }
    output << "Catalog country codes: " << countryCodes.join(',') << Qt::endl;
    const auto originalCountry = api.apiConfig.serverCountryCode;
    error = subscription.prepareDiagnosticProfile(id, originalCountry, detail);
    if (error != amnezia::ErrorCode::NoError) { output << "Baseline profile preparation: " << int(error) << "; " << detail << Qt::endl; return 6; }
    api = *servers.apiV2Config(id); api.apiConfig.availableCountries = countries;
    servers.editServer(id, api.toJson(), servers.serverKind(id));
    const auto original = api.toJson();
    SubscriptionController::ProtocolData baselineKeys;
    const auto expiry = QDateTime::fromString(api.apiConfig.publicKey.expiresAt, Qt::ISODate);
    output << "Baseline metadata: diagnostic keys valid " << SubscriptionController::diagnosticProtocolData(api, baselineKeys)
        << "; refresh timestamp elapsed " << (expiry.isValid() && expiry <= QDateTime::currentDateTimeUtc()) << Qt::endl;
    hop::EndpointHealthController health(&servers);
    const auto measure = [&](const QString &country) {
        const auto location = id + '|' + QString::fromLatin1(QUrl::toPercentEncoding(country));
        QEventLoop loop; QTimer deadline; deadline.setSingleShot(true);
        QObject::connect(&deadline, &QTimer::timeout, &loop, &QEventLoop::quit);
        const auto completion = QObject::connect(&health, &hop::EndpointHealthController::changed, &loop, [&] { if (!health.isBusy()) { loop.quit(); } });
        const bool started = health.checkLocation(location);
        if (started && health.isBusy()) { deadline.start(17000); loop.exec(); }
        QObject::disconnect(completion);
        const auto result = health.statuses().value(location).toMap();
        output << "Country " << country << ": " << result.value("state").toString() << "; latency ms: " << result.value("latencyMs", -1).toInt() << Qt::endl;
        if (health.isBusy()) { health.cancel(); return false; }
        if (input.contains(QStringLiteral("# HopApiDiagnosticsInspect"))) {
            const auto current = servers.apiV2Config(id);
            if (current && current->apiConfig.serverCountryCode == country) {
                auto text = current->containerConfig(current->defaultContainer).protocolConfig.nativeConfig();
                const auto dns = current->getDnsPair(QStringLiteral("1.1.1.1"), QStringLiteral("8.8.8.8"));
                text.replace(QStringLiteral("$PRIMARY_DNS"), dns.first); text.replace(QStringLiteral("$SECONDARY_DNS"), dns.second);
                QProcess probe; probe.start(QCoreApplication::applicationDirPath() + QStringLiteral("/hop_awg_probe.exe"));
                if (probe.waitForStarted(2000)) {
                    probe.write(QJsonDocument(QJsonObject { { QStringLiteral("config"), text } }).toJson(QJsonDocument::Compact) + '\n');
                    probe.closeWriteChannel();
                    if (!probe.waitForFinished(14000)) { probe.kill(); probe.waitForFinished(1000); }
                    const auto reply = QJsonDocument::fromJson(probe.readAllStandardOutput()).object();
                    output << "Probe metadata: " << QJsonDocument(reply).toJson(QJsonDocument::Compact) << Qt::endl;
                }
            }
        }
        return started && result.value("state") == "reachable";
    };
    const bool baseline = measure(originalCountry);
    const auto keyCountry = QRegularExpression(QStringLiteral("# HopApiDiagnosticsKeyCountry=([a-z0-9-]+)")).match(input).captured(1);
    if (!keyCountry.isEmpty()) {
        bool restored = false;
        const auto restoreKeys = qScopeGuard([&] {
            if (!restored) { subscription.updateServiceFromGateway(id, originalCountry, true, nullptr, nullptr, &baselineKeys); }
        });
        GatewayController gateway(appSettings.getGatewayEndpoint(), appSettings.isDevGatewayEnv(), apiDefs::requestTimeoutMsecs,
            appSettings.isStrictKillSwitchEnabled(), &appSettings);
        SubscriptionController explicitFalse(&servers, &appSettings,
            [&gateway](const QString &endpoint, const QJsonObject &payload, QByteArray &response) {
                auto request = payload; request.insert(QStringLiteral("is_connect_event"), false);
                return gateway.post(endpoint, request, response);
            });
        error = explicitFalse.updateServiceFromGateway(id, keyCountry, false, nullptr, nullptr, &baselineKeys);
        output << "Other country reused-key explicit-false API: " << int(error) << Qt::endl;
        const bool reused = error == amnezia::ErrorCode::NoError && measure(keyCountry);
        error = subscription.updateServiceFromGateway(id, keyCountry, false, nullptr, nullptr, &baselineKeys);
        output << "Other country reused-key omitted-flag API: " << int(error) << Qt::endl;
        const bool omitted = error == amnezia::ErrorCode::NoError && measure(keyCountry);
        error = subscription.updateServiceFromGateway(id, keyCountry, false);
        output << "Other country fresh-key API: " << int(error) << Qt::endl;
        const bool fresh = error == amnezia::ErrorCode::NoError && measure(keyCountry);
        error = subscription.updateServiceFromGateway(id, originalCountry, true, nullptr, nullptr, &baselineKeys);
        restored = error == amnezia::ErrorCode::NoError;
        output << "Original-key restore API: " << int(error) << Qt::endl;
        const bool retained = restored && measure(originalCountry);
        error = subscription.getAccountInfo(id, account);
        const auto after = hop::ApiDeviceRegistration::read(account);
        output << "Other-country comparison baseline/reused/omitted/fresh/restored: " << baseline << '/' << reused << '/' << omitted << '/' << fresh << '/' << retained
            << "; slots after: " << after.used << "; same registrations/files: " << before.sameSlots(after) << Qt::endl;
        return error == amnezia::ErrorCode::NoError && before.sameSlots(after) && restored ? 0 : 6;
    }
    if (input.contains(QStringLiteral("# HopApiDiagnosticsFreshKey"))) {
        // Сравниваем штатное обновление со старым ключом только в гостевой регистрации.
        // Всегда возвращаем исходный ключ; файлы и новые UUID не создаются.
        bool restored = false;
        const auto restoreKeys = qScopeGuard([&] {
            if (!restored) { subscription.updateServiceFromGateway(id, originalCountry, false, nullptr, nullptr, &baselineKeys); }
        });
        error = subscription.updateServiceFromGateway(id, originalCountry, true);
        output << "Fresh-key API: " << int(error) << Qt::endl;
        const bool fresh = error == amnezia::ErrorCode::NoError && measure(originalCountry);
        error = subscription.updateServiceFromGateway(id, originalCountry, false, nullptr, nullptr, &baselineKeys);
        restored = error == amnezia::ErrorCode::NoError;
        output << "Original-key restore API: " << int(error) << Qt::endl;
        const bool retained = restored && measure(originalCountry);
        error = subscription.getAccountInfo(id, account);
        const auto after = hop::ApiDeviceRegistration::read(account);
        output << "Key comparison baseline/fresh/restored: " << baseline << '/' << fresh << '/' << retained
            << "; slots after: " << after.used << "; same registrations/files: " << before.sameSlots(after) << Qt::endl;
        return error == amnezia::ErrorCode::NoError && before.sameSlots(after) && restored ? 0 : 6;
    }
    const bool activeMode = input.contains(QStringLiteral("# HopApiDiagnosticsActive"));
    VpnConnection vpn(&servers, &appSettings); ConnectionController controller(&servers, &appSettings, &vpn);
    QJsonObject configuration; DockerContainer container = DockerContainer::None;
    bool tunnelStarted = false;
    const auto stopTunnel = [&] {
        if (!tunnelStarted) { return true; }
        QEventLoop stopped; QTimer deadline; deadline.setSingleShot(true);
        QObject::connect(&deadline, &QTimer::timeout, &stopped, &QEventLoop::quit);
        const auto completion = QObject::connect(&vpn, &VpnConnection::connectionStateChanged, &stopped, [&](Vpn::ConnectionState state) {
            if (state == Vpn::ConnectionState::Disconnected) { stopped.quit(); }
        });
        vpn.disconnectFromVpn();
        if (vpn.connectionState() != Vpn::ConnectionState::Disconnected) { deadline.start(15000); stopped.exec(); }
        QObject::disconnect(completion);
        const bool disconnected = vpn.connectionState() == Vpn::ConnectionState::Disconnected;
        if (disconnected) { tunnelStarted = false; }
        output << "Active tunnel cleanup disconnected: " << disconnected << Qt::endl;
        return disconnected;
    };
    const auto cleanupTunnel = qScopeGuard([&] { stopTunnel(); });
    const auto checkActive = [&] {
        QProcess probe;
        probe.start(QCoreApplication::applicationDirPath() + QStringLiteral("/hop_tunnel_probe.exe"));
        if (!probe.waitForStarted(5000)) { return false; }
        const auto bytes = QJsonDocument(QJsonObject { { "interface", "Hop" }, { "resolver", configuration.value(configKey::dns1) } }).toJson(QJsonDocument::Compact) + '\n';
        probe.write(bytes); probe.closeWriteChannel();
        if (!probe.waitForFinished(12000)) { probe.kill(); probe.waitForFinished(1000); return false; }
        const auto result = QJsonDocument::fromJson(probe.readAllStandardOutput()).object();
        return probe.exitCode() == 0 && result.value("ok").toBool();
    };
    if (activeMode) {
        servers.setDefaultServer(id);
        const auto prepared = controller.prepareConnection(id, configuration, container);
        if (prepared != amnezia::ErrorCode::NoError) { output << "Active profile preparation: " << int(prepared) << Qt::endl; return 6; }
        QEventLoop connected; QTimer deadline; deadline.setSingleShot(true);
        QObject::connect(&deadline, &QTimer::timeout, &connected, &QEventLoop::quit);
        const auto completion = QObject::connect(&vpn, &VpnConnection::connectionStateChanged, &connected, [&](Vpn::ConnectionState state) {
            if (state == Vpn::ConnectionState::Connected || state == Vpn::ConnectionState::Error) { connected.quit(); }
        });
        tunnelStarted = true; vpn.connectToVpn(id, container, configuration);
        if (vpn.connectionState() != Vpn::ConnectionState::Connected) { deadline.start(25000); connected.exec(); }
        QObject::disconnect(completion);
        if (vpn.connectionState() != Vpn::ConnectionState::Connected || !checkActive()) {
            output << "Active tunnel baseline failed: state " << int(vpn.connectionState()) << "; error " << int(vpn.lastError()) << Qt::endl; return 6;
        }
        health.setTunnelActive(true, id + '|' + QString::fromLatin1(QUrl::toPercentEncoding(originalCountry)));
        output << "Active tunnel baseline verified" << Qt::endl;
    }
    const int page = QRegularExpression(QStringLiteral("# HopApiDiagnosticsPage=(\\d{1,3})")).match(input).captured(1).toInt();
    const auto startValue = QRegularExpression(QStringLiteral("# HopApiDiagnosticsStart=(\\d{1,3})")).match(input);
    const auto countValue = QRegularExpression(QStringLiteral("# HopApiDiagnosticsCount=(\\d{1,2})")).match(input);
    const int start = startValue.hasMatch() ? startValue.captured(1).toInt() : page * 2;
    const int count = countValue.hasMatch() ? qBound(1, countValue.captured(1).toInt(), 4) : 2;
    health.configureProvider(&appSettings, QCoreApplication::applicationDirPath() + QStringLiteral("/Hop.exe"));
    int checked = 0;
    QStringList locations;
    const auto requested = QRegularExpression(QStringLiteral("# HopApiDiagnosticsCountries=([^\\r\\n]+)")).match(input).captured(1).split(',', Qt::SkipEmptyParts);
    if (!requested.isEmpty()) {
        for (const auto &country : requested.mid(0, 4)) {
            if (!countryCodes.contains(country)) { output << "Unknown requested country" << Qt::endl; return 6; }
            locations.append(id + '|' + QString::fromLatin1(QUrl::toPercentEncoding(country)));
        }
    } else {
        for (int index = start; index < qMin(int(countries.size()), start + count); ++index) {
            const auto country = countries[index].toObject().value(apiDefs::key::serverCountryCode).toString();
            locations.append(id + '|' + QString::fromLatin1(QUrl::toPercentEncoding(country)));
        }
    }
    output << "Batch country indices: " << start << " through " << qMin(int(countries.size()) - 1, start + count - 1) << Qt::endl;
    for (const auto &location : locations) { output << "Queued country: " << location.section('|', 1) << Qt::endl; }
    QEventLoop batch; QTimer batchDeadline; batchDeadline.setSingleShot(true);
    QSet<QString> reported;
    QObject::connect(&batchDeadline, &QTimer::timeout, &batch, &QEventLoop::quit);
    const auto completion = QObject::connect(&health, &hop::EndpointHealthController::changed, &batch, [&] {
        const auto statuses = health.statuses();
        for (const auto &location : locations) {
            const auto result = statuses.value(location).toMap();
            const auto state = result.value("state").toString();
            if (!reported.contains(location) && !state.isEmpty() && state != "checking" && state != "unknown") {
                reported.insert(location);
                output << "Finished country " << location.section('|', 1) << ": " << state << "; latency ms: " << result.value("latencyMs", -1).toInt() << Qt::endl;
            }
        }
        if (!health.isBusy()) { batch.quit(); }
    });
    health.checkLocations(locations);
    if (health.isBusy()) { batchDeadline.start(locations.size() == 1 ? 100000 : 70000); batch.exec(); }
    QObject::disconnect(completion);
    if (health.isBusy()) { health.cancel(); output << "Batch deadline exceeded" << Qt::endl; return 6; }
    int providerErrors = 0;
    for (const auto &location : locations) {
        const auto result = health.statuses().value(location).toMap();
        output << "Country " << location.section('|', 1) << ": " << result.value("state").toString()
            << "; latency ms: " << result.value("latencyMs", -1).toInt() << "; " << result.value("detail").toString() << Qt::endl;
        if (result.value("state") == "error" && result.value("errorCode").toInt() >= 1100) { ++providerErrors; }
        else if (result.value("state") != "reachable" && result.value("state") != "unreachable") { return 6; }
        ++checked;
    }
    if (servers.apiV2Config(id)->toJson() != original || appSettings.getInstallationUuid(false) != identity) { return 6; }
    const bool retained = activeMode ? checkActive() : measure(originalCountry);
    const bool stopped = stopTunnel();
    error = subscription.getAccountInfo(id, account);
    const auto after = hop::ApiDeviceRegistration::read(account);
    output << "Checked: " << checked << "; baseline before/after: " << baseline << "/" << retained
        << "; slots after: " << after.used << "; same registrations/files: " << before.sameSlots(after) << Qt::endl;
    if (error != amnezia::ErrorCode::NoError || !before.sameSlots(after) || (baseline && !retained) || checked == 0 || !stopped) { return 6; }
    return providerErrors > 0 ? 5 : 0;
}
