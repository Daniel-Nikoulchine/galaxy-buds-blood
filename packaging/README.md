# Linux packages

These scripts package the local checkout for x86-64. The reference build host is Arch Linux or CachyOS. Build from a trusted checkout as an unprivileged user. The release commands never upload artifacts.

## Install one format

Run commands from the directory containing the corresponding files. With the full release set present, run `sha256sum -c SHA256SUMS` to check the files. A checksum file must itself come from a trusted source.

### Arch Linux

Choose either the prebuilt package below or the locally compiled package without the `-bin` suffix. Both install the desktop entry, icon, `galaxy-buds-blood` and `buds-control`.

```sh
sudo pacman -U ./galaxy-buds-blood-bin-0.7.0-1-x86_64.pkg.tar.zst
galaxy-buds-blood --demo
```

### AppImage

Keep the image at a stable path if you enable autostart.

```sh
chmod +x galaxy-buds-blood-0.7.0-x86_64.AppImage
./galaxy-buds-blood-0.7.0-x86_64.AppImage --demo
```

If mounting is unavailable, use `--appimage-extract-and-run --demo`. The image includes wgpu-native and application libraries. For firmware verification it loads the host OpenSSL (libcrypto.so.4 or .3), and for spatial audio it loads libpipewire-0.3.so.0. It relies on the host C runtime, display stack, Vulkan driver, BlueZ, D-Bus and optional system tools such as `pw-link`. This build targets recent Linux systems. The 0.7.0 image built on CachyOS requires glibc 2.44 or newer because of its bundled libraries. Use Flatpak on older systems.

### Flatpak

```sh
flatpak install --user ./galaxy-buds-blood-0.7.0-x86_64.flatpak
flatpak run io.github.Daniel_Nikoulchine.GalaxyBudsBlood --demo
flatpak run --command=buds-control io.github.Daniel_Nikoulchine.GalaxyBudsBlood status
```

The bundle uses GNOME Platform 51. Configuration, Lua scripts and firmware trust files go under `~/.var/app/io.github.Daniel_Nikoulchine.GalaxyBudsBlood/config/galaxy-buds-blood/`. Use the desktop's startup settings to launch `flatpak run io.github.Daniel_Nikoulchine.GalaxyBudsBlood --start` at login.

Bluetooth and BlueZ access allow device control. Network access supports the firmware catalog and local tracking outputs. The PipeWire socket enables spatial processing. Session bus permissions cover the tray, media players, notifications and both control interfaces. The app has no general home-directory access. Host-only commands such as `hyprctl` cannot be launched inside the sandbox. Configure those shortcuts on the host.

## Build and verify

The build uses a C23 compiler with `#embed` support. The tested setup runs Blood 0.0.28 and Clang 23 with matching LLD on CachyOS x86-64. Install Python 3 with Pillow (WebP support), Git, curl, Rust 1.87 or newer with Cargo, libclang, pkg-config and development headers for the libraries listed in the [main README](../README.md#quick-start). Make generates a local Blood manifest under `.build/blood/` from pkg-config. The first build downloads the `pkg/ui` sources of Blood 0.0.28 and checksum-verified wgpu-native 29.0.1.1 sources, then compiles wgpu-native once. This local build reserves graphics memory in small blocks, which lowers use from about 205 to 29 MB on the test machine, and contains only Vulkan. Use `make BLOOD_SOURCE=PATH` for an existing Blood checkout and `WGPU_SOURCES=DIR` for a directory with the two archives named in `tools/pkgui.sh`. Set `LUA=lua5.5` if your distribution uses that module name. The tests also need the OpenSSL CLI and dbus-run-session.

```sh
make dev           # Local buds-dev binary
make -j4 check     # Parallel checks
make desktop-test  # Requires Xvfb, libX11, Python, PyGObject and dbus-run-session
make archive-test  # Compare both binary archives to the local installation
make package-xz    # Additional xz archive
make clean         # Remove build output, dist/ and the release archive, keep downloads
make distclean     # Also remove the build cache
```

For packaging, install Arch's base-devel, cargo, clang, curl, git, flatpak, appstream, desktop-file-utils and the dependencies for `make desktop-test`. Ensure GNOME Platform 51 is available from Flathub. The bundle scripts use pacman for library ownership and license records.

```sh
make aur          # Both Arch packages and their PKGBUILD and .SRCINFO files
make appimage     # AppImage with the matching runtime (requires patchelf)
make flatpak      # Standalone bundle for the GNOME runtime
make packages     # All formats, source, release archives and SHA256SUMS
make package-test # Build and test all four packages
```

Artifacts are written to `dist/`. The tests use a temporary home, an isolated Flatpak install, Xvfb and private D-Bus sessions. Each package must match the native demo status, open its desktop UI, change the equalizer over D-Bus and exit cleanly. Hardware testing is separate.

The source PKGBUILD builds with the pinned Blood toolchain, `pkg/ui` sources and wgpu-native sources and runs `make check`. The binary PKGBUILD installs the prebuilt executable from the release archive. The AppImage build checks both downloaded tools against pinned SHA-256 values. A changed upstream continuous release requires reviewing and updating the pins.

## Release preparation

1. Build the final artifacts together with `make package-test`. Keep the exact archives used to generate the recipes.
2. For an authorized release, attach `galaxy-buds-blood-0.7.0-source.tar.gz` and `galaxy-buds-blood-linux-x86_64.tar.gz` to the matching GitHub tag `v0.7.0` before submitting either recipe. The local build uses a source cache until those URLs exist.
3. Check both downloaded archives with `makepkg --verifysource` in clean directories. Each directory in `dist/aur/` contains the files for a separate AUR submission.

The Flatpak is a local bundle. Flathub submission would require a separately reviewed source build and permissions. Review redistribution permissions for upstream artwork and bundled software before public distribution.
