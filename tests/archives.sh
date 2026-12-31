#!/bin/bash
set -euo pipefail
app=galaxy-buds-blood
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent XDG_CONFIG_HOME=$tmp/config XDG_STATE_HOME=$tmp/state
make -s install-prebuilt DESTDIR="$tmp/reference" PREFIX=/usr
expected=$(./buds --demo --status)
for format in gz xz; do
    mkdir "$tmp/$format"
    tar -xf "$app-linux-x86_64.tar.$format" -C "$tmp/$format"
    src="$tmp/$format/$app"
    test -f "$src/LICENSE"
    test ! -e "$src/src"
    make -s -C "$src" install-prebuilt DESTDIR="$tmp/install-$format" PREFIX=/usr
    diff -r "$tmp/reference" "$tmp/install-$format"
    test -x "$tmp/install-$format/usr/bin/buds-control"
    test "$("$tmp/install-$format/usr/bin/$app" --demo --status)" = "$expected"
    echo "$format installation matches the local build"
done
