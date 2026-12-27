# Security

## Reporting a problem

Please do not report security problems in public issues or pull requests.
Write to **security@freesbee.dev** instead, with what you found, how to
reproduce it, and the Weather version or commit. You will get an answer within
a week. Once a fix is out, the problem is described in the release notes, with
credit to you if you want it.

Freesbee is a one-person project for now: there is no bug bounty.

## Supported versions

Only the latest release, and the `main` branch, get security fixes.

## Threat model and boundaries

`freesbee-weather` runs as an unprivileged user application with no root
helper, no shell invocation, and no automatic location tracking.

- **Network:** requests go only to Open-Meteo over HTTPS
  (`api.open-meteo.com` and `geocoding-api.open-meteo.com`), with HTTP
  downgrades blocked (`NoLessSafeRedirectPolicy`), cookies disabled, a 15 s
  timeout, and response size limits (128 KiB for search, 512 KiB for
  forecasts).
- **Rendering:** all untrusted text coming from the API or local files is
  rendered as `Text.PlainText` (never RichText/HTML), and external links opened
  from the About dialog require `https://`.
- **Local storage:** saved cities and cached forecasts are written atomically
  with owner-only permissions (`0700` directories, `0600` files) under
  `AppConfigLocation` and `CacheLocation`, bounded to 1 MiB on read, and
  validated for coordinate range. `--demo` makes no network requests and writes
  nothing to disk.
