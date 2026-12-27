#include "weather_data.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QTimeZone>

#include <algorithm>
#include <cmath>
#include <limits>

namespace weather {

namespace {

QString extractHHMM(const QString &isoDateTime)
{
    const qsizetype tPos = isoDateTime.indexOf(QLatin1Char('T'));
    if (tPos < 0 || tPos + 6 > isoDateTime.size())
        return {};
    return isoDateTime.mid(tPos + 1, 5);
}

QString shortDayName(const QDate &date, int index)
{
    if (index == 0)
        return QCoreApplication::translate("WeatherData", "Today");
    QString name = QLocale().dayName(date.dayOfWeek(), QLocale::ShortFormat);
    if (name.endsWith(QLatin1Char('.')))
        name.chop(1);
    if (!name.isEmpty())
        name[0] = name[0].toUpper();
    return name;
}

} // namespace

// ---------------------------------------------------------------- Serialization

QJsonObject City::toJson() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), name},
        {QStringLiteral("region"), region},
        {QStringLiteral("country"), country},
        {QStringLiteral("latitude"), latitude},
        {QStringLiteral("longitude"), longitude},
        {QStringLiteral("timezone"), timezone},
    };
}

City City::fromJson(const QJsonObject &obj)
{
    City c;
    c.id = obj.value(QStringLiteral("id")).toString();
    c.name = obj.value(QStringLiteral("name")).toString();
    c.region = obj.value(QStringLiteral("region")).toString();
    c.country = obj.value(QStringLiteral("country")).toString();
    c.latitude = obj.value(QStringLiteral("latitude")).toDouble();
    c.longitude = obj.value(QStringLiteral("longitude")).toDouble();
    c.timezone = obj.value(QStringLiteral("timezone")).toString();
    return c;
}

QJsonObject HourForecast::toJson() const
{
    return {
        {QStringLiteral("timeLabel"), timeLabel},
        {QStringLiteral("tempC"), tempC},
        {QStringLiteral("precipProb"), precipProb},
        {QStringLiteral("weatherCode"), weatherCode},
        {QStringLiteral("isDay"), isDay},
    };
}

HourForecast HourForecast::fromJson(const QJsonObject &obj)
{
    HourForecast h;
    h.timeLabel = obj.value(QStringLiteral("timeLabel")).toString();
    h.tempC = obj.value(QStringLiteral("tempC")).toDouble();
    h.precipProb = obj.value(QStringLiteral("precipProb")).toInt();
    h.weatherCode = obj.value(QStringLiteral("weatherCode")).toInt();
    h.isDay = obj.value(QStringLiteral("isDay")).toBool(true);
    return h;
}

QJsonObject DayForecast::toJson() const
{
    return {
        {QStringLiteral("dayLabel"), dayLabel},
        {QStringLiteral("dateIso"), dateIso},
        {QStringLiteral("minC"), minC},
        {QStringLiteral("maxC"), maxC},
        {QStringLiteral("precipProb"), precipProb},
        {QStringLiteral("weatherCode"), weatherCode},
        {QStringLiteral("sunrise"), sunrise},
        {QStringLiteral("sunset"), sunset},
        {QStringLiteral("uvIndexMax"), uvIndexMax},
    };
}

DayForecast DayForecast::fromJson(const QJsonObject &obj)
{
    DayForecast d;
    d.dayLabel = obj.value(QStringLiteral("dayLabel")).toString();
    d.dateIso = obj.value(QStringLiteral("dateIso")).toString();
    d.minC = obj.value(QStringLiteral("minC")).toDouble();
    d.maxC = obj.value(QStringLiteral("maxC")).toDouble();
    d.precipProb = obj.value(QStringLiteral("precipProb")).toInt();
    d.weatherCode = obj.value(QStringLiteral("weatherCode")).toInt();
    d.sunrise = obj.value(QStringLiteral("sunrise")).toString();
    d.sunset = obj.value(QStringLiteral("sunset")).toString();
    d.uvIndexMax = obj.value(QStringLiteral("uvIndexMax")).toDouble();
    return d;
}

QJsonObject CityForecast::toJson() const
{
    QJsonArray hArr;
    for (const auto &h : hourly)
        hArr.append(h.toJson());
    QJsonArray dArr;
    for (const auto &d : daily)
        dArr.append(d.toJson());

    return {
        {QStringLiteral("valid"), valid},
        {QStringLiteral("fetchedAtUtc"), fetchedAtUtc},
        {QStringLiteral("utcOffsetSeconds"), utcOffsetSeconds},
        {QStringLiteral("tempC"), tempC},
        {QStringLiteral("feelsLikeC"), feelsLikeC},
        {QStringLiteral("humidity"), humidity},
        {QStringLiteral("dewPointC"), dewPointC},
        {QStringLiteral("windSpeedKmh"), windSpeedKmh},
        {QStringLiteral("windGustsKmh"), windGustsKmh},
        {QStringLiteral("windDirectionDeg"), windDirectionDeg},
        {QStringLiteral("weatherCode"), weatherCode},
        {QStringLiteral("isDay"), isDay},
        {QStringLiteral("hourly"), hArr},
        {QStringLiteral("daily"), dArr},
    };
}

CityForecast CityForecast::fromJson(const QJsonObject &obj)
{
    CityForecast f;
    f.valid = obj.value(QStringLiteral("valid")).toBool(false);
    f.fetchedAtUtc = obj.value(QStringLiteral("fetchedAtUtc")).toInteger();
    f.utcOffsetSeconds = obj.value(QStringLiteral("utcOffsetSeconds")).toInt();
    f.tempC = obj.value(QStringLiteral("tempC")).toDouble();
    f.feelsLikeC = obj.value(QStringLiteral("feelsLikeC")).toDouble();
    f.humidity = obj.value(QStringLiteral("humidity")).toInt();
    f.dewPointC = obj.value(QStringLiteral("dewPointC")).toDouble();
    f.windSpeedKmh = obj.value(QStringLiteral("windSpeedKmh")).toDouble();
    f.windGustsKmh = obj.value(QStringLiteral("windGustsKmh")).toDouble();
    f.windDirectionDeg = obj.value(QStringLiteral("windDirectionDeg")).toInt();
    f.weatherCode = obj.value(QStringLiteral("weatherCode")).toInt();
    f.isDay = obj.value(QStringLiteral("isDay")).toBool(true);

    for (const auto &v : obj.value(QStringLiteral("hourly")).toArray())
        f.hourly.append(HourForecast::fromJson(v.toObject()));
    for (const auto &v : obj.value(QStringLiteral("daily")).toArray())
        f.daily.append(DayForecast::fromJson(v.toObject()));
    return f;
}

bool isValidCoordinates(double latitude, double longitude)
{
    return std::isfinite(latitude) && std::isfinite(longitude)
        && latitude >= -90.0 && latitude <= 90.0
        && longitude >= -180.0 && longitude <= 180.0;
}

// ---------------------------------------------------------------- Open-Meteo Parsers

QList<City> parseGeocodingJson(const QByteArray &json)
{
    QList<City> out;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject())
        return out;

    const QJsonArray results = doc.object().value(QStringLiteral("results")).toArray();
    out.reserve(results.size());

    for (const QJsonValue &val : results) {
        const QJsonObject obj = val.toObject();
        const QString name = obj.value(QStringLiteral("name")).toString().trimmed();
        if (name.isEmpty())
            continue;

        const double lat = obj.value(QStringLiteral("latitude")).toDouble(std::numeric_limits<double>::quiet_NaN());
        const double lon = obj.value(QStringLiteral("longitude")).toDouble(std::numeric_limits<double>::quiet_NaN());
        if (!isValidCoordinates(lat, lon))
            continue;

        City c;
        const qint64 numericId = obj.value(QStringLiteral("id")).toInteger();
        c.latitude = lat;
        c.longitude = lon;
        c.id = numericId > 0
            ? QString::number(numericId)
            : QStringLiteral("%1,%2").arg(c.latitude, 0, 'f', 4).arg(c.longitude, 0, 'f', 4);
        c.name = name;
        c.region = obj.value(QStringLiteral("admin1")).toString().trimmed();
        c.country = obj.value(QStringLiteral("country")).toString().trimmed();
        c.timezone = obj.value(QStringLiteral("timezone")).toString().trimmed();
        out.append(std::move(c));
    }

    return out;
}

CityForecast parseForecastJson(const QByteArray &json, qint64 nowEpochSec)
{
    CityForecast f;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject())
        return f;

    const QJsonObject root = doc.object();
    const QJsonObject cur = root.value(QStringLiteral("current")).toObject();
    if (cur.isEmpty())
        return f;

    f.valid = true;
    f.fetchedAtUtc = nowEpochSec;
    f.utcOffsetSeconds = root.value(QStringLiteral("utc_offset_seconds")).toInt();

    f.tempC = cur.value(QStringLiteral("temperature_2m")).toDouble();
    f.feelsLikeC = cur.value(QStringLiteral("apparent_temperature")).toDouble(f.tempC);
    f.humidity = qRound(cur.value(QStringLiteral("relative_humidity_2m")).toDouble());
    f.windSpeedKmh = cur.value(QStringLiteral("wind_speed_10m")).toDouble();
    f.windGustsKmh = cur.value(QStringLiteral("wind_gusts_10m")).toDouble(f.windSpeedKmh);
    f.windDirectionDeg = qRound(cur.value(QStringLiteral("wind_direction_10m")).toDouble());
    f.weatherCode = cur.value(QStringLiteral("weather_code")).toInt();
    f.isDay = cur.value(QStringLiteral("is_day")).toInt(1) != 0;

    // Hourly forecast: slice 24 hours starting from the current local hour.
    const QJsonObject hourly = root.value(QStringLiteral("hourly")).toObject();
    const QJsonArray hTimes = hourly.value(QStringLiteral("time")).toArray();
    const QJsonArray hTemps = hourly.value(QStringLiteral("temperature_2m")).toArray();
    const QJsonArray hPops = hourly.value(QStringLiteral("precipitation_probability")).toArray();
    const QJsonArray hCodes = hourly.value(QStringLiteral("weather_code")).toArray();
    const QJsonArray hIsDay = hourly.value(QStringLiteral("is_day")).toArray();
    const QJsonArray hDew = hourly.value(QStringLiteral("dew_point_2m")).toArray();

    const QString curTimeIso = cur.value(QStringLiteral("time")).toString();
    const QString curHourPrefix = curTimeIso.left(13); // "YYYY-MM-DDTHH"

    qsizetype startIdx = 0;
    if (!curHourPrefix.isEmpty()) {
        for (qsizetype i = 0; i < hTimes.size(); ++i) {
            if (hTimes.at(i).toString().left(13) >= curHourPrefix) {
                startIdx = i;
                break;
            }
        }
    }

    if (startIdx < hDew.size())
        f.dewPointC = hDew.at(startIdx).toDouble();

    const qsizetype hourCount = std::min<qsizetype>(24, hTimes.size() - startIdx);
    f.hourly.reserve(hourCount);
    for (qsizetype i = 0; i < hourCount; ++i) {
        const qsizetype idx = startIdx + i;
        HourForecast h;
        h.timeLabel = (i == 0) ? QCoreApplication::translate("WeatherData", "Now")
                               : extractHHMM(hTimes.at(idx).toString());
        h.tempC = (idx < hTemps.size()) ? hTemps.at(idx).toDouble() : f.tempC;
        h.precipProb = (idx < hPops.size()) ? qRound(hPops.at(idx).toDouble()) : 0;
        h.weatherCode = (idx < hCodes.size()) ? hCodes.at(idx).toInt() : f.weatherCode;
        h.isDay = (idx < hIsDay.size()) ? (hIsDay.at(idx).toInt(1) != 0) : true;
        f.hourly.append(std::move(h));
    }

    // Daily forecast (up to 7 days).
    const QJsonObject daily = root.value(QStringLiteral("daily")).toObject();
    const QJsonArray dTimes = daily.value(QStringLiteral("time")).toArray();
    const QJsonArray dCodes = daily.value(QStringLiteral("weather_code")).toArray();
    const QJsonArray dMax = daily.value(QStringLiteral("temperature_2m_max")).toArray();
    const QJsonArray dMin = daily.value(QStringLiteral("temperature_2m_min")).toArray();
    const QJsonArray dSunrise = daily.value(QStringLiteral("sunrise")).toArray();
    const QJsonArray dSunset = daily.value(QStringLiteral("sunset")).toArray();
    const QJsonArray dUv = daily.value(QStringLiteral("uv_index_max")).toArray();
    const QJsonArray dPop = daily.value(QStringLiteral("precipitation_probability_max")).toArray();

    const qsizetype dayCount = std::min<qsizetype>(7, dTimes.size());
    f.daily.reserve(dayCount);
    for (qsizetype i = 0; i < dayCount; ++i) {
        DayForecast d;
        d.dateIso = dTimes.at(i).toString();
        const QDate date = QDate::fromString(d.dateIso, Qt::ISODate);
        d.dayLabel = date.isValid() ? shortDayName(date, static_cast<int>(i)) : d.dateIso;
        d.weatherCode = (i < dCodes.size()) ? dCodes.at(i).toInt() : 0;
        d.maxC = (i < dMax.size()) ? dMax.at(i).toDouble() : f.tempC;
        d.minC = (i < dMin.size()) ? dMin.at(i).toDouble() : f.tempC;
        d.sunrise = (i < dSunrise.size()) ? extractHHMM(dSunrise.at(i).toString()) : QString();
        d.sunset = (i < dSunset.size()) ? extractHHMM(dSunset.at(i).toString()) : QString();
        d.uvIndexMax = (i < dUv.size()) ? dUv.at(i).toDouble() : 0.0;
        d.precipProb = (i < dPop.size()) ? qRound(dPop.at(i).toDouble()) : 0;
        f.daily.append(std::move(d));
    }

    return f;
}

// ---------------------------------------------------------------- WMO & Formatting

QString wmoDescription(int code)
{
    switch (code) {
    case 0:  return QCoreApplication::translate("WeatherData", "Clear sky");
    case 1:  return QCoreApplication::translate("WeatherData", "Mainly clear");
    case 2:  return QCoreApplication::translate("WeatherData", "Partly cloudy");
    case 3:  return QCoreApplication::translate("WeatherData", "Overcast");
    case 45:
    case 48: return QCoreApplication::translate("WeatherData", "Fog");
    case 51: return QCoreApplication::translate("WeatherData", "Light drizzle");
    case 53: return QCoreApplication::translate("WeatherData", "Drizzle");
    case 55: return QCoreApplication::translate("WeatherData", "Heavy drizzle");
    case 56:
    case 57: return QCoreApplication::translate("WeatherData", "Freezing drizzle");
    case 61: return QCoreApplication::translate("WeatherData", "Light rain");
    case 63: return QCoreApplication::translate("WeatherData", "Rain");
    case 65: return QCoreApplication::translate("WeatherData", "Heavy rain");
    case 66:
    case 67: return QCoreApplication::translate("WeatherData", "Freezing rain");
    case 71: return QCoreApplication::translate("WeatherData", "Light snow");
    case 73: return QCoreApplication::translate("WeatherData", "Snow");
    case 75: return QCoreApplication::translate("WeatherData", "Heavy snow");
    case 77: return QCoreApplication::translate("WeatherData", "Snow grains");
    case 80: return QCoreApplication::translate("WeatherData", "Light showers");
    case 81: return QCoreApplication::translate("WeatherData", "Rain showers");
    case 82: return QCoreApplication::translate("WeatherData", "Heavy showers");
    case 85:
    case 86: return QCoreApplication::translate("WeatherData", "Snow showers");
    case 95: return QCoreApplication::translate("WeatherData", "Thunderstorm");
    case 96:
    case 99: return QCoreApplication::translate("WeatherData", "Thunderstorm with hail");
    default: return QCoreApplication::translate("WeatherData", "Cloudy");
    }
}

QString wmoIconKey(int code, bool isDay)
{
    if (code == 0 || code == 1)
        return isDay ? QStringLiteral("sun") : QStringLiteral("moonStars");
    if (code == 2)
        return isDay ? QStringLiteral("cloudSun") : QStringLiteral("cloudMoon");
    if (code == 3)
        return QStringLiteral("cloud");
    if (code == 45 || code == 48)
        return QStringLiteral("cloudFog");
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82))
        return QStringLiteral("cloudRain");
    if ((code >= 71 && code <= 77) || code == 85 || code == 86)
        return QStringLiteral("cloudSnow");
    if (code >= 95)
        return QStringLiteral("cloudLightning");
    return QStringLiteral("cloud");
}

bool wmoIsWarm(int code, bool isDay)
{
    return isDay && (code == 0 || code == 1 || code == 2);
}

QString compassDirection(int degrees)
{
    static const char *kDirs[] = {
        QT_TRANSLATE_NOOP("WeatherData", "N"),
        QT_TRANSLATE_NOOP("WeatherData", "NE"),
        QT_TRANSLATE_NOOP("WeatherData", "E"),
        QT_TRANSLATE_NOOP("WeatherData", "SE"),
        QT_TRANSLATE_NOOP("WeatherData", "S"),
        QT_TRANSLATE_NOOP("WeatherData", "SW"),
        QT_TRANSLATE_NOOP("WeatherData", "W"),
        QT_TRANSLATE_NOOP("WeatherData", "NW"),
    };
    const int norm = ((degrees % 360) + 360) % 360;
    const int idx = ((norm + 22) / 45) % 8;
    return QCoreApplication::translate("WeatherData", kDirs[idx]);
}

QString uvCategory(double uvIndex)
{
    if (uvIndex < 3.0)  return QCoreApplication::translate("WeatherData", "Low");
    if (uvIndex < 6.0)  return QCoreApplication::translate("WeatherData", "Moderate");
    if (uvIndex < 8.0)  return QCoreApplication::translate("WeatherData", "High");
    if (uvIndex < 11.0) return QCoreApplication::translate("WeatherData", "Very High");
    return QCoreApplication::translate("WeatherData", "Extreme");
}

int toDisplayTemp(double tempC, bool fahrenheit)
{
    const double v = fahrenheit ? (tempC * 9.0 / 5.0 + 32.0) : tempC;
    return static_cast<int>(std::llround(v));
}

QString formatTemp(double tempC, bool fahrenheit)
{
    return QStringLiteral("%1°").arg(toDisplayTemp(tempC, fahrenheit));
}

QString formatWindSpeed(double kmh, bool imperial)
{
    if (imperial) {
        const int mph = static_cast<int>(std::llround(kmh * 0.621371));
        return QStringLiteral("%1 mph").arg(mph);
    }
    const int k = static_cast<int>(std::llround(kmh));
    return QStringLiteral("%1 km/h").arg(k);
}

QString formatUpdatedAgo(qint64 fetchedAtUtc, qint64 nowEpochSec)
{
    if (fetchedAtUtc <= 0)
        return {};
    const qint64 diff = std::max<qint64>(0, nowEpochSec - fetchedAtUtc);
    if (diff < 60)
        return QCoreApplication::translate("WeatherData", "Updated just now");
    const qint64 mins = diff / 60;
    if (mins < 60)
        return QCoreApplication::translate("WeatherData", "Updated %1 min ago").arg(mins);
    const qint64 hrs = mins / 60;
    return (hrs == 1)
        ? QCoreApplication::translate("WeatherData", "Updated 1 hr ago")
        : QCoreApplication::translate("WeatherData", "Updated %1 hrs ago").arg(hrs);
}

QString formatLocalTime(int utcOffsetSeconds, qint64 nowEpochSec)
{
    const QDateTime dt = QDateTime::fromSecsSinceEpoch(
        nowEpochSec, QTimeZone::fromSecondsAheadOfUtc(utcOffsetSeconds));
    return dt.toString(QStringLiteral("HH:mm"));
}

// ---------------------------------------------------------------- Demo Fixture

DemoBundle makeDemoData(qint64 nowEpochSec)
{
    DemoBundle b;

    const qint64 updated = nowEpochSec - 120; // "Updated 2 min ago"

    // 1. São Paulo
    City sp{QStringLiteral("3448439"), QStringLiteral("São Paulo"), QStringLiteral("São Paulo"),
            QStringLiteral("Brazil"), -23.5505, -46.6333, QStringLiteral("America/Sao_Paulo")};
    CityForecast spF;
    spF.valid = true;
    spF.fetchedAtUtc = updated;
    spF.utcOffsetSeconds = -3 * 3600;
    spF.tempC = 26.0;
    spF.feelsLikeC = 28.0;
    spF.humidity = 62;
    spF.dewPointC = 18.0;
    spF.windSpeedKmh = 14.0;
    spF.windGustsKmh = 22.0;
    spF.windDirectionDeg = 135;
    spF.weatherCode = 2;
    spF.isDay = true;
    spF.hourly = {
        {QStringLiteral("Now"),   26,  0, 2, true},
        {QStringLiteral("15:00"), 28, 10, 2, true},
        {QStringLiteral("16:00"), 29,  0, 0, true},
        {QStringLiteral("17:00"), 27, 20, 2, true},
        {QStringLiteral("18:00"), 24, 60, 61, true},
        {QStringLiteral("19:00"), 22, 45, 61, false},
        {QStringLiteral("20:00"), 21,  0, 0, false},
        {QStringLiteral("21:00"), 20,  0, 0, false},
        {QStringLiteral("22:00"), 20,  0, 2, false},
        {QStringLiteral("23:00"), 19,  0, 2, false},
    };
    spF.daily = {
        {QStringLiteral("Today"), QStringLiteral("2026-12-26"), 19, 29, 20,  2, QStringLiteral("05:24"), QStringLiteral("18:55"), 6.4},
        {QStringLiteral("Sun"),   QStringLiteral("2026-12-27"), 18, 25, 70, 61, QStringLiteral("05:25"), QStringLiteral("18:56"), 5.1},
        {QStringLiteral("Mon"),   QStringLiteral("2026-12-28"), 17, 23, 80, 95, QStringLiteral("05:25"), QStringLiteral("18:56"), 4.2},
        {QStringLiteral("Tue"),   QStringLiteral("2026-12-29"), 16, 24, 15,  3, QStringLiteral("05:26"), QStringLiteral("18:56"), 5.8},
        {QStringLiteral("Wed"),   QStringLiteral("2026-12-30"), 17, 27,  0,  0, QStringLiteral("05:27"), QStringLiteral("18:57"), 8.1},
        {QStringLiteral("Thu"),   QStringLiteral("2026-12-31"), 18, 30,  0,  0, QStringLiteral("05:27"), QStringLiteral("18:57"), 9.0},
        {QStringLiteral("Fri"),   QStringLiteral("2027-01-01"), 19, 28, 10,  2, QStringLiteral("05:28"), QStringLiteral("18:57"), 7.5},
    };

    // 2. Lisbon
    City lis{QStringLiteral("2267057"), QStringLiteral("Lisbon"), QStringLiteral("Lisbon"),
             QStringLiteral("Portugal"), 38.7223, -9.1393, QStringLiteral("Europe/Lisbon")};
    CityForecast lisF;
    lisF.valid = true;
    lisF.fetchedAtUtc = updated;
    lisF.utcOffsetSeconds = 0;
    lisF.tempC = 17.0;
    lisF.feelsLikeC = 16.0;
    lisF.humidity = 58;
    lisF.dewPointC = 9.0;
    lisF.windSpeedKmh = 18.0;
    lisF.windGustsKmh = 27.0;
    lisF.windDirectionDeg = 315;
    lisF.weatherCode = 0;
    lisF.isDay = true;
    lisF.hourly = {
        {QStringLiteral("Now"),   17, 0, 0, true},
        {QStringLiteral("18:00"), 16, 0, 0, false},
        {QStringLiteral("19:00"), 15, 0, 0, false},
        {QStringLiteral("20:00"), 14, 0, 2, false},
        {QStringLiteral("21:00"), 14, 0, 2, false},
        {QStringLiteral("22:00"), 13, 0, 0, false},
        {QStringLiteral("23:00"), 13, 0, 0, false},
        {QStringLiteral("00:00"), 12, 0, 0, false},
    };
    lisF.daily = {
        {QStringLiteral("Today"), QStringLiteral("2026-12-26"), 12, 19,  0,  0, QStringLiteral("07:53"), QStringLiteral("17:21"), 2.4},
        {QStringLiteral("Sun"),   QStringLiteral("2026-12-27"), 11, 18, 10,  2, QStringLiteral("07:53"), QStringLiteral("17:22"), 2.2},
        {QStringLiteral("Mon"),   QStringLiteral("2026-12-28"), 12, 17, 40, 61, QStringLiteral("07:53"), QStringLiteral("17:23"), 1.8},
        {QStringLiteral("Tue"),   QStringLiteral("2026-12-29"), 10, 16, 20,  2, QStringLiteral("07:54"), QStringLiteral("17:23"), 2.1},
        {QStringLiteral("Wed"),   QStringLiteral("2026-12-30"), 11, 18,  0,  0, QStringLiteral("07:54"), QStringLiteral("17:24"), 2.5},
        {QStringLiteral("Thu"),   QStringLiteral("2026-12-31"), 12, 19,  0,  0, QStringLiteral("07:54"), QStringLiteral("17:25"), 2.6},
        {QStringLiteral("Fri"),   QStringLiteral("2027-01-01"), 12, 18, 15,  2, QStringLiteral("07:54"), QStringLiteral("17:26"), 2.3},
    };

    // 3. Tokyo
    City tok{QStringLiteral("1850147"), QStringLiteral("Tokyo"), QStringLiteral("Tokyo"),
             QStringLiteral("Japan"), 35.6762, 139.6503, QStringLiteral("Asia/Tokyo")};
    CityForecast tokF;
    tokF.valid = true;
    tokF.fetchedAtUtc = updated;
    tokF.utcOffsetSeconds = 9 * 3600;
    tokF.tempC = 11.0;
    tokF.feelsLikeC = 9.0;
    tokF.humidity = 78;
    tokF.dewPointC = 7.0;
    tokF.windSpeedKmh = 11.0;
    tokF.windGustsKmh = 19.0;
    tokF.windDirectionDeg = 45;
    tokF.weatherCode = 61;
    tokF.isDay = false;
    tokF.hourly = {
        {QStringLiteral("Now"),   11, 65, 61, false},
        {QStringLiteral("03:00"), 10, 50, 61, false},
        {QStringLiteral("04:00"), 10, 30,  3, false},
        {QStringLiteral("05:00"),  9, 15,  3, false},
        {QStringLiteral("06:00"),  9, 10,  2, false},
        {QStringLiteral("07:00"), 10,  0,  2, true},
        {QStringLiteral("08:00"), 11,  0,  0, true},
        {QStringLiteral("09:00"), 12,  0,  0, true},
    };
    tokF.daily = {
        {QStringLiteral("Today"), QStringLiteral("2026-12-27"),  8, 13, 65, 61, QStringLiteral("06:49"), QStringLiteral("16:35"), 2.1},
        {QStringLiteral("Mon"),   QStringLiteral("2026-12-28"),  5, 12,  0,  0, QStringLiteral("06:49"), QStringLiteral("16:36"), 2.8},
        {QStringLiteral("Tue"),   QStringLiteral("2026-12-29"),  4, 11,  0,  0, QStringLiteral("06:50"), QStringLiteral("16:36"), 2.9},
        {QStringLiteral("Wed"),   QStringLiteral("2026-12-30"),  6, 13, 10,  2, QStringLiteral("06:50"), QStringLiteral("16:37"), 2.6},
        {QStringLiteral("Thu"),   QStringLiteral("2026-12-31"),  5, 11, 25,  3, QStringLiteral("06:50"), QStringLiteral("16:38"), 2.2},
        {QStringLiteral("Fri"),   QStringLiteral("2027-01-01"),  3, 10,  0,  0, QStringLiteral("06:51"), QStringLiteral("16:39"), 3.0},
        {QStringLiteral("Sat"),   QStringLiteral("2027-01-02"),  4, 12,  0,  2, QStringLiteral("06:51"), QStringLiteral("16:40"), 2.9},
    };

    // 4. New York
    City nyc{QStringLiteral("5128581"), QStringLiteral("New York"), QStringLiteral("New York"),
             QStringLiteral("United States"), 40.7128, -74.0060, QStringLiteral("America/New_York")};
    CityForecast nycF;
    nycF.valid = true;
    nycF.fetchedAtUtc = updated;
    nycF.utcOffsetSeconds = -5 * 3600;
    nycF.tempC = 4.0;
    nycF.feelsLikeC = 1.0;
    nycF.humidity = 66;
    nycF.dewPointC = -2.0;
    nycF.windSpeedKmh = 21.0;
    nycF.windGustsKmh = 34.0;
    nycF.windDirectionDeg = 270;
    nycF.weatherCode = 3;
    nycF.isDay = true;
    nycF.hourly = {
        {QStringLiteral("Now"),   4, 10,  3, true},
        {QStringLiteral("13:00"), 5, 10,  3, true},
        {QStringLiteral("14:00"), 6, 15,  3, true},
        {QStringLiteral("15:00"), 5, 25,  3, true},
        {QStringLiteral("16:00"), 4, 40, 71, true},
        {QStringLiteral("17:00"), 3, 50, 71, false},
        {QStringLiteral("18:00"), 2, 35, 71, false},
        {QStringLiteral("19:00"), 1, 15,  3, false},
    };
    nycF.daily = {
        {QStringLiteral("Today"), QStringLiteral("2026-12-26"), -1, 6, 40,  3, QStringLiteral("07:19"), QStringLiteral("16:35"), 1.6},
        {QStringLiteral("Sun"),   QStringLiteral("2026-12-27"), -3, 3, 60, 71, QStringLiteral("07:19"), QStringLiteral("16:36"), 1.3},
        {QStringLiteral("Mon"),   QStringLiteral("2026-12-28"), -4, 2,  0,  0, QStringLiteral("07:20"), QStringLiteral("16:36"), 1.9},
        {QStringLiteral("Tue"),   QStringLiteral("2026-12-29"), -2, 5,  0,  2, QStringLiteral("07:20"), QStringLiteral("16:37"), 1.8},
        {QStringLiteral("Wed"),   QStringLiteral("2026-12-30"),  0, 7, 20,  3, QStringLiteral("07:20"), QStringLiteral("16:38"), 1.5},
        {QStringLiteral("Thu"),   QStringLiteral("2026-12-31"), -1, 4, 30, 61, QStringLiteral("07:20"), QStringLiteral("16:39"), 1.4},
        {QStringLiteral("Fri"),   QStringLiteral("2027-01-01"), -2, 5,  0,  0, QStringLiteral("07:20"), QStringLiteral("16:40"), 1.9},
    };

    const auto localizeForecast = [](CityForecast &f) {
        if (!f.hourly.isEmpty())
            f.hourly[0].timeLabel = QCoreApplication::translate("WeatherData", "Now");
        for (int i = 0; i < f.daily.size(); ++i) {
            const QDate date = QDate::fromString(f.daily[i].dateIso, Qt::ISODate);
            if (date.isValid())
                f.daily[i].dayLabel = shortDayName(date, i);
        }
    };
    localizeForecast(spF);
    localizeForecast(lisF);
    localizeForecast(tokF);
    localizeForecast(nycF);

    b.cities = {sp, lis, tok, nyc};
    b.forecasts = {spF, lisF, tokF, nycF};
    return b;
}

} // namespace weather
