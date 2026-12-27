# Weather

> Weather forecasts for the Freesbee desktop.

Weather (`freesbee-weather`) is the native weather app for
[Freesbee](https://github.com/freesbee-desktop/freesbee) on FreeBSD.

It uses [Open-Meteo](https://open-meteo.com/) for forecasts and city search, so
no API key or account is needed. It does not track your location automatically:
you search for the cities you care about and keep them in the sidebar.

Each city shows current conditions, the next 24 hours, a 7-day forecast with
relative temperature bars, and the basics (humidity, wind, UV index, sunrise and
sunset). Forecasts are cached locally so the window opens immediately and stays
readable offline.

## Development status

Early. Forecasts, city search, unit switching (`°C` / `°F`), local caching, and
offline `--demo` mode work.

![Freesbee Weather in dark mode](docs/screenshots/weather.png)

## Layout

```
weather/
├── CMakeLists.txt             # Qt 6, FreesbeeUI
├── freesbee-weather.desktop   # desktop entry for the app grid
├── assets/icons/              # app icon (freesbee-weather.svg)
├── src/
│   ├── main.cpp               # CLI options (--demo, --dark) and FreesbeeUI startup
│   ├── weather_data.h/.cpp    # Open-Meteo JSON parser, WMO codes, formatting, demo data
│   ├── weather_store.h/.cpp   # local city list and forecast cache
│   └── controller.h/.cpp      # QML bridge and Open-Meteo network requests
├── qml/                       # Freesbee.UI views
├── translations/              # Qt Linguist .ts files (starting with pt_BR)
├── tools/ci/                  # offscreen smoke test run by CI
├── docs/help/                 # offline Help pages opened with F1 (en, pt_BR)
├── docs/screenshots/          # screenshots for the README
└── tests/                     # unit tests for parsing and formatting
```

## Dependencies (FreeBSD)

```sh
pkg install cmake ninja git qt6-base qt6-declarative qt6-tools
```

`qt6-tools` is optional and only needed to compile translations (`qt_add_lrelease`).

CMake fetches `FreesbeeUI` (and Mahina) automatically via FetchContent. To build
against local checkouts, pass
`-DFETCHCONTENT_SOURCE_DIR_FREESBEE=/path/to/freesbee` and
`-DFETCHCONTENT_SOURCE_DIR_MAHINA=/path/to/mahina`.

## Building

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Running

```sh
./build/freesbee-weather           # normal mode (live Open-Meteo data)
./build/freesbee-weather --demo    # offline sample cities (no network or disk writes)
./build/freesbee-weather --dark    # start in dark mode
```

Because it calls `Freesbee::prepareEngine`, `FREESBEE_SCREENSHOT=<dir>` saves
the window as a PNG and exits:

```sh
QT_QPA_PLATFORM=offscreen FREESBEE_SCREENSHOT=shots ./build/freesbee-weather --demo --dark
```

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## Security

> [!IMPORTANT]
> Do not report security problems in public issues: please report them directly
> to security@freesbee.dev. See [SECURITY.md](SECURITY.md) for details.

## License

BSD-2-Clause. See [LICENSE](LICENSE).
