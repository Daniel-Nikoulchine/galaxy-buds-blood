# Galaxy Buds Blood

Galaxy Buds Blood is an unofficial Linux-only rewrite of [GalaxyBudsClient](https://github.com/timschneeb/GalaxyBudsClient) in [Blood](https://github.com/anomalyco/blood). The GTK 4 app and command-line tool run without .NET.

Check battery history, adjust noise cancellation and EQ, or change what a tap does. You can automate controls with keyboard shortcuts, D-Bus or Lua. Some models support head tracking and 360° audio through PipeWire.

## Quick start

Download and extract the [Linux x86-64 release](https://github.com/Daniel-Nikoulchine/galaxy-buds-blood/releases/latest). Run these commands from the extracted folder.

```sh
./buds --demo    # Try simulated Buds2 without Bluetooth
./buds           # Open the desktop app
./buds --help    # List CLI commands
```

Open the case and pair your Buds in Linux Bluetooth settings. In the app, select your Buds under **Paired devices**. If the connection fails, close other Buds apps and try again. Your desktop controls audio output.

The app needs GTK 4.10+, GLib, JSON-GLib, Lua 5.5, libpipewire, libbluetooth and gtk4-layer-shell. Start the BlueZ service to connect to your Buds.

## Build and test

The build uses a C23 compiler with `#embed` support. The tested setup runs Blood 0.0.25 and Clang 23 on CachyOS x86-64. On other distributions, check the GLib and Graphene include paths in `package.blood`.

```sh
make
make check
make desktop-test  # Requires Xvfb, Python, PyGObject and dbus-run-session
make install       # Optional, installs under ~/.local
```

## Limitations and safety
- Available controls depend on your model and firmware. Tests use simulated devices and recordings from eight models. Hardware testing is limited.
- **Remove both earbuds before playing the loud find tone.** If Bluetooth disconnects, the app may fail to stop the tone.
- **Firmware updates are experimental and untested on hardware.** The app cannot verify authenticity. The wrong firmware or an interrupted update can permanently disable your Buds.
- **Firmware flashing is experimental and untested on hardware.** File checks cannot verify authenticity. An incorrect or interrupted update can permanently disable your Buds.
- The app keeps battery and wear history in `$XDG_STATE_HOME/galaxy-buds-blood/` until you delete it. The default path is `~/.local/state/galaxy-buds-blood/`.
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
