# Changelog

All notable changes to Freesbee Weather are documented here.

Entry prefixes: **New** (new feature), **Feat** (improvement to an existing
feature), **Fix** (bug fix), **Break** (breaking change), **Docs**, **Build**.

## Unreleased

- **Build** Built as C++20 (C++17 before), the standard Freesbee and its
  apps follow

## 0.45.0 — First public release

- **New** Wide two-pane layout built with `Freesbee.UI`: searchable city sidebar
  on the left, detailed forecast on the right
- **New** Open-Meteo Forecast and Geocoding integration (no API key or automatic
  location tracking required)
- **New** Current conditions card, 24-hour forecast strip, 7-day forecast with
  relative temperature range bars, and essential metrics (humidity, wind, UV
  index, sunrise/sunset)
- **New** Saved city list, local forecast cache, `°C` / `°F` toggle, keyboard
  shortcuts (`Ctrl+F`, `Ctrl+R`, `F1`, `Ctrl+W`), offline Help pages (`en` and
  `pt_BR`), Brazilian Portuguese UI translation, and an **About** dialog
- **New** Offline `--demo` and `--dark` flags for previews, screenshots and CI
