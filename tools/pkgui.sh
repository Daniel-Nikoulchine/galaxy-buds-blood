#!/bin/sh
# Fetch the pkg/ui sources of the installed Blood toolchain and build wgpu-native into .build.
# Blood refuses the native code of a fetched package, so both are used as local sources.
# Usage: tools/pkgui.sh [Blood checkout with the matching tag]
# WGPU_SOURCES names a directory that already holds the two archives fetched below.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)/.build
version=0.0.28
packages="abi color gpu motion verify ui"
# Changes to pkg/ui that this program needs. An edited patch is applied to fresh sources.
patch=$(cd "$(dirname "$0")" && pwd)/pkgui.patch
sources="v$version $(cksum < "$patch")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$root/deps"

if [ "$(cat "$root/pkg/.blood-tag" 2>/dev/null || true)" != "$sources" ]; then
    source=${1:-}
    if [ -z "$source" ]; then
        source=$tmp/blood
        git clone --quiet --depth 1 --branch "v$version" https://github.com/anomalyco/blood "$source"
    fi
    rm -rf "$root/pkg"
    mkdir -p "$root/pkg"
    cp "$source/LICENSE" "$root/pkg/"
    for package in $packages; do cp -r "$source/pkg/$package" "$root/pkg/"; done
    # Only the nested packages listed in the workspace may keep a manifest.
    for manifest in $(find "$root/pkg/ui" -mindepth 2 -name package.blood); do
        case ${manifest#"$root/pkg/ui/"} in
            app/*|authority/*|doc/*|handoff/*|render_plan/*|tokens/*) ;;
            *) rm -rf "$(dirname "$manifest")" ;;
        esac
    done
    patch --silent --strip=1 --directory="$root/pkg" < "$patch"
    echo "$sources" > "$root/pkg/.blood-tag"
fi

# The released wgpu-native reserves about 200 MB of graphics memory in large blocks, and its C
# interface has no setting for that. Our build asks for small blocks and leaves out OpenGL and
# the shader languages that pkg/ui does not use. Raise the last number after changing the recipe.
wgpu=29.0.1.1
headers=673658bc2bd70ec39fc55ebe6bb0173cf6d0a603
exports=$root/../tools/wgpu_exports.py
python3 "$exports" > "$tmp/used"
stamp="wgpu-native $wgpu memory-usage 3 $(cksum < "$tmp/used")"
if [ "$(cat "$root/deps/wgpu/.stamp" 2>/dev/null || true)" != "$stamp" ]; then
    # Local AUR builds can reuse the host build when the recipe matches.
    if [ -n "${WGPU_PREBUILT:-}" ] && [ "$(cat "$WGPU_PREBUILT/.stamp" 2>/dev/null || true)" = "$stamp" ]; then
        mkdir -p "$root/deps/wgpu"
        cp -R "$WGPU_PREBUILT/." "$root/deps/wgpu/"
    else
    command -v cargo >/dev/null || { echo "Building wgpu-native needs Rust 1.87 or newer (cargo) and libclang." >&2; exit 1; }
    # Usage: unpack FILE URL SHA256 DIRECTORY
    unpack() {
        file=${WGPU_SOURCES:-$tmp}/$1
        [ -f "$file" ] || curl -fsSL --proto '=https' -o "$file" "$2"
        echo "$3  $file" | sha256sum -c --quiet
        mkdir -p "$4"
        tar -xf "$file" -C "$4" --strip-components=1
    }
    src=$tmp/wgpu
    unpack "wgpu-native-$wgpu.tar.gz" "https://github.com/gfx-rs/wgpu-native/archive/refs/tags/v$wgpu.tar.gz" \
        6008651e1d10022d4ded15b69405b4ba88577be5d623938ba98ad241b2cbf818 "$src"
    unpack "webgpu-headers-$headers.tar.gz" "https://github.com/webgpu-native/webgpu-headers/archive/$headers.tar.gz" \
        6754c6c2465c79a954f7c04c7890c9f00b7ecce8addbe01b5056e860ba3933e6 "$src/ffi/webgpu-headers"
    sed -i 's/memory_hints: Default::default(),/memory_hints: wgt::MemoryHints::MemoryUsage,/' "$src/src/conv.rs"
    [ "$(grep -c "memory_hints: wgt::MemoryHints::MemoryUsage," "$src/src/conv.rs")" = 1 ] ||
        { echo "wgpu-native has changed: cannot set its memory hint." >&2; exit 1; }
    python3 "$exports" "$tmp/used" "$src/src"
    # Use the installed Rust instead of downloading the pinned one. The lock file pins the crates.
    rm "$src/rust-toolchain.toml"
    # Modify a private copy of the exact crate selected by Cargo.lock.
    (cd "$src" && cargo metadata --locked --format-version 1 > "$tmp/deps.json")
    hal=$(python3 -c 'import json,sys,os
print(next(os.path.dirname(p["manifest_path"]) for p in json.load(open(sys.argv[1]))["packages"] if p["name"]=="wgpu-hal"))' "$tmp/deps.json")
    cp -R "$hal" "$src/local-hal"
    command=$src/local-hal/src/vulkan/command.rs
    grep -q 'const ALLOCATION_GRANULARITY: u32 = 16;' "$command"
    sed -i 's/ALLOCATION_GRANULARITY: u32 = 16;/ALLOCATION_GRANULARITY: u32 = 2;/' "$command"
    echo '[patch.crates-io.wgpu-hal]' >> "$src/Cargo.toml"
    echo 'path = "local-hal"' >> "$src/Cargo.toml"
    (cd "$src" && cargo metadata --offline --format-version 1 >/dev/null)
    echo "Building wgpu-native $wgpu. This happens once and takes a minute or so."
    # RUSTFLAGS also keeps personal compiler settings and paths out of the library.
    (cd "$src" && CARGO_PROFILE_RELEASE_LTO=fat CARGO_PROFILE_RELEASE_PANIC=abort CARGO_PROFILE_RELEASE_STRIP=symbols \
        RUSTFLAGS="-C link-arg=-Wl,-z,pack-relative-relocs --remap-path-prefix=${CARGO_HOME:-$HOME/.cargo}=/cargo --remap-path-prefix=$src=/wgpu-native" \
        cargo rustc --quiet --locked --release --lib --crate-type cdylib --target-dir "$tmp/target" \
        --no-default-features --features vulkan,wgsl)
    rm -rf "$root/deps/wgpu"
    mkdir -p "$root/deps/wgpu/include/webgpu" "$root/deps/wgpu/lib"
    cp "$src/ffi/wgpu.h" "$src/ffi/webgpu-headers/webgpu.h" "$root/deps/wgpu/include/webgpu/"
    cp "$src/LICENSE.MIT" "$src/LICENSE.APACHE" "$root/deps/wgpu/"
    cp "$tmp/target/release/libwgpu_native.so" "$root/deps/wgpu/lib/"
    echo "$stamp" > "$root/deps/wgpu/.stamp"
    fi
fi

cat > "$root/workspace.blood" <<BLOOD
Workspace {
    members: [
        "blood", "pkg/abi", "pkg/color", "pkg/gpu", "pkg/motion", "pkg/verify",
        "pkg/ui", "pkg/ui/app", "pkg/ui/authority", "pkg/ui/doc", "pkg/ui/handoff",
        "pkg/ui/render_plan", "pkg/ui/tokens",
    ]
    toolchain: "$version"
}
BLOOD
