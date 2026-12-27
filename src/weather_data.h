#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace weather {

struct City {
    QString id;
    QString name;
    QString region;     // state / admin1
    QString country;
    double latitude = 0.0;
    double longitude = 0.0;
    QString timezone;

    QJsonObject toJson() const;
    static City fromJson(const QJsonObject &obj);
};

struct HourForecast {
    QString timeLabel;  // local "15:00"; upcomingHours() makes the first "Now"
    double tempC = 0.0;
    int precipProb = 0; // 0..100
    int weatherCode = 0;
    bool isDay = true;
    qint64 timeUtc = 0; // start of the hour (0 in caches from before 0.45.1)

    QJsonObject toJson() const;
    static HourForecast fromJson(const QJsonObject &obj);
};

struct DayForecast {
    QString dayLabel;   // e.g. "Today", "Sun"
    QString dateIso;    // YYYY-MM-DD
    double minC = 0.0;
    double maxC = 0.0;
    int precipProb = 0;
    int weatherCode = 0;
    QString sunrise;    // HH:MM
    QString sunset;     // HH:MM
    double uvIndexMax = 0.0;

    QJsonObject toJson() const;
    static DayForecast fromJson(const QJsonObject &obj);
};

struct CityForecast {
    bool valid = false;
    qint64 fetchedAtUtc = 0;
    int utcOffsetSeconds = 0;

    double tempC = 0.0;
    double feelsLikeC = 0.0;
    int humidity = 0;
    double dewPointC = 0.0;
    double windSpeedKmh = 0.0;
    double windGustsKmh = 0.0;
    int windDirectionDeg = 0;
    int weatherCode = 0;
    bool isDay = true;

    QList<HourForecast> hourly;
    QList<DayForecast> daily;

    QJsonObject toJson() const;
    static CityForecast fromJson(const QJsonObject &obj);
};

struct DemoBundle {
    QList<City> cities;
    QList<CityForecast> forecasts;
};

bool isValidCoordinates(double latitude, double longitude);

QList<City> parseGeocodingJson(const QByteArray &json);
CityForecast parseForecastJson(const QByteArray &json, qint64 nowEpochSec);

QString wmoDescription(int code);
QString wmoIconKey(int code, bool isDay);
bool wmoIsWarm(int code, bool isDay);
QString compassDirection(int degrees);
QString uvCategory(double uvIndex);

int toDisplayTemp(double tempC, bool fahrenheit);
QString formatTemp(double tempC, bool fahrenheit);
QString formatWindSpeed(double kmh, bool imperial);
QString formatUpdatedAgo(qint64 fetchedAtUtc, qint64 nowEpochSec);
QString formatLocalTime(int utcOffsetSeconds, qint64 nowEpochSec);

// What to show at nowEpochSec. A forecast keeps every hour and day it came
// with, so one read from the cache hours later still starts at the right
// place: the hours from the one under way ("Now", then local times), at most
// count, and the days from the city's today ("Today", then day names).
QList<HourForecast> upcomingHours(const CityForecast &f, qint64 nowEpochSec, int count = 24);
QList<DayForecast> upcomingDays(const CityForecast &f, qint64 nowEpochSec);

DemoBundle makeDemoData(qint64 nowEpochSec);

} // namespace weather
