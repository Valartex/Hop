#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTextStream>
#include <QThread>
#include <QDateTime>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QFile input; if (!input.open(stdin, QIODevice::ReadOnly)) { return 2; }
    const auto request = QJsonDocument::fromJson(input.readLine(2 * 1024 * 1024)).object();
    const auto description = request.value("server").toObject().value("description").toString();
    const auto auditPath = qEnvironmentVariable("HOP_FAKE_PROVIDER_AUDIT");
    if (!auditPath.isEmpty()) {
        QFile audit(auditPath);
        if (audit.open(QIODevice::WriteOnly | QIODevice::Append)) {
            audit.write(QJsonDocument(QJsonObject { { "action", request.value("action") }, { "installation", request.value("installation") },
                { "country", request.value("country") }, { "force", request.value("force") } }).toJson(QJsonDocument::Compact) + '\n');
        }
    }
    const auto action = request.value("action").toString();
    if (description == "probe-slow") { QThread::msleep(800); }
    if (action == "probe" || action == "unlink" || action == "prepare") {
        if (description == "probe-error") { QTextStream(stdout) << "{\"code\":1108}" << Qt::endl; return 3; }
        auto server = request.value("server").toObject();
        auto api = server.value("api_config").toObject();
        api.remove("hop_profile_refresh_required");
        api.insert("server_country_code", request.value("country"));
        api.insert("public_key", QJsonObject { { "expires_at", QDateTime::currentDateTimeUtc().addSecs(600).toString(Qt::ISODate) } });
        server.insert("api_config", api);
        if (request.value("country") == "de" || description == "probe-rekey") {
            auto containers = server.value("containers").toArray();
            for (int index = 0; index < containers.size(); ++index) {
                auto container = containers[index].toObject();
                auto awg = container.value("awg").toObject();
                auto client = QJsonDocument::fromJson(awg.value("last_config").toString().toUtf8()).object();
                auto text = client.value("config").toString();
                text.replace("# HopProbeSlow", "");
                const auto oldKey = QString::fromLatin1(QByteArray(32, 1).toBase64());
                const auto newKey = QString::fromLatin1(QByteArray(32, 2).toBase64());
                text.replace((description == "probe-rekey" ? "PrivateKey = " : "PublicKey = ") + oldKey,
                    (description == "probe-rekey" ? "PrivateKey = " : "PublicKey = ") + newKey);
                client.insert("config", text); awg.insert("last_config", QString::fromUtf8(QJsonDocument(client).toJson(QJsonDocument::Compact)));
                container.insert("awg", awg); containers[index] = container;
            }
            server.insert("containers", containers);
        }
        QTextStream(stdout) << QJsonDocument(QJsonObject { { "code", 0 }, { "server", server },
            { "slotStable", description != "probe-unverified" } }).toJson(QJsonDocument::Compact) << Qt::endl;
        return 0;
    }
    if (request.value("action") != "catalog") { return 2; }
    if (description == "catalog-error") { QTextStream(stdout) << "{\"code\":17}" << Qt::endl; return 3; }
    const QJsonArray countries {
        QJsonObject { { "server_country_code", "" }, { "server_country_name", "Auto" } },
        QJsonObject { { "server_country_code", "nl" }, { "server_country_code_l10n", "NL" }, { "server_country_name", "Netherlands" }, { "available_protocols", QJsonArray { "awg" } } },
        QJsonObject { { "server_country_code", "de" }, { "server_country_code_l10n", "DE" }, { "server_country_name", "Germany" } },
        QJsonObject { { "server_country_code", "nl" }, { "server_country_code_l10n", "NL" }, { "server_country_name", "Netherlands" }, { "available_protocols", QJsonArray { "vless" } } }
    };
    const QJsonObject result { { "code", 0 }, { "account", QJsonObject { { "available_countries", countries },
        { "active_device_count", 7 }, { "max_device_count", 7 },
        { "subscription_end_date", QDateTime::currentDateTimeUtc().addSecs(description == "catalog-expired" ? -3600 : 20 * 86400).toString(Qt::ISODate) } } } };
    QTextStream(stdout) << QJsonDocument(result).toJson(QJsonDocument::Compact) << Qt::endl;
    return 0;
}
