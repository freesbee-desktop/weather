#pragma once

#include "weather_data.h"

#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlregistration.h>

class QNetworkReply;

namespace weather {

class Controller final : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(WeatherController)
    QML_UNCREATABLE("Provided by the application")

    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool demoMode READ demoMode CONSTANT)
    Q_PROPERTY(bool startDark READ startDark CONSTANT)
    Q_PROPERTY(bool useFahrenheit READ useFahrenheit WRITE setUseFahrenheit NOTIFY useFahrenheitChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY searchingChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(QVariantList cities READ cities NOTIFY citiesChanged)
    Q_PROPERTY(int selectedIndex READ selectedIndex NOTIFY selectedIndexChanged)
    Q_PROPERTY(QVariantMap selectedWeather READ selectedWeather NOTIFY selectedWeatherChanged)
    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)

public:
    explicit Controller(bool demoMode, bool startDark, QObject *parent = nullptr);

    QString appVersion() const;
    bool demoMode() const { return m_demoMode; }
    bool startDark() const { return m_startDark; }
    bool useFahrenheit() const { return m_useFahrenheit; }
    void setUseFahrenheit(bool value);

    bool loading() const { return m_inFlightForecasts > 0; }
    bool searching() const { return m_searching; }
    QString errorMessage() const { return m_errorMessage; }
    QVariantList cities() const { return m_cityCards; }
    int selectedIndex() const { return m_selectedIndex; }
    QVariantMap selectedWeather() const { return m_selectedWeather; }
    QVariantList searchResults() const { return m_searchResultsList; }

    Q_INVOKABLE void selectCity(int index);
    Q_INVOKABLE void searchCities(const QString &query);
    Q_INVOKABLE void clearSearch();
    Q_INVOKABLE void addCityFromSearch(int index);
    Q_INVOKABLE void removeCity(int index);
    Q_INVOKABLE void refreshSelected();
    Q_INVOKABLE void refreshAll();
    Q_INVOKABLE bool openUrl(const QString &urlString);

signals:
    void useFahrenheitChanged();
    void loadingChanged();
    void searchingChanged();
    void errorMessageChanged();
    void citiesChanged();
    void selectedIndexChanged();
    void selectedWeatherChanged();
    void searchResultsChanged();

private:
    void fetchForecast(const City &city, bool force);
    void runGeocodingSearch();
    void rebuildViews();
    void persistConfig();
    void persistCache();
    void setError(const QString &message);

    bool m_demoMode = false;
    bool m_startDark = false;
    bool m_useFahrenheit = false;

    QNetworkAccessManager m_network;
    QTimer m_searchDebounce;
    QTimer m_clockTimer;
    QPointer<QNetworkReply> m_searchReply;
    QString m_pendingQuery;

    int m_inFlightForecasts = 0;
    bool m_searching = false;
    QString m_errorMessage;

    QList<City> m_cities;
    QHash<QString, CityForecast> m_forecasts;
    int m_selectedIndex = -1;

    QList<City> m_searchCities;
    QVariantList m_searchResultsList;
    QVariantList m_cityCards;
    QVariantMap m_selectedWeather;
};

} // namespace weather
