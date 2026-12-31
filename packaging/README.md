# Linux packages

All packages are for x86-64. Download them from the [latest release](https://github.com/Daniel-Nikoulchine/galaxy-buds-blood/releases/latest) and run the commands in the download folder. With all release files present, `sha256sum -c SHA256SUMS` checks them.

## Install

### Arch Linux

```sh
sudo pacman -U ./galaxy-buds-blood-bin-0.7.0-1-x86_64.pkg.tar.zst
galaxy-buds-blood --demo
```

The package without `-bin` was compiled from source and installs the same files.

### AppImage

```sh
chmod +x galaxy-buds-blood-0.7.0-x86_64.AppImage
./galaxy-buds-blood-0.7.0-x86_64.AppImage --demo
```

Requires glibc 2.44 or newer. Use Flatpak on older systems. The image uses the host's Vulkan driver, BlueZ and D-Bus, OpenSSL for firmware verification, and libpipewire and `pw-link` for spatial audio. If mounting is unavailable, add `--appimage-extract-and-run`. Keep the file at a stable path if you enable autostart.

### Flatpak

```sh
flatpak install --user ./galaxy-buds-blood-0.7.0-x86_64.flatpak
flatpak run io.github.Daniel_Nikoulchine.GalaxyBudsBlood --demo
flatpak run --command=buds-control io.github.Daniel_Nikoulchine.GalaxyBudsBlood status
```

- The bundle uses GNOME Platform 51.
- Configuration, Lua scripts and firmware trust files are in `~/.var/app/io.github.Daniel_Nikoulchine.GalaxyBudsBlood/config/galaxy-buds-blood/`.
- For autostart, add `flatpak run io.github.Daniel_Nikoulchine.GalaxyBudsBlood --start` to your desktop's startup settings.
- The sandbox allows Bluetooth, network, PipeWire and session bus access, but no general access to your home directory. Host commands such as `hyprctl` do not work inside it, so configure those shortcuts on the host.

## Build and verify

Tested with Blood 0.0.28 and Clang 23 with matching LLD on CachyOS. You need:

- a C23 compiler with `#embed` support, libclang and pkg-config
- Rust 1.87 or newer with Cargo, Python 3 with Pillow (WebP support), Git and curl
- development headers for the libraries in the [main README](../README.md#quick-start)
- the OpenSSL CLI and dbus-run-session for the tests

The first build downloads the `pkg/ui` and wgpu-native sources and compiles wgpu-native once. To use local copies, set `BLOOD_SOURCE=PATH` to a Blood checkout and `WGPU_SOURCES=DIR` to a directory with the two archives named in `tools/pkgui.sh`. Set `LUA=lua5.5` if your distribution uses that module name.

```sh
make dev           # Local buds-dev binary
make -j4 check     # Parallel checks
make desktop-test  # Requires Xvfb, libX11, Python, PyGObject and dbus-run-session
make archive-test  # Compare both binary archives to the local installation
make package-xz    # Additional xz archive
make clean         # Remove build output, dist/ and the release archive, keep downloads
make distclean     # Also remove the build cache
```

Packaging runs on Arch Linux or CachyOS as an unprivileged user. It also needs base-devel, flatpak, appstream, desktop-file-utils, patchelf (AppImage), the `make desktop-test` dependencies and GNOME Platform 51 from Flathub. Results are written to `dist/`, nothing is uploaded.

```sh
make aur           # Both Arch packages and their PKGBUILD and .SRCINFO files
make appimage
make flatpak
make packages      # All formats, source, release archives and SHA256SUMS
make package-test  # Build and test all four packages, without hardware
```

The AppImage build checks its downloaded tools against pinned SHA-256 values. If upstream changes them, review and update the pins.

## Release preparation

1. Build everything together with `make package-test` and keep those exact archives, because the AUR recipes contain their checksums.
2. Attach `galaxy-buds-blood-0.7.0-source.tar.gz` and `galaxy-buds-blood-linux-x86_64.tar.gz` to the GitHub tag `v0.7.0` before submitting a recipe.
3. Run `makepkg --verifysource` for both recipes in clean directories. Each directory in `dist/aur/` is a separate AUR submission.

Flathub would require a separately reviewed source build and permissions. Review redistribution permissions for upstream artwork and bundled software before public distribution.
