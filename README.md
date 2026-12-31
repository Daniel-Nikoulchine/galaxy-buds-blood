# Galaxy Buds Blood

An unofficial Linux rewrite of [GalaxyBudsClient](https://github.com/timschneeb/GalaxyBudsClient) in [Blood](https://github.com/anomalyco/blood), with a desktop app and a command-line tool. It runs without .NET.

Check battery history, adjust noise cancellation and EQ, or change what a tap does. Automate controls with keyboard shortcuts, D-Bus or Lua. Some models support head tracking and 360° audio through PipeWire.

## Quick start

Download and extract the [Linux x86-64 release](https://github.com/Daniel-Nikoulchine/galaxy-buds-blood/releases/latest). Run these commands from the extracted folder.

```sh
./buds --demo    # Try simulated Buds2 without Bluetooth
./buds           # Open the desktop app
./buds --help    # List CLI commands
```

Pair your Buds in Linux Bluetooth settings, then select them in the app under **Paired devices**. If the connection fails, close other Buds apps and try again.

For Arch Linux, AppImage and Flatpak, see [Linux packages](packaging/README.md).

**Requirements:** BlueZ, a Vulkan driver, Cairo, Fontconfig, FreeType, HarfBuzz, libxkbcommon, libwayland, libxcb, GLib, JSON-GLib, Lua 5.5, libpipewire, libwebp, libbluetooth and OpenSSL 3 or newer. Keep `lib/libwgpu_native.so` next to the program.

## Compared with the original

![Bar chart comparing GalaxyBudsClient 6.0.0 with Galaxy Buds Blood 0.7.0. Window content: 1.79 s and 0.04 s. Battery level: 1.81 s and 0.25 s. RAM with window open: 259 MB and 22 MB, in the background: 212 MB and 3.7 MB. CPU load with window open: 0.77% and 0.004%, in the background: 0.49% and 0.002%. Installed size: 173 MB and 8.7 MB, with unpacked files: 334 MB and 8.7 MB.](docs/comparison.svg)

Medians of two to five runs on one CachyOS PC with an AMD GPU and files already in the disk cache, December 31, 2026. Connected to Galaxy Buds2, except for the time until the window shows content. RAM is PSS. The original also runs on Windows, macOS and Android.

## Build from source

```sh
make
make check
make install    # Optional, installs under ~/.local
make uninstall  # Keeps user data
```

See [build requirements and other targets](packaging/README.md#build-and-verify).

## Automation

### Lua scripts

Try the [example](packaging/example.lua) with `./buds --script packaging/example.lua --demo`. The desktop app loads up to 16 `.lua` files from `~/.config/galaxy-buds-blood/scripts/` at startup. Only load scripts you trust.

```lua
function on_status(s)
    if s.left and s.left < 20 then print("Left battery", s.left) end
    if s.simulated and s.noise == "anc" then command("ambient") end
end
```

- `on_status(s)` receives changed fields such as `model`, `left`, `right`, `cradle`, `noise` and `equalizer`. Missing values are nil.
- `on_raw(direction, bytes)` and `on_packet(direction, id, payload)` receive device data. Direction is `"in"` or `"out"`.
- `command(name)` queues one action and returns false while another is pending. Names: `off`, `anc`, `ambient`, `adaptive`, `ambient-up`, `ambient-down`, `normal`, `bass`, `soft`, `dynamic`, `clear`, `treble`, `noise`, `eq`, `touch`, `edge`, `conversation`, `find`.

### D-Bus

With the desktop app running (after installation, use `buds-control` without the path):

```sh
packaging/buds-control status
packaging/buds-control noise
packaging/buds-control monitor
```

The service and interface are `io.github.blood.GalaxyBuds`, the object path is `/StatusNotifierItem`. `Status()` returns JSON, `Action(string)` requests an action and `Changed(string)` signals updated JSON.

### Keyboard shortcuts

Set them under **Advanced settings → Keyboard hotkeys** and keep the app running. If your desktop lacks global shortcut support, bind `buds-control noise` in its settings. For Hyprland, see the [configuration](packaging/hyprland.conf) and [Lua](packaging/hyprland.lua) examples.

## Firmware

**Flashing is experimental and untested on hardware.** An incompatible image or interrupted update can permanently disable the earbuds. Keep both earbuds out of your ears, connected and charged to at least 50%.

Installation requires a detached Ed25519 signature from a signer you trust. No Samsung key or signatures are bundled, and unsigned catalog downloads are blocked. A valid signature shows that your signer approved the file, not that it comes from Samsung.

1. Get the signer's public key through a trusted channel. Save it as `~/.config/galaxy-buds-blood/firmware/trusted.pem`.
2. Run `sha256sum firmware.bin`. Save the signer's raw 64-byte signature of the whole file as `<lowercase-sha256>.sig` in the same directory.
3. Run `./buds --firmware firmware.bin` to check the file offline.

Without a trusted key and signature, use the manufacturer's updater.

## Limitations and safety

- **Remove both earbuds before playing the loud find tone.** If Bluetooth disconnects, the app may fail to stop it.
- Screen readers cannot see the windows, and text input methods do not work on Wayland. The command-line tool and D-Bus offer the main controls.
- The windows are always opaque, so the blur setting has no visible effect.
- Controls depend on model and firmware. Buds Core, Buds3, Buds3 Pro, Buds3 FE, Buds4 and Buds On were only tested with synthetic status data.
- Battery, wear and noise control history is stored in `~/.local/state/galaxy-buds-blood/` and trimmed to about 30 days when the Buds connect. **Settings → Battery statistics** stops the recording. Delete the CSV files to remove existing data.

Paths follow `$XDG_CONFIG_HOME` and `$XDG_STATE_HOME` if set.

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
