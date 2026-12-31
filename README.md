# Galaxy Buds Blood

Galaxy Buds Blood is an unofficial Linux-only rewrite of [GalaxyBudsClient](https://github.com/timschneeb/GalaxyBudsClient) in [Blood](https://github.com/anomalyco/blood). The desktop app and command-line tool run without .NET. The interface uses Blood's own `pkg/ui` toolkit.

Check battery history, adjust noise cancellation and EQ, or change what a tap does. You can automate controls with keyboard shortcuts, D-Bus or Lua. Some models support head tracking and 360° audio through PipeWire.

## Quick start

Download and extract the [Linux x86-64 release](https://github.com/Daniel-Nikoulchine/galaxy-buds-blood/releases/latest). Run these commands from the extracted folder.

```sh
./buds --demo    # Try simulated Buds2 without Bluetooth
./buds           # Open the desktop app
./buds --help    # List CLI commands
```

Open the case and pair your Buds in Linux Bluetooth settings. In the app, select your Buds under **Paired devices**. If the connection fails, close other Buds apps and try again. Your desktop controls audio output.

The app needs a Vulkan driver, Cairo, Fontconfig, FreeType, HarfBuzz, libxkbcommon, libwayland, libxcb, GLib, JSON-GLib, Lua 5.5, libpipewire, libwebp, libbluetooth, and OpenSSL 3 or newer (libcrypto). Lua, libpipewire and OpenSSL are loaded when they are first used. Keep `lib/libwgpu_native.so` next to the program. Start the BlueZ service to connect to your Buds. File dialogs come from the desktop portal; without one the app asks for a path.

See [Linux packages](packaging/README.md) for Arch Linux, AppImage and Flatpak installation, build instructions and sandbox limitations. Local builds may be newer than the published release.

## Compared with the original

Galaxy Buds Blood 0.7.0 starts faster and uses less RAM, CPU time and disk space than GalaxyBudsClient 6.0.0 in every measurement below.

![Bar chart of speed, RAM, CPU load and size for both programs](docs/comparison.svg)

| | GalaxyBudsClient 6.0.0 | Galaxy Buds Blood 0.7.0 | Difference |
|---|---:|---:|---:|
| **Speed** | | | |
| Launch until the window shows content (not connected) | 1.79 s | 0.04 s | 98% less time (43× faster) |
| Launch until the battery level is available | 1.81 s | 0.25 s | 86% less time (7× faster) |
| **RAM** (PSS) | | | |
| Window open | 259 MB | 22 MB | 91% less (12× less) |
| In the background | 212 MB | 3.7 MB | 98% less (58× less) |
| Graphics memory, window open | 73 MB | 25 MB | 66% less (3× less) |
| **CPU load** (share of one core) | | | |
| Window open | 0.77% | 0.004% | 99.4% less (about 180× less) |
| In the background | 0.49% | 0.002% | 99.6% less (over 200× less) |
| Wakeups per second, window open | 178 | 4 | 98% fewer (42× fewer) |
| Wakeups per second, in the background | 127 | 0.2 | 99.8% fewer (over 600× fewer) |
| **Size** | | | |
| Installed program | 173 MB | 8.7 MB | 95% smaller (20× smaller) |
| With files unpacked at first start | 334 MB | 8.7 MB | 97% smaller (38× smaller) |

Measured while connected to Galaxy Buds2, except where noted, on December 31, 2026 on one CachyOS x86-64 PC with an AMD GPU, using fresh profiles in a private gamescope session. Values are medians of three runs with a window and two in the background, or five for the time until the window shows content. Files were already in the disk cache. CPU load and wakeups cover 15 seconds, starting 20 seconds after launch. Response to controls and battery drain of the earbuds were not compared. The original also runs on Windows, macOS and Android.

## Build and test

Use `make dev` for a local `buds-dev` binary and `make -j4 check` for parallel checks.
`make clean` preserves downloaded dependencies. `make distclean` also removes the build cache.
`make package-xz` produces an xz archive alongside the gzip format supported by the release tools.

The build uses a C23 compiler with `#embed` support. The tested setup runs Blood 0.0.28 and Clang 23 with matching LLD on CachyOS x86-64. Install Python 3 with Pillow (WebP support), Git, curl, Rust 1.87 or newer with Cargo, libclang, pkg-config and development headers for the libraries above. Make generates a local Blood manifest under `.build/blood/` from pkg-config. The first build downloads the `pkg/ui` sources of Blood 0.0.28 and checksum-verified wgpu-native 29.0.1.1 sources, then compiles wgpu-native once. This local build reserves graphics memory in small blocks, which lowers use from about 205 to 29 MB on the test machine, and contains only Vulkan. Use `make BLOOD_SOURCE=PATH` for an existing Blood checkout and `WGPU_SOURCES=DIR` for a directory with the two archives named in `tools/pkgui.sh`. Set `LUA=lua5.5` if your distribution uses that module name. The tests also need the OpenSSL CLI and dbus-run-session.

```sh
make
make check
make desktop-test  # Requires Xvfb, libX11, Python, PyGObject and dbus-run-session
make install       # Optional, installs under ~/.local
make uninstall     # Remove installed files and keep user data
make archive-test  # Compare both binary archives to the local installation
make package-test  # Build and test all formats on Arch with packaging dependencies
make clean         # Remove local build output, dist/ and the release archive
```

## Automation

### Lua scripts

Try the included [example](packaging/example.lua) with `./buds --script packaging/example.lua --demo`. To load a script whenever the desktop app starts, save it as a `.lua` file in `$XDG_CONFIG_HOME/galaxy-buds-blood/scripts/` (default `~/.config/galaxy-buds-blood/scripts/`) and restart the app. Up to 16 scripts can run. Remove the file and restart to disable it.

```lua
function on_status(s)
    if s.left and s.left < 20 then print("Left battery", s.left) end
    if s.simulated and s.noise == "anc" then command("ambient") end
end
```

- `on_status(s)` receives changed status fields such as `model`, `left`, `right`, `cradle`, `noise` and `equalizer`. Missing values are nil.
- `on_raw(direction, bytes)` receives binary chunks. `on_packet(direction, id, payload)` receives decoded packets. Direction is `"in"` or `"out"`. Only load trusted scripts because device data can be private.
- `command(name)` queues one action for the desktop app. It returns false when another command is pending. Unknown names raise an error. Use `off`, `anc`, `ambient`, `adaptive`, `ambient-up`, `ambient-down`, `normal`, `bass`, `soft`, `dynamic`, `clear`, `treble`, `noise`, `eq`, `touch`, `edge`, `conversation` or `find`. Remove both earbuds before using `find`.

### D-Bus

Start the desktop app first. Run these commands in another terminal in the same login session. After installation, replace `packaging/buds-control` with `buds-control`.

```sh
packaging/buds-control status
packaging/buds-control noise
packaging/buds-control monitor
```

The session bus service and interface are both `io.github.blood.GalaxyBuds`. The object path is `/StatusNotifierItem`. `Status()` returns a JSON string, `Action(string)` requests an action and `Changed(string)` signals updated JSON. Check status after sending a request to confirm the change.

```sh
gdbus call --session --dest io.github.blood.GalaxyBuds \
  --object-path /StatusNotifierItem --method io.github.blood.GalaxyBuds.Action eq
```

### Keyboard shortcuts

Open **Advanced settings → Keyboard hotkeys**, choose an action, enter a combination such as `SUPER + SHIFT + N` and apply it. Keep the app running. Approve the desktop portal prompt if shown. If your desktop lacks global shortcut support, bind `buds-control noise` in your desktop settings. Hyprland users can also use [the configuration example](packaging/hyprland.conf) or [the Lua example](packaging/hyprland.lua). Avoid assigning the same combination twice.

## Firmware

**Flashing is experimental and untested on hardware.** An incompatible image or interrupted update can permanently disable the earbuds. Keep both earbuds out of your ears, connected and charged to at least 50%.

Both the desktop app and CLI require a detached Ed25519 signature from a signer you trust. No Samsung key or signatures are bundled. Verification establishes that the configured signer approved the exact file. It cannot establish Samsung provenance on its own. Unsigned catalog downloads are blocked too.

1. Obtain the signer's public key through an independently trusted channel. Save it as `trusted.pem` in `$XDG_CONFIG_HOME/galaxy-buds-blood/firmware/` (default `~/.config/galaxy-buds-blood/firmware/`).
2. Run `sha256sum firmware.bin`. Save the signer's raw 64-byte Ed25519 signature over the entire file as `<lowercase-sha256>.sig` in the same directory as the key. The digest only identifies the signature file.
3. Run `./buds --firmware firmware.bin` to check the file offline. A missing or invalid signature blocks installation. The app verifies the bytes again before flashing. If the signer cannot supply a trusted key and signature, use the manufacturer's updater.

## Limitations and safety
- The windows are not visible to screen readers and does not support input methods for text on Wayland, because `pkg/ui` 0.0.28 lacks both on Linux. The command-line tool and D-Bus offer the main controls.
- The windows are always opaque, so the blur setting has no visible effect.
- Available controls depend on your model and firmware. Eight models have recorded status frames. Buds Core, Buds3, Buds3 Pro, Buds3 FE, Buds4 and Buds On have synthetic status tests only. These tests do not establish hardware compatibility.
- **Remove both earbuds before playing the loud find tone.** If Bluetooth disconnects, the app may fail to stop the tone.
- The app keeps battery, wear and noise control history in `$XDG_STATE_HOME/galaxy-buds-blood/` (default `~/.local/state/galaxy-buds-blood/`). When that pair connects and a sample is at least 31 days old, the app trims the file to 30 days. **Settings → Battery statistics** stops the recording but keeps existing files. Delete the CSV files to remove them.

## Credits and license

**Modified December 29, 2026** under the [GNU GPL v3](LICENSE). This Linux rewrite of [GalaxyBudsClient by Tim Schneeberger and contributors](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62) reimplements device management, the protocol and the UI in Blood and adds a CLI. It is independent of Samsung.

The eight test recordings come from `GalaxyBudsClient.Tests/TestData/ExtendedStatusUpdate`. All 95 PNGs are unchanged from [upstream resources](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Resources), including 90 realistic device images, four line drawings and the desktop icon. [Upstream](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62#contributors) credits [@TheLastFrame](https://github.com/TheLastFrame) for the Buds Pro icons. No separate redistribution permission was found for the realistic images. The Android icon credited to Flaticon is excluded.

### Upstream disclaimer

```
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR
THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```
