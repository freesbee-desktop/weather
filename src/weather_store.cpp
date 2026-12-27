#include "weather_store.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace weather {

namespace {

constexpr qint64 kMaxStoreFileBytes = 1024 * 1024; // 1 MiB
constexpr int kMaxSavedCities = 50;

QString ensurePrivateDir(const QString &dir)
{
    if (!dir.isEmpty()) {
        QDir().mkpath(dir);
        QFile::setPermissions(dir,
            QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }
    return dir;
}

QString configFilePath()
{
    const QString dir = ensurePrivateDir(
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
    return QDir(dir).filePath(QStringLiteral("weather.json"));
}

QString cacheFilePath()
{
    const QString dir = ensurePrivateDir(
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation));
    return QDir(dir).filePath(QStringLiteral("forecast_cache.json"));
}

QByteArray readBoundedFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QByteArray data = file.read(kMaxStoreFileBytes + 1);
    if (data.size() > kMaxStoreFileBytes)
        return {};
    return data;
}

bool writeJsonAtomic(const QString &path, const QJsonObject &obj)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    if (!file.commit())
        return false;
    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return true;
}

} // namespace

SavedState WeatherStore::loadConfig()
{
    SavedState state;
    const QByteArray raw = readBoundedFile(configFilePath());
    if (raw.isEmpty())
        return state;

    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (!doc.isObject())
        return state;

    const QJsonObject root = doc.object();
    state.selectedCityId = root.value(QStringLiteral("selectedCityId")).toString();
    if (root.contains(QStringLiteral("useFahrenheit"))) {
        state.hasUnitPreference = true;
        state.useFahrenheit = root.value(QStringLiteral("useFahrenheit")).toBool(false);
    }

    for (const QJsonValue &val : root.value(QStringLiteral("cities")).toArray()) {
        if (state.cities.size() >= kMaxSavedCities)
            break;
        City c = City::fromJson(val.toObject());
        if (!c.id.isEmpty() && !c.name.isEmpty() && isValidCoordinates(c.latitude, c.longitude))
            state.cities.append(std::move(c));
    }

    return state;
}

void WeatherStore::saveConfig(const SavedState &state)
{
    QJsonArray citiesArr;
    for (const City &c : state.cities)
        citiesArr.append(c.toJson());

    QJsonObject root{
        {QStringLiteral("selectedCityId"), state.selectedCityId},
        {QStringLiteral("useFahrenheit"), state.useFahrenheit},
        {QStringLiteral("cities"), citiesArr},
    };
    writeJsonAtomic(configFilePath(), root);
}

QHash<QString, CityForecast> WeatherStore::loadCache()
{
    QHash<QString, CityForecast> cache;
    const QByteArray raw = readBoundedFile(cacheFilePath());
    if (raw.isEmpty())
        return cache;

    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (!doc.isObject())
        return cache;

    const QJsonObject root = doc.object();
    for (auto it = root.constBegin(); it != root.constEnd(); ++it) {
        if (cache.size() >= kMaxSavedCities)
            break;
        CityForecast f = CityForecast::fromJson(it.value().toObject());
        if (f.valid)
            cache.insert(it.key(), std::move(f));
    }
    return cache;
}

void WeatherStore::saveCache(const QHash<QString, CityForecast> &cache)
{
    QJsonObject root;
    for (auto it = cache.constBegin(); it != cache.constEnd(); ++it) {
        if (it.value().valid)
            root.insert(it.key(), it.value().toJson());
    }
    writeJsonAtomic(cacheFilePath(), root);
}

} // namespace weather
