#pragma once

#include "weather_data.h"

#include <QHash>
#include <QList>
#include <QString>

namespace weather {

struct SavedState {
    QList<City> cities;
    QString selectedCityId;
    bool hasUnitPreference = false;
    bool useFahrenheit = false;
};

class WeatherStore {
public:
    static SavedState loadConfig();
    static void saveConfig(const SavedState &state);

    static QHash<QString, CityForecast> loadCache();
    static void saveCache(const QHash<QString, CityForecast> &cache);
};

} // namespace weather
