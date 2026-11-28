#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
#include <QUuid>
#include "core/utils/constants/apiKeys.h"

namespace hop {
// Считаем регистрации устройств и выгруженные файлы раздельно. Смена страны
// существующего устройства не создаёт ещё одну регистрацию.
struct ApiDeviceRegistration {
    int used = -1;
    QSet<QString> devices;
    QSet<QString> files;
    bool valid = false;

    static ApiDeviceRegistration read(const QJsonObject &account)
    {
        ApiDeviceRegistration result;
        const auto entries = account.value(apiDefs::key::issuedConfigs);
        const auto count = account.value(apiDefs::key::activeDeviceCount);
        if (!entries.isArray() || entries.toArray().size() > 4096 || !count.isDouble() || count.toInt(-1) < 0) { return result; }
        result.used = count.toInt();
        for (const auto &value : entries.toArray()) {
            if (!value.isObject()) { return result; }
            const auto item = value.toObject();
            const auto source = item.value(apiDefs::key::sourceType).toString();
            if (source == QLatin1String("gateway_account")) {
                const QUuid uuid(item.value(apiDefs::key::installationUuid).toString());
                if (uuid.isNull()) { return result; }
                result.devices.insert(uuid.toString(QUuid::WithoutBraces));
            } else {
                result.files.insert(source + QLatin1Char('|') + item.value(apiDefs::key::serverCountryCode).toString()
                    + QLatin1Char('|') + item.value(apiDefs::key::id).toVariant().toString());
            }
        }
        result.valid = true;
        return result;
    }
    bool contains(const QString &installation) const
    {
        const QUuid uuid(installation);
        return valid && !uuid.isNull() && devices.contains(uuid.toString(QUuid::WithoutBraces));
    }
    bool sameSlots(const ApiDeviceRegistration &other) const
    {
        return valid && other.valid && used == other.used && devices == other.devices && files == other.files;
    }
};
}
