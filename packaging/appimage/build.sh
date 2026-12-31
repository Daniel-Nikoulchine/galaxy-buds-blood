#!/bin/bash
set -euo pipefail
version=$1
app=galaxy-buds-blood
id=io.github.Daniel_Nikoulchine.GalaxyBudsBlood
mkdir -p .build
stage=$(mktemp -d .build/appimage.XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
dir=$stage/AppDir
mkdir -p dist .build/bin
# Never execute an unverified download, even if a continuous release changes.
download() {
    local file=.build/bin/$1
    if [[ ! -f $file ]]; then
        curl --fail --location --silent --show-error --proto '=https' "$2" -o "$file.tmp"
        mv "$file.tmp" "$file"
    fi
    echo "$3  $file" | sha256sum --check
}
download appimagetool https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage \
    e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03
download runtime-x86_64 https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64 \
    617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46
chmod +x .build/bin/appimagetool
make install-prebuilt DESTDIR="$PWD/$dir" PREFIX=/usr
python3 packaging/bundle.py appimage "$dir/usr"
mkdir -p "$dir/usr/share/metainfo"
sed "s/@DESKTOP@/$id/g" packaging/metainfo.xml.in > "$dir/usr/share/metainfo/$id.appdata.xml"
patchelf --force-rpath --set-rpath '$ORIGIN/../lib:$ORIGIN/../lib/galaxy-buds-blood' "$dir/usr/bin/$app"
ln -s "usr/bin/$app" "$dir/AppRun"
mv "$dir/usr/share/applications/$app.desktop" "$dir/usr/share/applications/$id.desktop"
cp "$dir/usr/share/applications/$id.desktop" "$dir/"
cp assets/icon.png "$dir/$app.png"
ln -s "$app.png" "$dir/.DirIcon"
ARCH=x86_64 VERSION="$version" .build/bin/appimagetool --appimage-extract-and-run \
    --runtime-file "$PWD/.build/bin/runtime-x86_64" "$dir" "dist/$app-$version-x86_64.AppImage"
