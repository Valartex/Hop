#include "endpointHealthController.h"
#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QUrl>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QUuid>
#include <QSignalBlocker>
#include "core/repositories/secureAppSettingsRepository.h"
#include "core/locations/controlPlaneResolver.h"
#include "core/locations/apiCatalogSnapshot.h"
#include "core/controllers/api/subscriptionController.h"
#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace hop {
EndpointHealthController::EndpointHealthController(SecureServersRepository *servers, QObject *parent, const QString &probePath, const QString &awgProbePath, const QString &historyDirectory)
    : QObject(parent), m_servers(servers),
      m_probePath(probePath.isEmpty() ? platformTaskPath(QStringLiteral("hop_endpoint_probe")) : probePath),
      m_awgProbePath(!awgProbePath.isEmpty() ? awgProbePath : probePath.isEmpty()
          ? platformTaskPath(QStringLiteral("hop_awg_probe")) : probePath + QStringLiteral(".awg"))
{
    if (!historyDirectory.isEmpty()) {
        m_store = new LocationHistoryStore(historyDirectory, this);
        connect(m_store, &LocationHistoryStore::changed, this, &EndpointHealthController::historyChanged);
    }
    m_clock.start();
    m_autoRefresh.setObjectName(QStringLiteral("hopHealthRefreshTimer"));
    m_autoRefresh.setParent(this);
    connect(&m_autoRefresh, &QTimer::timeout, this, &EndpointHealthController::scheduledCheckRequested);
    m_batchDeadline.setObjectName(QStringLiteral("hopHealthBatchDeadline"));
    m_batchDeadline.setParent(this); m_batchDeadline.setSingleShot(true);
    connect(this, &EndpointHealthController::changed, this, [this] { if (!isBusy()) { m_batchDeadline.stop(); } });
    connect(&m_batchDeadline, &QTimer::timeout, this, [this] {
        QStringList interrupted;
        for (auto it = m_results.cbegin(); it != m_results.cend(); ++it) {
            if (it->state == QStringLiteral("checking")) { interrupted.append(it.key()); }
        }
        const auto detail = QObject::tr("Проверка остановлена: превышено общее время ожидания. Проверьте нужную локацию отдельно.");
        {
            const QSignalBlocker block(this);
            cancel();
            for (const auto &id : interrupted) { m_results[id] = { QStringLiteral("error"), -1, -1, detail }; }
        }
        emit changed();
    });
    m_freshness.setInterval(30000);
    connect(&m_freshness, &QTimer::timeout, this, [this]() {
        bool updated = false;
        for (auto &result : m_results) {
            if ((result.state == QStringLiteral("reachable") || result.state == QStringLiteral("unreachable"))
                && m_clock.elapsed() - result.sampledAt >= 120000) {
                result.state = QStringLiteral("stale"); updated = true;
            }
        }
        if (updated) { emit changed(); }
    });
    connect(servers, &SecureServersRepository::serversBatchChanged, this, &EndpointHealthController::invalidate);
    connect(servers, &SecureServersRepository::serverAdded, this, &EndpointHealthController::invalidate);
    connect(servers, &SecureServersRepository::serverEdited, this, &EndpointHealthController::invalidate);
    connect(servers, &SecureServersRepository::serverRemoved, this, &EndpointHealthController::invalidate);
}

EndpointHealthController::~EndpointHealthController() { cancel(); }
bool EndpointHealthController::available() const { return platformTaskAvailable(m_probePath) || platformTaskAvailable(m_awgProbePath); }
void EndpointHealthController::configureProvider(SecureAppSettingsRepository *settings, const QString &path)
{
    cancel();
    m_appSettings = settings;
    m_providerPath = path.isEmpty() ? platformTaskPath(QStringLiteral("provider")) : path;
    m_probeProfiles.clear();
    m_probeProfileAt.clear();
    m_probeProfileBytes = 0;
}
bool EndpointHealthController::canCheckLocation(const QString &id) const
{
    bool awg = false;
    const auto config = probeConfiguration(id, awg);
    if (config.isEmpty()) { return canPrepareLocation(id) && platformTaskAvailable(m_awgProbePath); }
    return (!awg || !conflictsWithActiveTunnel(id, config)) && platformTaskAvailable(awg ? m_awgProbePath : m_probePath);
}

QVariantMap EndpointHealthController::statuses() const
{
    QVariantMap result;
    for (auto it = m_results.cbegin(); it != m_results.cend(); ++it) {
        result.insert(it.key(), QVariantMap { { QStringLiteral("state"), it->state },
                                              { QStringLiteral("latencyMs"), it->milliseconds }, { QStringLiteral("detail"), it->detail },
                                              { QStringLiteral("errorCode"), it->errorCode } });
    }
    return result;
}

QVariantMap EndpointHealthController::history(const QString &id, int minutes)
{
    const auto span = minutes > 0 ? qMin(minutes, 10080) * qint64(60000) : LocationHealthHistory::retentionMs;
    const auto until = QDateTime::currentMSecsSinceEpoch();
    const auto since = until - span;
    return m_store ? m_store->statistics(id, since, until) : m_history.statistics(id, since, until);
}
void EndpointHealthController::recordSample(const QString &id, int latency)
{
    if (!m_historyAll && !m_historyIds.contains(id)) { return; }
    const auto now = QDateTime::currentMSecsSinceEpoch();
    if (m_store) { m_store->record(id, latency, now); } else { m_history.record(id, latency, now); emit historyChanged(); }
}
bool EndpointHealthController::checkLocation(const QString &id)
{
    if (!isBusy()) { m_preparationFailures.clear(); }
    const bool accepted = enqueueCheck(id); dispatch(); emit changed(); return accepted;
}
bool EndpointHealthController::enqueueCheck(const QString &id)
{
    const auto native = m_servers->nativeConfig(id);
    const auto separator = id.indexOf('|');
    if (!native && (separator <= 0 || !m_servers->apiV2Config(id.left(separator)))) { return false; }
    if (m_queue.contains(id) || m_active.values().contains(id)) { return true; }
    bool awg = false; const auto config = probeConfiguration(id, awg);
    if (!native && config.isEmpty() && canPrepareLocation(id) && platformTaskAvailable(m_awgProbePath)) {
        m_queue.enqueue(id); m_results[id] = { QStringLiteral("checking") }; return true;
    }
    if (!native && config.isEmpty()) { return false; }
    if (config.isEmpty() || !platformTaskAvailable(awg ? m_awgProbePath : m_probePath)) {
        m_results[id] = { QStringLiteral("unsupported") }; emit changed(); return false;
    }
    if (awg && conflictsWithActiveTunnel(id, config)) { m_results[id] = { QStringLiteral("deferred") }; emit changed(); return false; }
    m_queue.enqueue(id); m_results[id] = { QStringLiteral("checking") }; return true;
}

void EndpointHealthController::cancel()
{
    m_batchDeadline.stop();
    m_queue.clear();
    if (m_preparing) {
        auto *process = m_preparing.data(); m_preparing = nullptr;
        disconnect(process, nullptr, this, nullptr); process->kill(); process->waitForFinished(1000); process->deleteLater();
    }
    const auto processes = m_active.keys();
    m_active.clear();
    m_awgActive.clear();
    m_awgPeers.clear();
    for (auto *process : processes) {
        disconnect(process, nullptr, this, nullptr);
        process->kill();
        process->waitForFinished(1000);
        process->deleteLater();
    }
    for (auto &result : m_results) {
        if (result.state == QStringLiteral("checking")) { result = { QStringLiteral("unknown") }; }
    }
    emit changed();
}

void EndpointHealthController::invalidate()
{
    cancel();
    m_probeProfiles.clear();
    m_probeProfileAt.clear();
    m_probeProfileBytes = 0;
    m_preparationFailures.clear();
    m_results.clear();
    m_freshness.stop();
    emit changed();
}

void EndpointHealthController::checkAll()
{
    QStringList ids;
    for (const auto &id : m_servers->orderedServerIds()) {
        const auto api = m_servers->apiV2Config(id);
        if (!api) { ids.append(id); continue; }
        if (api->apiConfig.availableCountries.isEmpty() && !api->apiConfig.serverCountryCode.isEmpty()) {
            ids.append(id + '|' + QString::fromLatin1(QUrl::toPercentEncoding(api->apiConfig.serverCountryCode)));
        }
        for (const auto &item : api->apiConfig.availableCountries) {
            const auto country = item.toObject().value(apiDefs::key::serverCountryCode).toString();
            if (!country.isEmpty()) { ids.append(id + '|' + QString::fromLatin1(QUrl::toPercentEncoding(country))); }
        }
    }
    checkLocations(ids);
}

void EndpointHealthController::checkLocations(const QStringList &ids)
{
    if (isBusy() || !available()) { return; }
    m_preparationFailures.clear();
    for (const auto &id : ids) { enqueueCheck(id); }
    if (ids.size() > 1 && isBusy()) { m_batchDeadline.start(240000); }
    dispatch();
    emit changed();
}

void EndpointHealthController::dispatch()
{
    // Подготовка следующего профиля не задерживает уже готовые сетевые пробы.
    // Совпадающий клиент/сервер по-прежнему проверяется последовательно.
    const auto pending = m_queue;
    for (const auto &id : pending) {
        bool awg = false;
        const auto config = probeConfiguration(id, awg);
        if (config.isEmpty() && canPrepareLocation(id)) {
            const auto service = id.left(id.indexOf('|'));
            if (m_preparationFailures.contains(service)) {
                m_queue.removeAll(id); m_results[id] = { QStringLiteral("error"), -1, -1, m_preparationFailures.value(service) }; continue;
            }
            if (!m_preparing) {
                const auto pause = m_nextPreparationAt - m_clock.elapsed();
                if (pause <= 0) {
                    m_nextPreparationAt = m_clock.elapsed() + 2000;
                    prepareLocation(id);
                } else if (!m_preparationWakePending) {
                    m_preparationWakePending = true;
                    QTimer::singleShot(int(pause), this, [this] { m_preparationWakePending = false; dispatch(); emit changed(); });
                }
            }
            continue;
        }
        if (config.isEmpty()) { m_queue.removeAll(id); m_results[id] = { QStringLiteral("unsupported") }; continue; }
        if (awg && conflictsWithActiveTunnel(id, config)) { m_queue.removeAll(id); m_results[id] = { QStringLiteral("deferred") }; continue; }
        const auto peer = awg ? awgPeerIdentity(config) : QByteArray();
        if (awg ? m_awgActive.size() >= 4 || (!m_awgActive.isEmpty() && (peer.isEmpty() || m_awgPeers.values().contains(QByteArray()) || m_awgPeers.values().contains(peer)))
                : m_active.size() - m_awgActive.size() >= 2) { continue; }
        m_queue.removeAll(id);
        auto *process = new PlatformTask(this);
        process->setProperty("hopProbeStartedAt", m_clock.elapsed());
        m_active.insert(process, id);
        if (awg) { m_awgActive.insert(process); m_awgPeers.insert(process, peer); }
        process->setProgram(awg ? m_awgProbePath : m_probePath);
        process->setProcessChannelMode(QProcess::SeparateChannels);
        connect(process, &QProcess::started, this, [process, config]() {
            process->write(config + '\n');
            process->closeWriteChannel();
        });
        connect(process, &QProcess::readyReadStandardError, this, [process]() { process->readAllStandardError(); });
        connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus status) { completed(process, code, status); });
        connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) { completed(process, -1, QProcess::CrashExit); }
        });
        QTimer::singleShot(15000, process, [this, process]() { if (m_active.contains(process)) { process->kill(); } });
        process->start();
    }
}

void EndpointHealthController::completed(PlatformTask *process, int exitCode, QProcess::ExitStatus exitStatus)
{
    if (!m_active.contains(process)) { return; }
    const auto id = m_active.take(process);
    const bool awg = m_awgActive.remove(process);
    m_awgPeers.remove(process);
    const auto output = process->readAllStandardOutput();
    const auto response = output.size() <= 1024 ? QJsonDocument::fromJson(output).object() : QJsonObject();
    const auto latency = response.value(QStringLiteral("latencyMs")).toInt(-1);
    const bool ok = exitCode == 0 && exitStatus == QProcess::NormalExit
        && response.value(QStringLiteral("ok")).toBool() && latency >= 0 && latency <= 15000;
    const bool unsupported = exitStatus == QProcess::NormalExit && exitCode == 4 && response.value(QStringLiteral("unsupported")).toBool();
    const auto reason = response.value(QStringLiteral("reason")).toString();
    const auto statistics = response.value(QStringLiteral("statistics")).toObject();
    const bool localFailure = awg && !ok && !unsupported && (exitCode < 0 || exitStatus != QProcess::NormalExit || (!reason.isEmpty() && reason != QLatin1String("reply"))
        || statistics.value(QStringLiteral("transportCode")).toInt() != 0);
    QString detail;
    if (localFailure) { detail = QObject::tr("Не удалось выполнить проверку локации. Время ответа сервера не измерено."); }
    else if (awg && !ok && !unsupported && reason == QLatin1String("reply")) {
        detail = statistics.value(QStringLiteral("last_handshake_time_sec")).toDouble() > 0
            ? QObject::tr("Туннель ответил, но DNS-запрос не завершился. Время ответа не измерено.")
            : QObject::tr("Сервер не ответил на рукопожатие AmneziaWG. Причина может быть в сети или параметрах профиля.");
    }
    m_results[id] = { ok ? QStringLiteral("reachable") : unsupported ? QStringLiteral("unsupported") : localFailure ? QStringLiteral("error") : QStringLiteral("unreachable"),
        ok ? latency : -1, m_clock.elapsed(), detail };
    if (!unsupported && !localFailure) { recordSample(id, ok ? latency : -1); }
    if (awg) {
        qInfo().noquote() << QStringLiteral("Hop AWG diagnostic: ok=%1 reason=%2 handshake=%3 rx=%4 tx=%5 transport=%6 elapsedMs=%7")
            .arg(ok).arg(reason).arg(statistics.value(QStringLiteral("last_handshake_time_sec")).toDouble() > 0)
            .arg(statistics.value(QStringLiteral("rx_bytes")).toDouble()).arg(statistics.value(QStringLiteral("tx_bytes")).toDouble())
            .arg(statistics.value(QStringLiteral("transportCode")).toInt())
            .arg(m_clock.elapsed() - process->property("hopProbeStartedAt").toLongLong());
    }
    disconnect(process, nullptr, this, nullptr);
    process->deleteLater();
    m_freshness.start();
    dispatch();
    emit changed();
}

QByteArray EndpointHealthController::probeConfiguration(const QString &id, bool &awg) const
{
    awg = false;
    const auto native = m_servers->nativeConfig(id);
    amnezia::ContainerConfig container;
    if (native) {
        if (native->subscription.value(QStringLiteral("retired")).toBool()) { return {}; }
        container = native->containerConfig(native->defaultContainer);
    } else {
        const auto separator = id.indexOf('|');
        if (separator <= 0) { return {}; }
        const auto source = m_servers->apiV2Config(id.left(separator));
        if (!source || source->apiConfig.isSubscriptionExpired()) { return {}; }
        auto api = *source;
        const auto country = QUrl::fromPercentEncoding(id.mid(separator + 1).toLatin1());
        if (m_probeProfiles.contains(id)) {
            if (m_clock.elapsed() - m_probeProfileAt.value(id) >= 10 * 60000) { return {}; }
            api = amnezia::ApiV2ServerConfig::fromJson(m_probeProfiles.value(id));
        } else if (api.apiConfig.profileRefreshRequired) {
            return {};
        }
        if (!api.hasContainers() || api.apiConfig.serverCountryCode != country) { return {}; }
        container = api.containerConfig(api.defaultContainer);
        auto text = container.protocolConfig.nativeConfig();
        const auto dns = api.getDnsPair(QStringLiteral("1.1.1.1"), QStringLiteral("8.8.8.8"));
        text.replace(QStringLiteral("$PRIMARY_DNS"), dns.first);
        text.replace(QStringLiteral("$SECONDARY_DNS"), dns.second);
        container.protocolConfig.setNativeConfig(text);
    }
    QByteArray config;
    if (const auto *protocol = container.getAwgProtocolConfig(); protocol && protocol->clientConfig) {
        awg = true;
        if (protocol->clientConfig->nativeConfig.size() > 65536) { return {}; }
        config = QJsonDocument(QJsonObject { { QStringLiteral("config"), protocol->clientConfig->nativeConfig } }).toJson(QJsonDocument::Compact);
    } else if (const auto *protocol = container.getXrayProtocolConfig(); protocol && protocol->clientConfig) {
        if (protocol->clientConfig->nativeConfig.size() > 65536) { return {}; }
        const auto document = QJsonDocument::fromJson(protocol->clientConfig->nativeConfig.toUtf8());
        const auto outbounds = document.object().value(QStringLiteral("outbounds")).toArray();
        if (outbounds.isEmpty() || outbounds.first().toObject().value(QStringLiteral("protocol")).toString() != QStringLiteral("vless")) { return {}; }
        config = document.toJson(QJsonDocument::Compact);
    }
    return config.size() <= 65536 ? config : QByteArray();
}

bool EndpointHealthController::canPrepareLocation(const QString &id) const
{
    if (!m_appSettings || QUuid(m_appSettings->getInstallationUuid(false)).isNull() || !platformTaskAvailable(m_providerPath)) { return false; }
    const auto separator = id.indexOf('|');
    if (separator <= 0) { return false; }
    const auto api = m_servers->apiV2Config(id.left(separator));
    if (!api || !api->hasContainers() || api->serviceProtocol() != QLatin1String("awg")
        || api->apiConfig.isSubscriptionExpired() || (!api->isPremium() && !api->isExternalPremium())) { return false; }
    const auto country = QUrl::fromPercentEncoding(id.mid(separator + 1).toLatin1());
    for (const auto &item : api->apiConfig.availableCountries) {
        if (item.toObject().value(apiDefs::key::serverCountryCode).toString() == country && !country.isEmpty()) { return true; }
    }
    return false;
}

bool EndpointHealthController::conflictsWithActiveTunnel(const QString &id, const QByteArray &config) const
{
    if (!m_tunnelActive) { return false; }
    if (m_activeLocationId.isEmpty() || id == m_activeLocationId) { return true; }
    bool awg = false;
    const auto active = probeConfiguration(m_activeLocationId, awg);
    if (active.isEmpty()) { return true; }
    if (!awg) { return false; }
    const auto current = awgPeerIdentity(active), candidate = awgPeerIdentity(config);
    return current.isEmpty() || candidate.isEmpty() || current == candidate;
}

QByteArray EndpointHealthController::awgPeerIdentity(const QByteArray &config)
{
    const auto text = QJsonDocument::fromJson(config).object().value(QStringLiteral("config")).toString();
    const auto field = [&](const QString &name) {
        return QRegularExpression(QStringLiteral("^\\s*%1\\s*=\\s*([^\\s#;]+)").arg(name),
            QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption).match(text).captured(1);
    };
    const auto client = field(QStringLiteral("PrivateKey")), server = field(QStringLiteral("PublicKey"));
    return client.isEmpty() || server.isEmpty() ? QByteArray()
        : QCryptographicHash::hash((client + QLatin1Char('|') + server).toUtf8(), QCryptographicHash::Sha256);
}

void EndpointHealthController::prepareLocation(const QString &id)
{
    const auto service = id.left(id.indexOf('|'));
    const auto original = m_servers->apiV2Config(service);
    if (!original) { m_queue.removeAll(id); return; }
    const auto fingerprint = QCryptographicHash::hash(QJsonDocument(original->toJson()).toJson(QJsonDocument::Compact), QCryptographicHash::Sha256);
    const QJsonObject request { { QStringLiteral("action"), QStringLiteral("probe") }, { QStringLiteral("server"), original->toJson() },
        { QStringLiteral("country"), QUrl::fromPercentEncoding(id.mid(id.indexOf('|') + 1).toLatin1()) },
        { QStringLiteral("installation"), m_appSettings->getInstallationUuid(false) },
        { QStringLiteral("gateway"), m_appSettings->getGatewayEndpoint() }, { QStringLiteral("strict"), m_appSettings->isStrictKillSwitchEnabled() },
        { QStringLiteral("gatewayState"), QString::fromLatin1(m_appSettings->readGatewayProxyUrls(QStringLiteral("agw_state")).toBase64()) } };
    auto *process = new PlatformTask(this); m_preparing = process;
    const auto startedAt = m_clock.elapsed();
    process->setProgram(m_providerPath); process->setArguments({ QStringLiteral("--provider-task") });
    process->setProcessEnvironment(controlPlane::environment());
    const auto input = QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n';
    const auto output = QSharedPointer<QByteArray>::create();
    connect(process, &QProcess::started, this, [process, input]() { process->write(input); process->closeWriteChannel(); });
    connect(process, &QProcess::readyReadStandardError, this, [process]() { process->readAllStandardError(); });
    connect(process, &QProcess::readyReadStandardOutput, this, [process, output]() {
        output->append(process->readAllStandardOutput());
        if (output->size() > 2 * 1024 * 1024) { output->clear(); process->kill(); }
    });
    const auto finish = [this, process, output, id, service, fingerprint, startedAt](int code, QProcess::ExitStatus status) {
        if (m_preparing != process) { return; }
        output->append(process->readAllStandardOutput());
        m_preparing = nullptr; disconnect(process, nullptr, this, nullptr); process->deleteLater();
        const auto response = output->size() <= 2 * 1024 * 1024 ? QJsonDocument::fromJson(*output).object() : QJsonObject();
        const bool timedOut = process->property("hopDiagnosticTimeout").toBool();
        const int apiCode = timedOut ? int(amnezia::ErrorCode::ApiConfigTimeoutError) : response.value(QStringLiteral("code")).toInt(-1);
        const auto current = m_servers->apiV2Config(service);
        const auto server = response.value(QStringLiteral("server")).toObject();
        const auto prepared = amnezia::ApiV2ServerConfig::fromJson(server);
        const auto profileBytes = QJsonDocument(server).toJson(QJsonDocument::Compact).size();
        SubscriptionController::ProtocolData originalKeys, preparedKeys;
        const bool valid = code == 0 && status == QProcess::NormalExit && response.value(QStringLiteral("code")).toInt(-1) == 0
            && response.value(QStringLiteral("slotStable")).toBool() && current && prepared.hasContainers()
            && profileBytes <= 256 * 1024
            && QCryptographicHash::hash(QJsonDocument(current->toJson()).toJson(QJsonDocument::Compact), QCryptographicHash::Sha256) == fingerprint
            && prepared.apiConfig.serverCountryCode == QUrl::fromPercentEncoding(id.mid(id.indexOf('|') + 1).toLatin1())
            && serverConfigUtils::isConfigFormatVersionSupported(server)
            && serverConfigUtils::configTypeFromJson(server) == m_servers->serverKind(service)
            && prepared.authData.toJson() == current->authData.toJson()
            && SubscriptionController::diagnosticProtocolData(*current, originalKeys)
            && SubscriptionController::diagnosticProtocolData(prepared, preparedKeys)
            && originalKeys.wireGuardClientPrivKey == preparedKeys.wireGuardClientPrivKey;
        qInfo().noquote() << QStringLiteral("Hop diagnostic profile: elapsedMs=%1 api=%2 valid=%3")
            .arg(m_clock.elapsed() - startedAt).arg(apiCode).arg(valid);
        if (valid) {
            if (m_probeProfiles.contains(id)) { m_probeProfileBytes -= QJsonDocument(m_probeProfiles.value(id)).toJson(QJsonDocument::Compact).size(); }
            if (m_probeProfileBytes + profileBytes > 8 * 1024 * 1024 || m_probeProfiles.size() >= 128) {
                m_probeProfiles.clear(); m_probeProfileAt.clear(); m_probeProfileBytes = 0;
            }
            m_probeProfiles.insert(id, server);
            m_probeProfileAt.insert(id, m_clock.elapsed());
            m_probeProfileBytes += profileBytes;
            const auto state = QByteArray::fromBase64(response.value(QStringLiteral("gatewayState")).toString().toLatin1());
            if (!state.isEmpty() && state.size() <= 256 * 1024 && QJsonDocument::fromJson(state).isObject()) {
                m_appSettings->writeGatewayProxyUrls(QStringLiteral("agw_state"), state);
            }
        } else {
            qWarning().noquote() << QStringLiteral("Hop diagnostic profile rejected: exit=%1 api=%2 bytes=%3 slots=%4 sourceKey=%5 returnedKey=%6 country=%7 format=%8 auth=%9")
                .arg(code).arg(apiCode).arg(output->size())
                .arg(response.value(QStringLiteral("slotStable")).toBool())
                .arg(current && SubscriptionController::diagnosticProtocolData(*current, originalKeys))
                .arg(SubscriptionController::diagnosticProtocolData(prepared, preparedKeys))
                .arg(prepared.apiConfig.serverCountryCode == QUrl::fromPercentEncoding(id.mid(id.indexOf('|') + 1).toLatin1()))
                .arg(serverConfigUtils::isConfigFormatVersionSupported(server))
                .arg(current && prepared.authData.toJson() == current->authData.toJson());
            auto detail = response.value(QStringLiteral("detail")).toString();
            if (detail.isEmpty() || detail.size() > 512) {
                detail = providerFailureMessage(apiCode, response.value(QStringLiteral("captchaRequired")).toBool());
            }
            if (response.value(QStringLiteral("stopService")).toBool() || (!timedOut && (code < 0 || status != QProcess::NormalExit))) {
                m_preparationFailures.insert(service, detail);
            }
            m_queue.removeAll(id); m_results[id] = { QStringLiteral("error"), -1, -1, detail, apiCode };
        }
        dispatch(); emit changed();
    };
    connect(process, &QProcess::finished, this, finish);
    connect(process, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) { if (error == QProcess::FailedToStart) { finish(-1, QProcess::CrashExit); } });
    QTimer::singleShot(20000, process, [this, process]() {
        if (m_preparing == process) { process->setProperty("hopDiagnosticTimeout", true); process->kill(); }
    });
    process->start();
}

void EndpointHealthController::setTunnelActive(bool active, const QString &locationId)
{
#ifdef Q_OS_ANDROID
    QJniObject::callStaticMethod<void>("org/amnezia/vpn/HopDiagnosticsClient", "setVpnActive", "(Z)V", jboolean(active));
#endif
    if (m_tunnelActive == active && m_activeLocationId == locationId) { return; }
    m_tunnelActive = active;
    m_activeLocationId = locationId;
    if (active) {
        if (m_preparing) {
            auto *process = m_preparing.data(); m_preparing = nullptr;
            disconnect(process, nullptr, this, nullptr); process->kill(); process->waitForFinished(1000); process->deleteLater();
        }
        // Второе AWG-соединение с тем же ключом может перенести endpoint и оборвать рабочий туннель.
        // Сначала завершаем диагностический процесс, затем разрешаем запуск основной VPN-сессии.
        const auto processes = m_awgActive.values();
        for (auto *process : processes) {
            const auto id = m_active.take(process); m_awgActive.remove(process); m_awgPeers.remove(process);
            disconnect(process, nullptr, this, nullptr); process->kill(); process->waitForFinished(1000); process->deleteLater();
            m_results[id] = { QStringLiteral("deferred") };
        }
        for (auto it = m_queue.begin(); it != m_queue.end();) {
            bool awg = false; probeConfiguration(*it, awg);
            if (awg || canPrepareLocation(*it)) { m_results[*it] = { QStringLiteral("deferred") }; it = m_queue.erase(it); }
            else { ++it; }
        }
    } else {
        for (auto &result : m_results) { if (result.state == QStringLiteral("deferred")) { result = { QStringLiteral("unknown") }; } }
    }
    dispatch(); emit changed();
}
} // namespace hop
