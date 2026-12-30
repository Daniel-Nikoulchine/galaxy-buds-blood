# Galaxy Buds Blood

An unofficial, **Linux-only** rewrite of [GalaxyBudsClient](https://github.com/timschneeb/GalaxyBudsClient) in [Blood](https://github.com/anomalyco/blood). The GTK 4 desktop app and CLI share the same device and protocol code. Small C bindings handle native integration. No .NET runtime is required.

Check battery levels and history, adjust noise cancellation and EQ, customize touch controls, or automate actions with keyboard shortcuts, D-Bus and Lua. Supported models also offer head tracking and 360° audio through PipeWire.

## Quick start

Download and extract the [Linux x86-64 release](https://github.com/Daniel-Nikoulchine/galaxy-buds-blood/releases/latest). Open a terminal in the extracted folder and run one of these commands.

```sh
./buds --demo    # Try simulated Buds2 without Bluetooth
./buds           # Open the desktop app
./buds --help    # List CLI commands
```

Pair your Buds in Linux Bluetooth settings, open the case and select **Paired devices** in the app. Close other Buds clients if the connection fails. Your desktop still controls audio output.

**Runtime dependencies** include GTK 4.10+, GLib, JSON-GLib, Lua 5.5, libpipewire, libbluetooth and gtk4-layer-shell. Real devices also require the BlueZ service.

## Build and test

Tested on CachyOS x86-64 with Blood 0.0.25 and Clang 23. Use a C23 compiler with `#embed` support. Outside Arch Linux, you may need to adjust the GLib and Graphene include paths in `package.blood`.

```sh
make
make check
make desktop-test  # Requires Xvfb, Python, PyGObject and dbus-run-session
make install       # Optional, installs under ~/.local
```

## Limitations and safety

- Features vary by model and firmware. Tests cover recordings from eight models and simulated devices. Hardware testing is limited.
- **Remove both earbuds before playing the loud find tone.** A lost connection can prevent the stop command from reaching them.
- **Firmware flashing is experimental and untested on hardware.** File checks cannot verify authenticity. An incorrect or interrupted update can permanently disable your Buds.
- Run only trusted Lua scripts. The sandbox does not guarantee isolation.
- Battery and wear history stays in `$XDG_STATE_HOME/galaxy-buds-blood/` (default `~/.local/state/galaxy-buds-blood/`) until you delete it.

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
