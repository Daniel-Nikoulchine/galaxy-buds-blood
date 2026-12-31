#!/bin/bash
set -euo pipefail
version=$1
app=galaxy-buds-blood
root=$PWD
for kind in source binary; do
    name=$app
    archive=$app-$version-source.tar.gz
    input=dist/$archive
    if [[ $kind == binary ]]; then
        name=$app-bin
        archive=$app-$version-linux-x86_64.tar.gz
        input=$app-linux-x86_64.tar.gz
    fi
    dir=dist/aur/$name
    mkdir -p "$dir" .build/aur
    digest=$(sha256sum "$input" | cut -d' ' -f1)
    cat packaging/aur/{PKGBUILD.in,"$kind",install} |
        sed "s/@VERSION@/$version/g;s/@SHA256@/$digest/g;s/@NAME@/$name/g" > "$dir/PKGBUILD"
    # Only the release input is temporary. Keep the toolchain for offline builds.
    staged="$root/.build/aur/$archive"
    cp --reflink=auto "$input" "$staged"
    trap 'rm -f -- "$staged"' EXIT
    (
        cd "$dir"
        export SRCDEST="$root/.build/aur" PKGDEST="$root/dist" BUILDDIR="$root/.build/arch"
        mkdir -p "$BUILDDIR"
        makepkg --printsrcinfo > .SRCINFO
        export WGPU_PREBUILT="$root/.build/deps/wgpu"
        makepkg --cleanbuild --clean --force
    )
    rm -f -- "$staged"
    trap - EXIT
done
