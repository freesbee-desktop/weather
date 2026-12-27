#include "controller.h"
#include "weather_store.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QLocale>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>
#include <cmath>

namespace weather {

namespace {

constexpr int kSearchDebounceMs = 260;
constexpr int kRequestTimeoutMs = 15000;
constexpr qint64 kCacheMaxAgeSec = 15 * 60;
constexpr qint64 kMaxGeocodingBytes = 128 * 1024;
constexpr qint64 kMaxForecastBytes = 512 * 1024;
constexpr int kMaxSearchQueryChars = 100;
constexpr int kMaxSavedCities = 50;

QNetworkRequest makeHardenedRequest(const QUrl &url, const QString &version)
{
    QNetworkRequest req(url);
    req.setTransferTimeout(kRequestTimeoutMs);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    req.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("freesbee-weather/%1").arg(version));
    return req;
}

// Stops a reply as soon as it announces or sends more than limit bytes:
// checking the size only once it finished would let Qt buffer all of it
// first. An oversized reply ends with OperationCanceledError and the
// "oversized" property set.
void limitReplySize(QNetworkReply *reply, qint64 limit)
{
    QObject::connect(reply, &QNetworkReply::downloadProgress, reply,
                     [reply, limit](qint64 received, qint64 total) {
        if ((received > limit || total > limit) && !reply->property("oversized").toBool()) {
            reply->setProperty("oversized", true);
            reply->abort();
        }
    });
}

bool isOversized(const QNetworkReply *reply)
{
    return reply->property("oversized").toBool();
}

QString cityLocationLine(const City &c)
{
    if (!c.region.isEmpty() && !c.country.isEmpty() && c.region != c.name)
        return QStringLiteral("%1, %2").arg(c.region, c.country);
    if (!c.country.isEmpty())
        return c.country;
    return c.region;
}

} // namespace

Controller::Controller(bool demoMode, bool startDark, QObject *parent)
    : QObject(parent)
    , m_demoMode(demoMode)
    , m_startDark(startDark)
{
    m_searchDebounce.setSingleShot(true);
    m_searchDebounce.setInterval(kSearchDebounceMs);
    connect(&m_searchDebounce, &QTimer::timeout, this, &Controller::runGeocodingSearch);

    // Keep local city clocks and "Updated X min ago" labels fresh.
    m_clockTimer.setInterval(60 * 1000);
    connect(&m_clockTimer, &QTimer::timeout, this, &Controller::rebuildViews);
    m_clockTimer.start();

    if (m_demoMode) {
        const qint64 now = QDateTime::currentSecsSinceEpoch();
        const DemoBundle demo = makeDemoData(now);
        m_cities = demo.cities;
        for (int i = 0; i < demo.cities.size() && i < demo.forecasts.size(); ++i)
            m_forecasts.insert(demo.cities.at(i).id, demo.forecasts.at(i));
        m_selectedIndex = m_cities.isEmpty() ? -1 : 0;
        rebuildViews();
        return;
    }

    const SavedState saved = WeatherStore::loadConfig();
    if (saved.hasUnitPreference) {
        m_useFahrenheit = saved.useFahrenheit;
    } else {
        m_useFahrenheit = (QLocale().measurementSystem() == QLocale::ImperialUSSystem);
    }

    m_cities = saved.cities;
    m_forecasts = WeatherStore::loadCache();

    if (!m_cities.isEmpty()) {
        m_selectedIndex = 0;
        for (int i = 0; i < m_cities.size(); ++i) {
            if (m_cities.at(i).id == saved.selectedCityId) {
                m_selectedIndex = i;
                break;
            }
        }
    }

    rebuildViews();
    for (const City &c : m_cities)
        fetchForecast(c, false);
}

QString Controller::appVersion() const
{
    return QCoreApplication::applicationVersion();
}

void Controller::setUseFahrenheit(bool value)
{
    if (m_useFahrenheit == value)
        return;
    m_useFahrenheit = value;
    emit useFahrenheitChanged();
    persistConfig();
    rebuildViews();
}

void Controller::selectCity(int index)
{
    if (index < 0 || index >= m_cities.size())
        return;
    if (m_selectedIndex != index) {
        m_selectedIndex = index;
        emit selectedIndexChanged();
        persistConfig();
        setError(QString());
        rebuildViews();
    }
    fetchForecast(m_cities.at(index), false);
}

void Controller::searchCities(const QString &query)
{
    m_pendingQuery = query.trimmed().left(kMaxSearchQueryChars);
    if (m_pendingQuery.size() < 2) {
        m_searchDebounce.stop();
        if (m_searchReply) {
            m_searchReply->abort();
            m_searchReply->deleteLater();
        }
        if (m_searching) {
            m_searching = false;
            emit searchingChanged();
        }
        if (!m_searchCities.isEmpty()) {
            m_searchCities.clear();
            m_searchResultsList.clear();
            emit searchResultsChanged();
        }
        return;
    }

    if (m_demoMode) {
        // Offline demo filter so searching stays responsive in demo mode.
        m_searchCities.clear();
        m_searchResultsList.clear();
        const QString q = m_pendingQuery.toLower();
        for (const City &c : m_cities) {
            if (c.name.toLower().contains(q) || c.country.toLower().contains(q)) {
                m_searchCities.append(c);
                m_searchResultsList.append(QVariantMap{
                    {QStringLiteral("name"), c.name},
                    {QStringLiteral("subtitle"), cityLocationLine(c)},
                });
            }
        }
        emit searchResultsChanged();
        return;
    }

    m_searchDebounce.start();
}

void Controller::clearSearch()
{
    m_pendingQuery.clear();
    m_searchDebounce.stop();
    if (m_searchReply) {
        m_searchReply->abort();
        m_searchReply->deleteLater();
    }
    if (m_searching) {
        m_searching = false;
        emit searchingChanged();
    }
    if (!m_searchCities.isEmpty() || !m_searchResultsList.isEmpty()) {
        m_searchCities.clear();
        m_searchResultsList.clear();
        emit searchResultsChanged();
    }
}

void Controller::runGeocodingSearch()
{
    if (m_pendingQuery.size() < 2)
        return;

    if (m_searchReply) {
        m_searchReply->abort();
        m_searchReply->deleteLater();
    }

    QUrl url(QStringLiteral("https://geocoding-api.open-meteo.com/v1/search"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("name"), m_pendingQuery);
    q.addQueryItem(QStringLiteral("count"), QStringLiteral("6"));
    const QString lang = QLocale().name().section(QLatin1Char('_'), 0, 0).toLower();
    q.addQueryItem(QStringLiteral("language"), lang.isEmpty() ? QStringLiteral("en") : lang);
    q.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
    url.setQuery(q);

    const QNetworkRequest req = makeHardenedRequest(url, appVersion());

    m_searching = true;
    emit searchingChanged();

    m_searchReply = m_network.get(req);
    limitReplySize(m_searchReply, kMaxGeocodingBytes);
    connect(m_searchReply, &QNetworkReply::finished, this, [this, reply = m_searchReply] {
        if (!reply)
            return;
        // Cancelled by a newer search, not stopped for its size.
        const bool aborted = reply->error() == QNetworkReply::OperationCanceledError
                          && !isOversized(reply);
        const QByteArray payload = reply->read(kMaxGeocodingBytes + 1);
        const bool withinLimit = !isOversized(reply) && payload.size() <= kMaxGeocodingBytes;
        const bool ok = (reply->error() == QNetworkReply::NoError) && withinLimit;
        reply->deleteLater();

        if (aborted)
            return;

        m_searching = false;
        emit searchingChanged();

        m_searchCities = ok ? parseGeocodingJson(payload) : QList<City>{};
        m_searchResultsList.clear();
        for (const City &c : m_searchCities) {
            m_searchResultsList.append(QVariantMap{
                {QStringLiteral("name"), c.name},
                {QStringLiteral("subtitle"), cityLocationLine(c)},
            });
        }
        emit searchResultsChanged();
    });
}

void Controller::addCityFromSearch(int index)
{
    if (index < 0 || index >= m_searchCities.size())
        return;

    const City picked = m_searchCities.at(index);
    clearSearch();

    for (int i = 0; i < m_cities.size(); ++i) {
        if (m_cities.at(i).id == picked.id) {
            selectCity(i);
            return;
        }
    }

    if (m_cities.size() >= kMaxSavedCities)
        return;

    m_cities.append(picked);
    m_selectedIndex = m_cities.size() - 1;
    emit selectedIndexChanged();
    persistConfig();
    setError(QString());
    rebuildViews();
    fetchForecast(picked, true);
}

void Controller::removeCity(int index)
{
    if (index < 0 || index >= m_cities.size())
        return;

    const QString id = m_cities.at(index).id;
    m_cities.removeAt(index);
    m_forecasts.remove(id);

    if (m_cities.isEmpty()) {
        m_selectedIndex = -1;
    } else if (m_selectedIndex >= m_cities.size()) {
        m_selectedIndex = m_cities.size() - 1;
    } else if (m_selectedIndex > index) {
        --m_selectedIndex;
    }

    emit selectedIndexChanged();
    persistConfig();
    persistCache();
    rebuildViews();
}

void Controller::refreshSelected()
{
    if (m_demoMode || m_selectedIndex < 0 || m_selectedIndex >= m_cities.size())
        return;
    setError(QString());
    fetchForecast(m_cities.at(m_selectedIndex), true);
}

void Controller::refreshAll()
{
    if (m_demoMode)
        return;
    setError(QString());
    for (const City &c : m_cities)
        fetchForecast(c, true);
}

void Controller::fetchForecast(const City &city, bool force)
{
    if (m_demoMode || !isValidCoordinates(city.latitude, city.longitude))
        return;

    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (!force && m_forecasts.contains(city.id)) {
        const CityForecast &cached = m_forecasts[city.id];
        if (cached.valid && (now - cached.fetchedAtUtc) < kCacheMaxAgeSec)
            return;
    }

    QUrl url(QStringLiteral("https://api.open-meteo.com/v1/forecast"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("latitude"), QString::number(city.latitude, 'f', 4));
    q.addQueryItem(QStringLiteral("longitude"), QString::number(city.longitude, 'f', 4));
    q.addQueryItem(QStringLiteral("timezone"), QStringLiteral("auto"));
    q.addQueryItem(QStringLiteral("forecast_days"), QStringLiteral("7"));
    q.addQueryItem(
        QStringLiteral("current"),
        QStringLiteral("temperature_2m,relative_humidity_2m,apparent_temperature,"
                       "is_day,weather_code,wind_speed_10m,wind_direction_10m,wind_gusts_10m"));
    q.addQueryItem(
        QStringLiteral("hourly"),
        QStringLiteral("temperature_2m,precipitation_probability,weather_code,is_day,dew_point_2m"));
    q.addQueryItem(
        QStringLiteral("daily"),
        QStringLiteral("weather_code,temperature_2m_max,temperature_2m_min,"
                       "sunrise,sunset,uv_index_max,precipitation_probability_max"));
    url.setQuery(q);

    const QNetworkRequest req = makeHardenedRequest(url, appVersion());

    const bool wasLoading = loading();
    ++m_inFlightForecasts;
    if (!wasLoading)
        emit loadingChanged();

    QNetworkReply *reply = m_network.get(req);
    limitReplySize(reply, kMaxForecastBytes);
    const QString cityId = city.id;
    connect(reply, &QNetworkReply::finished, this, [this, reply, cityId] {
        const QByteArray payload = reply->read(kMaxForecastBytes + 1);
        const bool oversized = isOversized(reply) || payload.size() > kMaxForecastBytes;
        const bool ok = (reply->error() == QNetworkReply::NoError) && !oversized;
        const QString errStr = oversized
            ? tr("Response exceeded size limit.")
            : reply->errorString();
        reply->deleteLater();

        m_inFlightForecasts = std::max(0, m_inFlightForecasts - 1);
        if (m_inFlightForecasts == 0)
            emit loadingChanged();

        if (!ok) {
            if (m_selectedIndex >= 0 && m_selectedIndex < m_cities.size() &&
                m_cities.at(m_selectedIndex).id == cityId) {
                setError(tr("Could not update forecast: %1").arg(errStr));
            }
            return;
        }

        const CityForecast parsed = parseForecastJson(payload, QDateTime::currentSecsSinceEpoch());
        if (!parsed.valid)
            return;

        m_forecasts.insert(cityId, parsed);
        persistCache();
        setError(QString());
        rebuildViews();
    });
}

void Controller::rebuildViews()
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();

    // Sidebar cards
    QVariantList cards;
    cards.reserve(m_cities.size());
    for (const City &c : m_cities) {
        QVariantMap card;
        card.insert(QStringLiteral("id"), c.id);
        card.insert(QStringLiteral("name"), c.name);
        card.insert(QStringLiteral("subtitle"), cityLocationLine(c));

        const auto it = m_forecasts.constFind(c.id);
        if (it != m_forecasts.constEnd() && it->valid) {
            const CityForecast &f = *it;
            const QList<DayForecast> days = upcomingDays(f, now);
            card.insert(QStringLiteral("hasData"), true);
            card.insert(QStringLiteral("localTime"), formatLocalTime(f.utcOffsetSeconds, now));
            card.insert(QStringLiteral("condition"), wmoDescription(f.weatherCode));
            card.insert(QStringLiteral("tempText"), formatTemp(f.tempC, m_useFahrenheit));
            card.insert(QStringLiteral("iconKey"), wmoIconKey(f.weatherCode, f.isDay));
            card.insert(QStringLiteral("isWarm"), wmoIsWarm(f.weatherCode, f.isDay));
            if (!days.isEmpty()) {
                card.insert(
                    QStringLiteral("highLowText"),
                    tr("H:%1  L:%2")
                        .arg(formatTemp(days.first().maxC, m_useFahrenheit),
                             formatTemp(days.first().minC, m_useFahrenheit)));
            } else {
                card.insert(QStringLiteral("highLowText"), QString());
            }
        } else {
            card.insert(QStringLiteral("hasData"), false);
            card.insert(QStringLiteral("localTime"), QString());
            card.insert(QStringLiteral("condition"), tr("Updating…"));
            card.insert(QStringLiteral("tempText"), QStringLiteral("--"));
            card.insert(QStringLiteral("highLowText"), QString());
            card.insert(QStringLiteral("iconKey"), QStringLiteral("cloud"));
            card.insert(QStringLiteral("isWarm"), false);
        }
        cards.append(std::move(card));
    }
    m_cityCards = std::move(cards);
    emit citiesChanged();

    // Selected city detail view
    QVariantMap detail;
    if (m_selectedIndex >= 0 && m_selectedIndex < m_cities.size()) {
        const City &c = m_cities.at(m_selectedIndex);
        detail.insert(QStringLiteral("cityName"), c.name);
        detail.insert(QStringLiteral("location"), cityLocationLine(c));

        const auto it = m_forecasts.constFind(c.id);
        if (it != m_forecasts.constEnd() && it->valid) {
            const CityForecast &f = *it;
            // Cut at the current hour and day now, not when the forecast came:
            // one from the cache may be hours old.
            const QList<HourForecast> hours = upcomingHours(f, now);
            const QList<DayForecast> days = upcomingDays(f, now);
            detail.insert(QStringLiteral("hasData"), true);
            detail.insert(QStringLiteral("updatedText"), formatUpdatedAgo(f.fetchedAtUtc, now));
            detail.insert(QStringLiteral("condition"), wmoDescription(f.weatherCode));
            detail.insert(QStringLiteral("tempText"), formatTemp(f.tempC, m_useFahrenheit));
            detail.insert(QStringLiteral("feelsLikeText"), formatTemp(f.feelsLikeC, m_useFahrenheit));
            detail.insert(QStringLiteral("iconKey"), wmoIconKey(f.weatherCode, f.isDay));
            detail.insert(QStringLiteral("isWarm"), wmoIsWarm(f.weatherCode, f.isDay));
            detail.insert(QStringLiteral("humidityText"), QStringLiteral("%1%").arg(f.humidity));
            detail.insert(QStringLiteral("dewPointText"),
                          tr("Dew point %1").arg(formatTemp(f.dewPointC, m_useFahrenheit)));
            detail.insert(QStringLiteral("windText"), formatWindSpeed(f.windSpeedKmh, m_useFahrenheit));
            detail.insert(QStringLiteral("windDetail"),
                          tr("%1 · Gusts %2")
                              .arg(compassDirection(f.windDirectionDeg),
                                   QString::number(static_cast<int>(std::llround(
                                       m_useFahrenheit ? f.windGustsKmh * 0.621371 : f.windGustsKmh)))));

            if (!days.isEmpty()) {
                const DayForecast &today = days.first();
                detail.insert(QStringLiteral("highText"), formatTemp(today.maxC, m_useFahrenheit));
                detail.insert(QStringLiteral("lowText"), formatTemp(today.minC, m_useFahrenheit));
                detail.insert(QStringLiteral("uvValue"), QString::number(static_cast<int>(std::llround(today.uvIndexMax))));
                detail.insert(QStringLiteral("uvLabel"), uvCategory(today.uvIndexMax));
                detail.insert(QStringLiteral("sunrise"), today.sunrise);
                detail.insert(QStringLiteral("sunset"), tr("Sunset %1").arg(today.sunset));
            }

            // Hourly items
            QVariantList hourlyList;
            hourlyList.reserve(hours.size());
            for (int i = 0; i < hours.size(); ++i) {
                const HourForecast &h = hours.at(i);
                hourlyList.append(QVariantMap{
                    {QStringLiteral("timeLabel"), h.timeLabel},
                    {QStringLiteral("tempText"), formatTemp(h.tempC, m_useFahrenheit)},
                    {QStringLiteral("precipText"), h.precipProb >= 10 ? QStringLiteral("%1%").arg(h.precipProb) : QString()},
                    {QStringLiteral("iconKey"), wmoIconKey(h.weatherCode, h.isDay)},
                    {QStringLiteral("isWarm"), wmoIsWarm(h.weatherCode, h.isDay)},
                    {QStringLiteral("isNow"), i == 0},
                });
            }
            detail.insert(QStringLiteral("hourly"), hourlyList);

            // Daily items with relative min/max range bars
            double weekMin = 1e9;
            double weekMax = -1e9;
            for (const DayForecast &d : days) {
                weekMin = std::min(weekMin, d.minC);
                weekMax = std::max(weekMax, d.maxC);
            }
            const double span = std::max(1.0, weekMax - weekMin);

            QVariantList dailyList;
            dailyList.reserve(days.size());
            for (int i = 0; i < days.size(); ++i) {
                const DayForecast &d = days.at(i);
                dailyList.append(QVariantMap{
                    {QStringLiteral("dayLabel"), d.dayLabel},
                    {QStringLiteral("lowText"), formatTemp(d.minC, m_useFahrenheit)},
                    {QStringLiteral("highText"), formatTemp(d.maxC, m_useFahrenheit)},
                    {QStringLiteral("precipText"), d.precipProb >= 10 ? QStringLiteral("%1%").arg(d.precipProb) : QString()},
                    {QStringLiteral("iconKey"), wmoIconKey(d.weatherCode, true)},
                    {QStringLiteral("isWarm"), wmoIsWarm(d.weatherCode, true)},
                    {QStringLiteral("loFrac"), (d.minC - weekMin) / span},
                    {QStringLiteral("hiFrac"), (d.maxC - weekMin) / span},
                    {QStringLiteral("isToday"), i == 0},
                });
            }
            detail.insert(QStringLiteral("daily"), dailyList);
        } else {
            detail.insert(QStringLiteral("hasData"), false);
        }
    }

    m_selectedWeather = std::move(detail);
    emit selectedWeatherChanged();
}

void Controller::persistConfig()
{
    if (m_demoMode)
        return;
    SavedState state;
    state.cities = m_cities;
    state.useFahrenheit = m_useFahrenheit;
    state.hasUnitPreference = true;
    if (m_selectedIndex >= 0 && m_selectedIndex < m_cities.size())
        state.selectedCityId = m_cities.at(m_selectedIndex).id;
    WeatherStore::saveConfig(state);
}

void Controller::persistCache()
{
    if (m_demoMode)
        return;
    WeatherStore::saveCache(m_forecasts);
}

bool Controller::openUrl(const QString &urlString)
{
    const QUrl url(urlString);
    if (!url.isValid() || url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0
        || url.host().isEmpty()) {
        return false;
    }
    return QDesktopServices::openUrl(url);
}

void Controller::setError(const QString &message)
{
    if (m_errorMessage == message)
        return;
    m_errorMessage = message;
    emit errorMessageChanged();
}

} // namespace weather
