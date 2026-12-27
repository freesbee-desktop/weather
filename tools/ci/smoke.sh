#!/bin/sh
# Smoke test: check --version and run freesbee-weather offscreen in --demo mode
# (light and dark), failing on QML errors or missing screenshots.
#
#   sh tools/ci/smoke.sh <build-dir> <screenshot-dir>
set -eu

build=${1:-build}
shots=${2:-shots}
bin="$build/freesbee-weather"

if [ ! -x "$bin" ]; then
    echo "FAIL: freesbee-weather executable not found in $build"
    exit 1
fi

export QT_QPA_PLATFORM=offscreen
tmp_runtime=""
if [ -z "${XDG_RUNTIME_DIR:-}" ]; then
    tmp_runtime=$(mktemp -d)
    XDG_RUNTIME_DIR="$tmp_runtime"
    export XDG_RUNTIME_DIR
    chmod 700 "$XDG_RUNTIME_DIR"
    trap 'rm -rf "$tmp_runtime"' EXIT
fi

errors='\.qml:[0-9]+|ReferenceError|TypeError|Binding loop|Cannot assign|is not a type|failed to load|module .* is not installed'
failed=0

version_out=$(timeout 15 "$bin" --version 2>&1 || true)
case "$version_out" in
    freesbee-weather\ *) echo "ok   version ($version_out)" ;;
    *) echo "FAIL version: unexpected output: $version_out"; failed=1 ;;
esac

run_gui() {
    name=$1; shift
    dir="$shots/$name"
    mkdir -p "$dir"
    log="$dir/output.log"
    if ! FREESBEE_SCREENSHOT="$dir" timeout 60 "$@" >"$log" 2>&1; then
        echo "FAIL $name: exited with an error"; cat "$log"; failed=1; return
    fi
    if grep -Eq "$errors" "$log"; then
        echo "FAIL $name: QML errors"; grep -E "$errors" "$log"; failed=1; return
    fi
    if ! ls "$dir"/*.png >/dev/null 2>&1; then
        echo "FAIL $name: no screenshot"; cat "$log"; failed=1; return
    fi
    echo "ok   $name"
}

run_gui demo-light "$bin" --demo
run_gui demo-dark  "$bin" --demo --dark

if [ -f "$build/translations/freesbee-weather_pt_BR.qm" ]; then
    run_gui pt_BR-demo-dark env LANG=pt_BR.UTF-8 LC_ALL=pt_BR.UTF-8 "$bin" --demo --dark
fi

exit $failed
