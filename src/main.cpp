#include "controller.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QStandardPaths>
#include <QTranslator>

#include <freesbee/application.h>

namespace {

void installWeatherTranslation(QCoreApplication &app)
{
    auto *translator = new QTranslator(&app);
    const QLocale locale = QLocale::system();

    QStringList dirs;
#ifdef WEATHER_BUILD_TRANSLATIONS
    dirs.append(QStringLiteral(WEATHER_BUILD_TRANSLATIONS));
#endif
#ifdef WEATHER_INSTALL_TRANSLATIONS
    dirs.append(QStringLiteral(WEATHER_INSTALL_TRANSLATIONS));
#endif
    dirs.append(QStandardPaths::locateAll(
        QStandardPaths::GenericDataLocation,
        QStringLiteral("freesbee-weather/translations"),
        QStandardPaths::LocateDirectory));

    for (const QString &dir : dirs) {
        if (translator->load(locale, QStringLiteral("freesbee-weather"), QStringLiteral("_"), dir)) {
            app.installTranslator(translator);
            return;
        }
    }
    delete translator;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-weather"));
    app.setApplicationDisplayName(QStringLiteral("Weather"));
    app.setApplicationVersion(QStringLiteral(WEATHER_VERSION));
    app.setOrganizationDomain(QStringLiteral("freesbee.dev"));
    app.setDesktopFileName(QStringLiteral("freesbee-weather"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Freesbee/Weather/assets/icons/freesbee-weather.svg")));
    installWeatherTranslation(app);

    QCommandLineParser cli;
    cli.setApplicationDescription(
        QCoreApplication::translate("main", "Weather forecasts for Freesbee."));
    cli.addHelpOption();
    cli.addVersionOption();

    const QCommandLineOption demoOption(
        QStringLiteral("demo"),
        QCoreApplication::translate("main", "Run with sample offline forecast data."));
    const QCommandLineOption darkOption(
        QStringLiteral("dark"),
        QCoreApplication::translate("main", "Start in dark mode."));
    cli.addOption(demoOption);
    cli.addOption(darkOption);
    cli.process(app);

    weather::Controller controller(cli.isSet(demoOption), cli.isSet(darkOption));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    engine.setInitialProperties({
        {QStringLiteral("controller"), QVariant::fromValue(&controller)},
    });

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Weather", "Main");

    return app.exec();
}
