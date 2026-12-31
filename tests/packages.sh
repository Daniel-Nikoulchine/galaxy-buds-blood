#!/bin/bash
# Keep package installations, settings and the demo session off the user's desktop.
set -euo pipefail
version=$1
app=galaxy-buds-blood
id=io.github.Daniel_Nikoulchine.GalaxyBudsBlood
tmp=$(mktemp -d)
# Portal services of the private bus may still be leaving their runtime directory.
cleanup() {
    for _ in {1..50}; do
        if rm -rf --one-file-system "$tmp" 2>/dev/null; then return; fi
        sleep .1
    done
    echo "Could not remove $tmp" >&2
}
trap cleanup EXIT
mkdir -m700 "$tmp/runtime"
export XDG_RUNTIME_DIR=$tmp/runtime
export HOME=$tmp FLATPAK_USER_DIR=$tmp/flatpak XDG_DATA_HOME=$tmp/data
export XDG_CONFIG_HOME=$tmp/config XDG_STATE_HOME=$tmp/state XDG_CACHE_HOME=$tmp/cache
export XDG_CURRENT_DESKTOP=generic
unset WAYLAND_DISPLAY
(cd dist && sha256sum -c SHA256SUMS)
expected=$(./buds --demo --status)
test_demo() {
    echo "Testing $*"
    local status
    status=$("$@" --demo --status)
    test "$status" = "$expected"
    timeout 30 xvfb-run -a dbus-run-session -- bash -eu -c '
        "$@" --demo &
        pid=$!
        trap "kill $pid 2>/dev/null || true" EXIT
        gdbus wait --session --timeout 15 io.github.blood.GalaxyBuds
        packaging/buds-control status | grep -q "Galaxy Buds2"
        packaging/buds-control eq
        for i in {1..50}; do
            if packaging/buds-control status | grep -q clear; then break; fi
            sleep .05
        done
        packaging/buds-control status | grep -q clear
        packaging/buds-control quit
        wait "$pid"
        trap - EXIT
    ' test "$@"
}
for name in "$app" "$app-bin"; do
    mkdir "$tmp/$name"
    bsdtar -xf "dist/$name-$version-1-x86_64.pkg.tar.zst" -C "$tmp/$name"
    test -x "$tmp/$name/usr/bin/buds-control"
    desktop-file-validate "$tmp/$name/usr/share/applications/$app.desktop"
    test_demo "$tmp/$name/usr/bin/$app"
done
test_demo "dist/$app-$version-x86_64.AppImage"
flatpak install --user --noninteractive --no-related --no-deps --bundle "dist/$app-$version-x86_64.flatpak"
test_demo flatpak run --user "$id"
