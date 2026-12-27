#include "weather_data.h"

#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <QTime>
#include <QTimeZone>

#include <cstdlib>
#include <iostream>

namespace {

int g_failures = 0;

void check(bool condition, const char *expr, int line)
{
    if (!condition) {
        std::cerr << "FAIL (line " << line << "): " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

void testGeocoding()
{
    const QByteArray sample = R"({
        "results": [
            {
                "id": 3448439,
                "name": "São Paulo",
                "latitude": -23.5475,
                "longitude": -46.63611,
                "country": "Brazil",
                "admin1": "São Paulo",
                "timezone": "America/Sao_Paulo"
            },
            {
                "id": 2267057,
                "name": "Lisbon",
                "latitude": 38.71667,
                "longitude": -9.13333,
                "country": "Portugal",
                "admin1": "Lisbon",
                "timezone": "Europe/Lisbon"
            }
        ]
    })";

    const auto cities = weather::parseGeocodingJson(sample);
    CHECK(cities.size() == 2);
    CHECK(cities[0].id == QStringLiteral("3448439"));
    CHECK(cities[0].name == QStringLiteral("São Paulo"));
    CHECK(cities[0].country == QStringLiteral("Brazil"));
    CHECK(cities[1].name == QStringLiteral("Lisbon"));

    // Reject out-of-range or missing coordinates
    const QByteArray invalidCoords = R"({
        "results": [
            { "id": 1, "name": "BadLat", "latitude": 120.0, "longitude": 10.0 },
            { "id": 2, "name": "BadLon", "latitude": 10.0, "longitude": -200.0 },
            { "id": 3, "name": "Missing" }
        ]
    })";
    CHECK(weather::parseGeocodingJson(invalidCoords).isEmpty());
    CHECK(weather::isValidCoordinates(-23.55, -46.63));
    CHECK(!weather::isValidCoordinates(91.0, 0.0));
    CHECK(!weather::isValidCoordinates(0.0, -181.0));
}

void testForecastParsing()
{
    const QByteArray sample = R"({
        "utc_offset_seconds": -10800,
        "current": {
            "time": "2026-12-26T14:30",
            "temperature_2m": 26.4,
            "relative_humidity_2m": 62,
            "apparent_temperature": 28.1,
            "is_day": 1,
            "weather_code": 2,
            "wind_speed_10m": 14.2,
            "wind_direction_10m": 135,
            "wind_gusts_10m": 22.0
        },
        "hourly": {
            "time": ["2026-12-26T13:00", "2026-12-26T14:00", "2026-12-26T15:00"],
            "temperature_2m": [25.0, 26.4, 28.0],
            "precipitation_probability": [0, 10, 25],
            "weather_code": [0, 2, 61],
            "is_day": [1, 1, 1],
            "dew_point_2m": [17.0, 18.2, 18.5]
        },
        "daily": {
            "time": ["2026-12-26", "2026-12-27"],
            "weather_code": [2, 61],
            "temperature_2m_max": [29.0, 25.0],
            "temperature_2m_min": [19.0, 18.0],
            "sunrise": ["2026-12-26T05:24", "2026-12-27T05:25"],
            "sunset": ["2026-12-26T18:55", "2026-12-27T18:56"],
            "uv_index_max": [6.4, 5.1],
            "precipitation_probability_max": [20, 70]
        }
    })";

    const auto f = weather::parseForecastJson(sample, 1798300000);
    CHECK(f.valid);
    CHECK(f.utcOffsetSeconds == -10800);
    CHECK(f.humidity == 62);
    CHECK(f.weatherCode == 2);
    CHECK(f.isDay);
    CHECK(f.hourly.size() == 2); // starts from 14:00, skips 13:00
    CHECK(f.hourly[0].timeLabel == QStringLiteral("14:00"));
    // 14:00 in São Paulo (UTC-3) is 17:00 UTC.
    CHECK(f.hourly[0].timeUtc == QDateTime(QDate(2026, 12, 26), QTime(17, 0), QTimeZone::UTC).toSecsSinceEpoch());
    CHECK(f.hourly[1].precipProb == 25);
    CHECK(f.daily.size() == 2);
    CHECK(f.daily[0].sunrise == QStringLiteral("05:24"));
    CHECK(f.daily[0].sunset == QStringLiteral("18:55"));

    // Shown at 14:30 local: "Now" and "Today" first.
    const qint64 at1430 = QDateTime(QDate(2026, 12, 26), QTime(17, 30), QTimeZone::UTC).toSecsSinceEpoch();
    const auto hours = weather::upcomingHours(f, at1430);
    CHECK(hours.size() == 2);
    CHECK(hours[0].timeLabel == QStringLiteral("Now"));
    CHECK(hours[1].timeLabel == QStringLiteral("15:00"));
    const auto days = weather::upcomingDays(f, at1430);
    CHECK(days.size() == 2);
    CHECK(days[0].dayLabel == QStringLiteral("Today"));
    CHECK(days[1].dayLabel == QStringLiteral("Sun"));

    // Round-trip JSON cache serialization
    const auto restored = weather::CityForecast::fromJson(f.toJson());
    CHECK(restored.valid);
    CHECK(restored.hourly.size() == 2);
    CHECK(restored.hourly[1].timeUtc == f.hourly[1].timeUtc);
    CHECK(restored.daily.size() == 2);
    CHECK(restored.daily[0].sunrise == QStringLiteral("05:24"));

    // The cached forecast read at 15:10 local starts at 15:00, now "Now";
    // read the next day, it starts at that day, now "Today".
    const auto later = weather::upcomingHours(restored, at1430 + 40 * 60);
    CHECK(later.size() == 1);
    CHECK(later[0].timeLabel == QStringLiteral("Now"));
    CHECK(later[0].precipProb == 25);
    const auto nextDay = weather::upcomingDays(restored, at1430 + 24 * 3600);
    CHECK(nextDay.size() == 1);
    CHECK(nextDay[0].dateIso == QStringLiteral("2026-12-27"));
    CHECK(nextDay[0].dayLabel == QStringLiteral("Today"));

    // A cache from before hour times: shown as saved, first hour as "Now".
    weather::CityForecast old = restored;
    for (auto &h : old.hourly)
        h.timeUtc = 0;
    const auto oldHours = weather::upcomingHours(old, at1430 + 5 * 3600);
    CHECK(oldHours.size() == 2);
    CHECK(oldHours[0].timeLabel == QStringLiteral("Now"));
}

void testFormattingAndWmo()
{
    CHECK(weather::toDisplayTemp(0.0, false) == 0);
    CHECK(weather::toDisplayTemp(0.0, true) == 32);
    CHECK(weather::toDisplayTemp(100.0, true) == 212);
    CHECK(weather::formatTemp(26.4, false) == QStringLiteral("26°"));
    CHECK(weather::formatWindSpeed(16.0934, true) == QStringLiteral("10 mph"));
    CHECK(weather::formatWindSpeed(14.2, false) == QStringLiteral("14 km/h"));
    CHECK(weather::compassDirection(0) == QStringLiteral("N"));
    CHECK(weather::compassDirection(135) == QStringLiteral("SE"));
    CHECK(weather::compassDirection(359) == QStringLiteral("N"));
    CHECK(weather::uvCategory(2.0) == QStringLiteral("Low"));
    CHECK(weather::uvCategory(6.5) == QStringLiteral("High"));
    CHECK(weather::wmoIconKey(0, true) == QStringLiteral("sun"));
    CHECK(weather::wmoIconKey(0, false) == QStringLiteral("moonStars"));
    CHECK(weather::wmoIconKey(61, true) == QStringLiteral("cloudRain"));
    CHECK(weather::wmoDescription(95) == QStringLiteral("Thunderstorm"));
    CHECK(weather::formatUpdatedAgo(1000, 1030) == QStringLiteral("Updated just now"));
    CHECK(weather::formatUpdatedAgo(1000, 1180) == QStringLiteral("Updated 3 min ago"));
}

void testDemoData()
{
    const auto demo = weather::makeDemoData(1798300000);
    CHECK(demo.cities.size() == 4);
    CHECK(demo.forecasts.size() == 4);
    CHECK(demo.forecasts[0].valid);
    CHECK(demo.forecasts[0].daily.size() == 7);

    // Each city's hours start at its own current hour and agree with day and
    // night: 1798300000 is 2026-12-26 15:46 UTC, 12:46 in São Paulo, 15:46 in
    // Lisbon (before its 17:21 sunset, night from 18:00), 00:46 on the 27th
    // in Tokyo.
    const auto sp = weather::upcomingHours(demo.forecasts[0], 1798300000);
    CHECK(sp.size() == 12);
    CHECK(sp[0].timeLabel == QStringLiteral("Now"));
    CHECK(sp[1].timeLabel == QStringLiteral("13:00"));
    CHECK(sp[0].isDay);
    CHECK(demo.forecasts[0].tempC == sp[0].tempC);
    CHECK(demo.forecasts[1].isDay);
    CHECK(demo.forecasts[1].hourly[1].timeLabel == QStringLiteral("16:00"));
    CHECK(!demo.forecasts[1].hourly[3].isDay); // 18:00
    const auto tokyoDays = weather::upcomingDays(demo.forecasts[2], 1798300000);
    CHECK(tokyoDays.size() == 7);
    CHECK(tokyoDays[0].dateIso == QStringLiteral("2026-12-27"));
    CHECK(demo.forecasts[2].hourly[0].timeLabel == QStringLiteral("00:00"));
    CHECK(!demo.forecasts[2].isDay);
}

} // namespace

int main()
{
    QLocale::setDefault(QLocale::c());

    testGeocoding();
    testForecastParsing();
    testFormattingAndWmo();
    testDemoData();

    if (g_failures > 0) {
        std::cerr << g_failures << " test failure(s).\n";
        return EXIT_FAILURE;
    }
    std::cout << "All weather data tests passed.\n";
    return EXIT_SUCCESS;
}
