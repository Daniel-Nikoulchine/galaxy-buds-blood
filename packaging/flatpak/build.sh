#!/bin/bash
set -euo pipefail
version=$1
app=galaxy-buds-blood
id=io.github.Daniel_Nikoulchine.GalaxyBudsBlood
mkdir -p .build
stage=$(mktemp -d .build/flatpak.XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
dir=$stage/flatpak
root=$dir/files
mkdir -p dist .build
# We stage an already compiled application. No compiler SDK is required.
flatpak build-init "$dir" "$id" org.gnome.Platform org.gnome.Platform 51
make install-prebuilt DESTDIR="$PWD/$root" PREFIX=
python3 packaging/bundle.py flatpak "$root"
mkdir -p "$root/share/metainfo"
sed "s/@DESKTOP@/$id/g" packaging/metainfo.xml.in > "$root/share/metainfo/$id.metainfo.xml"
icons=$root/share/icons/hicolor/144x144/apps
mv "$icons/$app.png" "$icons/$id.png"
desktop=$root/share/applications
sed "s/^Icon=.*/Icon=$id/" "$desktop/$app.desktop" > "$desktop/$id.desktop"
rm "$desktop/$app.desktop"
appstreamcli validate --no-net "$root/share/metainfo/$id.metainfo.xml"
flatpak build --nofilesystem=host "$dir" /app/bin/$app --demo --status
flatpak build-finish --command="$app" --share=ipc --share=network \
    --socket=wayland --socket=fallback-x11 --device=dri --allow=bluetooth \
    --filesystem=xdg-run/pipewire-0 --system-talk-name=org.bluez \
    --own-name=io.github.blood.GalaxyBuds --own-name=me.timschneeberger.GalaxyBudsClient \
    --talk-name=org.kde.StatusNotifierWatcher --talk-name=org.freedesktop.Notifications \
    '--talk-name=org.mpris.MediaPlayer2.*' "$dir"
flatpak build-export "$stage/repo" "$dir" stable
flatpak build-bundle --runtime-repo=https://flathub.org/repo/flathub.flatpakrepo \
    "$stage/repo" "dist/$app-$version-x86_64.flatpak" "$id" stable
