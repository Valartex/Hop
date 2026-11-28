#pragma once

#include <QElapsedTimer>
#include <QHash>
#include "core/locations/platformTask.h"
#include <QQueue>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QVariantMap>
#include "core/repositories/secureServersRepository.h"
#include "locationHealthHistory.h"
#include "locationHistoryStore.h"
class SecureAppSettingsRepository;

namespace hop {
class EndpointHealthController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap statuses READ statuses NOTIFY changed)
    Q_PROPERTY(bool busy READ isBusy NOTIFY changed)
    Q_PROPERTY(bool available READ available CONSTANT)
public:
    explicit EndpointHealthController(SecureServersRepository *servers, QObject *parent = nullptr,
                                      const QString &probePath = QString(), const QString &awgProbePath = QString(), const QString &historyDirectory = QString());
    ~EndpointHealthController() override;
    QVariantMap statuses() const;
    bool isBusy() const { return !m_queue.isEmpty() || !m_active.isEmpty() || m_preparing; }
    bool available() const;
    bool canCheckLocation(const QString &id) const;
    Q_INVOKABLE void checkAll();
    void checkLocations(const QStringList &ids);
    void setHistorySelection(const QSet<QString> &ids, bool all) { m_historyIds = ids; m_historyAll = all; }
    Q_INVOKABLE bool checkLocation(const QString &id);
    Q_INVOKABLE QVariantMap history(const QString &id, int minutes = 0);
    void recordSample(const QString &id, int latency);
    void retainHistory(const QSet<QString> &ids) { m_history.retain(ids); if (m_store) { m_store->retain(ids); } emit historyChanged(); }
    Q_INVOKABLE void cancel();
    void resetNetworkHealth() { invalidate(); }
    void configureProvider(SecureAppSettingsRepository *settings, const QString &path = QString());
    void setTunnelActive(bool active, const QString &locationId = QString());
    void setRefreshIntervalMinutes(int minutes) {
        m_autoRefresh.stop();
        if (minutes > 0) { m_autoRefresh.start(qBound(1, minutes, 60) * 60000); }
    }
signals:
    void changed();
    void historyChanged();
    void scheduledCheckRequested();
private:
    struct Result { QString state; int milliseconds = -1; qint64 sampledAt = -1; QString detail; int errorCode = 0; };
    bool enqueueCheck(const QString &id);
    void dispatch();
    void invalidate();
    void completed(PlatformTask *process, int exitCode, QProcess::ExitStatus exitStatus);
    QByteArray probeConfiguration(const QString &id, bool &awg) const;
    bool canPrepareLocation(const QString &id) const;
    bool conflictsWithActiveTunnel(const QString &id, const QByteArray &config) const;
    static QByteArray awgPeerIdentity(const QByteArray &config);
    void prepareLocation(const QString &id);
    SecureServersRepository *m_servers;
    SecureAppSettingsRepository *m_appSettings = nullptr;
    QString m_providerPath;
    QPointer<PlatformTask> m_preparing;
    qint64 m_nextPreparationAt = 0;
    bool m_preparationWakePending = false;
    QHash<QString, QJsonObject> m_probeProfiles;
    QHash<QString, qint64> m_probeProfileAt;
    qsizetype m_probeProfileBytes = 0;
    QHash<QString, QString> m_preparationFailures;
    QString m_probePath;
    QString m_awgProbePath;
    bool m_tunnelActive = false;
    QString m_activeLocationId;
    QElapsedTimer m_clock;
    QTimer m_freshness;
    QTimer m_autoRefresh;
    QTimer m_batchDeadline;
    QQueue<QString> m_queue;
    QHash<PlatformTask *, QString> m_active;
    QSet<PlatformTask *> m_awgActive;
    QHash<PlatformTask *, QByteArray> m_awgPeers;
    QHash<QString, Result> m_results;
    LocationHealthHistory m_history;
    LocationHistoryStore *m_store = nullptr;
    QSet<QString> m_historyIds;
    bool m_historyAll = true;
};
} // namespace hop
