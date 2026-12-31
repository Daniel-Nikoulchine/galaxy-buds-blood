#!/bin/sh
# The compiler Blood calls (BLOOD_CC): clang that also finds the fetched wgpu-native.
# At run time the library is looked up next to the program, then in the install prefix.
wgpu=$(cd "$(dirname "$0")/.." && pwd)/.build/deps/wgpu
# Test programs run from a temporary directory and need the absolute path.
[ -z "${BUDS_TEST:-}" ] || set -- "-Wl,-rpath,$wgpu/lib" "$@"
# LTO hides references in bitcode from Blood's native library detection.
if [ "${BUDS_RELEASE:-}" = 1 ]; then
    set -- -flto -ffunction-sections -fdata-sections -fuse-ld=lld \
        -Wl,--icf=safe,--gc-sections,--no-as-needed \
        -lwgpu_native -lxcb -lxcb-randr -lfreetype -lharfbuzz "$@"
fi
exec clang -DUI_LINUX_HAS_WGPU=1 -I"$wgpu/include" -L"$wgpu/lib" \
    -Wl,-rpath,'$ORIGIN/lib:$ORIGIN/../lib/galaxy-buds-blood' "$@"
