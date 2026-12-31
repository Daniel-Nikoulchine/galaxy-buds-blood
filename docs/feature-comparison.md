# Galaxy Buds Blood vs GalaxyBudsClient

Comparison of [Blood v0.6.1](https://github.com/Daniel-Nikoulchine/galaxy-buds-blood/tree/39a9c5c09712fd599336e74d059aee30e6d15bf4) with [GalaxyBudsClient at b5906c4f](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/). The upstream reference includes [changes since 6.0.0](https://github.com/timschneeb/GalaxyBudsClient/compare/6.0.0...b5906c4f0346f74a0c8ba65056c89c5225ae1d62), including newer Buds3 decoding.

**Changed since v0.6.1.** The source now stores custom EQ curves per pair, adds a battery history switch with a 30-day limit, reads the sensors of the original Buds and accepts both Buds On ear detection messages. The entries below describe this newer state. None of it has been tested on hardware.

**Verdict for Linux users.** Blood covers the main desktop workflows for all 14 model families at the source level. The most consequential differences are firmware signing requirements, incomplete status decoding and incompatible automation scripts. Linux system audio routing and standalone packet analysis are strong reasons to use Blood. Keep upstream available if you depend on its device-specific settings, C# scripts or other operating systems.

This is a source comparison plus offline replay. No earbuds were connected, no firmware was installed and the upstream GUI was not executed. A visible control, a decoded value, an accepted command and a verified physical effect are four different levels of evidence. No overall percentage is inferred.

## All 22 upstream page view models

Each upstream link opens the original implementation. Blood combines some pages into sections or dialogs. The entries describe reachable functions and differences. See the model tables below for restrictions.

| Original | Blood implementation and differences |
|---|---|
| [Welcome](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/WelcomePageViewModel.cs) | First connection and setup in the app window. Demo mode allows exploration without earbuds. [Source](../src/ui.blood) |
| [Devices](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/DevicesPageViewModel.cs) | Discover and select paired devices, switch and reconnect via BlueZ. Bluetooth pairing and audio profile availability depend on Linux. [Source](../src/devices.blood) |
| [Home](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/HomePageViewModel.cs) | Left, right and case battery, connection, wear and charging indicators, device artwork and navigation. The same artwork does not validate telemetry. [Source](../src/desktop.blood) |
| [NoiseControl](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/NoiseControlPageViewModel.cs) | Off, ANC, ambient, adaptive, single-bud operation, conversation detection and timeout, model-specific strength and environmental controls. [Source](../src/pages.blood) |
| [AmbientCustomize](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/AmbientCustomizePageViewModel.cs) | Volume, extra level, voice focus, separate left/right gain and tone. Buds4 Pro uses frontal voice boost and background attenuation instead of tone. [Source](../src/pages.blood) |
| [Equalizer](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/EqualizerPageViewModel.cs) | Six standard choices including off, balance, adaptive EQ and three custom nine-band slots on compatible models. Upstream stores slots per device. Blood does the same. The first pair to connect adopts the shared bank of older versions. [Source](../src/curves.blood) |
| [Touchpad](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/TouchpadPageViewModel.cs) | Lock, individual gestures, call gestures, edge volume, long-press actions, separate noise cycles and newer swipe/hold variants. Some newer status fields are only preserved or ignored. [Source](../src/commands.blood) |
| [Advanced](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/AdvancedPageViewModel.cs) | Seamless connection, call routing, sidetone, pressure relief, game mode, voice controls and auto pause. Visibility rules differ, especially for game mode. [Source](../src/pages.blood) |
| [BixbyRemap](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/BixbyRemapPageViewModel.cs) | Wake-up control, language selection and local actions. Bixby language is separate from the newer voice-command language. [Source](../src/pages.blood) |
| [Hotkey](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/HotkeyPageViewModel.cs) | Local and global actions with desktop-dependent registration. Portal approval or compositor bindings may be needed. [Source](../src/shortcuts.blood) |
| [FindMyBuds](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/FindMyBudsPageViewModel.cs) | Start, stop and mute either side. Blood blocks ringing when worn or without a known idle bud, attempts to stop after 20 seconds and lacks the upstream wearing-specific command path. [Source](../src/session.blood) |
| [FmmConfig](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/FmmConfigPageViewModel.cs) | SmartThings Find web access, link status, configuration fields and confirmed deletion. The web service handles location. Sensitive identifiers should stay private. [Source](../src/pages.blood) |
| [FitTest](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/FitTestPageViewModel.cs) | Start a fit check and display individual results. Blood uses the same model group as rename. Acoustic accuracy was not tested. [Source](../src/session.blood) |
| [Rename](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/RenamePageViewModel.cs) | Read and change the device name via SMEP on eligible models. Persistence across reconnects and hosts needs hardware. [Source](../src/rename.blood) |
| [SpatialAudio](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/SpatialAudioPageViewModel.cs) | Sensor stream, recentering, demonstration, OSC/OpenTrack and system playback. Blood uses PipeWire on Linux. Upstream system capture targets Windows and macOS. [Source](../src/routing.blood) |
| [BatteryHistory](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/BatteryHistoryPageViewModel.cs) | Per-device timeline with seven ranges, zoom and noise, wear and host overlays. Collection can be turned off and samples expire after 30 days. [Source](../src/chart.blood) |
| [System](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/SystemPageViewModel.cs) | Pairing mode, reset, device details, usage and maintenance links. Availability depends on model. Destructive operations were not exercised. [Source](../src/pages.blood) |
| [SystemInfo](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/SystemInfoPageViewModel.cs) | Versions, protocol revision, addresses, serials, SKUs and sensor readings. Blood displays Celsius. Upstream also supports Fahrenheit. [Source](../src/diagnostics.blood) |
| [UsageReport](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/UsageReportPageViewModel.cs) | Device usage counters and statistics, distinct from locally recorded battery history. No exhaustive comparison of counter meanings on real devices. [Source](../src/extra.blood) |
| [HiddenMode](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/HiddenModePageViewModel.cs) | Hidden AT settings on Buds+, Live and Pro, including serial and UART controls. Read/write effects unverified. [Source](../src/extra.blood) |
| [Firmware](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/FirmwarePageViewModel.cs) | Online catalogue and local binaries, including older versions. Blood requires a trusted detached signature even for downloads. See the installation constraints below. [Source](../src/firmware.blood) |
| [Settings](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/ViewModels/Pages/SettingsPageViewModel.cs) | Language, appearance, tray, popup, startup, playback and integration options. Different desktop backends, privacy controls and developer settings. [Source](../src/settings.blood) |

## Differences outside the page inventory

| Area | Original | Blood |
|---|---|---|
| Platforms | .NET and Avalonia, Windows, Linux, macOS and Android targets | Blood `pkg/ui` with Vulkan on Linux, BlueZ RFCOMM and SDP. No Windows, macOS, Android or WinRT LE Audio backend. [Transport](../src/bluetooth.blood) |
| Distribution | Platform-specific upstream builds | Linux archive, AppImage, Flatpak and Arch packaging. Local packaging does not imply a store listing. [Build](../Makefile) |
| Audio | [System streamer](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Platform/SpatialAudio/SpatialSystemAudioStreamer.cs) with WASAPI or BlackHole | [PipeWire routing](../src/routing.blood) and [native audio](../native/spatial.c) using pw-link with route restoration. This is host processing, separate from earbud firmware flags. |
| Multipoint | Experimental patch mechanism | [Session request](../src/extra.blood) in settings and CLI. No guarantee of persistent dual-host support. |
| Battery data | [Optional collection and 30-day retention](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Utils/BatteryHistoryManager.cs) | [Live changes](../src/desktop.blood) append to [per-address CSV files](../src/storage.blood). Collection can be turned off. Samples older than 30 days are removed when the pair connects. Unlike upstream, turning it off keeps existing files. |
| Appearance | Themes, tray, connection popup and localization | [Settings](../src/settings.blood) include accent, compact sidebar, tray minimum/average battery and popup preview with six positions. 27 locales and custom translations. String coverage was not compared line by line. |
| Startup | Linux integration includes the Flatpak background portal | [Autostart](../src/storage.blood) for regular installations. Disabled in Blood Flatpak. |
| Media and shortcuts | Platform hotkeys, actions and playback integration | [Keyboard bindings](../src/keybindings.blood), portal, Hyprland examples and [buds-control](../packaging/buds-control). Host pause/resume differs from the device setting. |
| CLI | [action, app and device verbs](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Cli/CliHandler.cs) | [Direct options](../src/cli.blood) for JSON status, noise, EQ, rename, multipoint, diagnostics, AT, SMEP, traces, coredumps and firmware. Offline demo, decode, replay and inspection. Existing command lines need migration. |
| D-Bus | [Application and device objects](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Cli/Ipc/Objects) | [Compatibility layer](../src/compat.blood) maps six methods, 19 device properties, AppVersion and 21 actions. [Native service](../src/desktop_dbus.blood) adds Status, Action and Changed. No exhaustive interoperability test. |
| Scripts | [C# scripts](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Scripting/ScriptManager.cs) including raw, message and decoder hooks | [Lua](../src/lua.blood) callbacks on_raw, on_packet and on_status with a bounded command queue. Existing C# scripts and arbitrary decoder extensions need rewriting. |
| Developer tools | [Structured packet inspector](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/Developer/DevToolsView.axaml) and translator tools | [Console](../src/console.blood), [monitor](../src/monitor.blood), send, parse, save, SMEP and redaction. No matching decoded-property grid, per-row CRC/type presentation or translator testing console found. |
| Reporting | Optional crash reporting and community experiments | No matching submission or experiment client identified. Local diagnostics and explicit network features remain. |

### Installation and device safety

The original firmware page checks for low charge below 15% when battery information is available. Blood requires both earbuds out of the ears and at least 50% charged. Its [native checks](../native/firmware.c) and [CLI](../src/main.blood) include image structure, checksums, model compatibility and Ed25519 verification. The SHA-256 digest selects the signature file. Trust depends on the independently obtained public key. No Samsung signing key is bundled. A catalogue entry alone cannot be installed without the corresponding trusted signature. **Hardware flashing remains unverified.** See the [firmware instructions](../README.md#firmware).

### Protocol differences with practical consequences

- The upstream [extended decoder](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Message/Decoder/ExtendedStatusUpdateDecoder.cs) and [Buds3 family tests](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds3Pro) cover additional fields such as command language and version, lighting, double pinch, hearing adjustment and on-device tracking. [Blood status](../src/status.blood#L147) reads a subset. Some fields exist only in the upstream decoder. Their presence does not imply a user-facing switch.
- On Buds On, both implementations send command 27 for automatic channel assignment. The upstream [receiver](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Message/SppMessageReceiver.cs) also accepts option 5 via message 26. [Blood](../src/session.blood) handles both.
- The upstream [game-mode behavior](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Interface/MarkupExtensions/GameModeBehavior.cs) considers SSC capability and sound-sync support. [Blood](../src/pages.blood#L273) uses the reported field and command 133. An exposed switch cannot establish the active codec or lower latency.

## Offline decoder comparison

All eight [local recordings](../tests/fixtures) matched the [upstream files](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/TestData/ExtendedStatusUpdate) byte for byte. Blood's `./buds --decode "Galaxy <model>" <file>` matched revision and left/right battery in all eight, plus case battery, noise mode and EQ where asserted by the original tests. Case 0 and 101 were treated as unavailable and legacy EQ numbers were normalized.

Three more frames were assembled from upstream synthetic payloads with message ID 97 and a CRC. Only revision and left/right battery were checked against those payloads. Case, noise and EQ columns show Blood output, including defaults. Dashes mean unavailable or untested. The last three models without comparable inputs have local synthetic tests only.

| ID | Model | Input | Revision | L/R % | Case % | Noise | EQ |
|---|---|---|---|---|---|---|---|
| 1 | Buds | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds/ExtendedStatusUpdateTests.cs) | 3 | 70/95 | — | off | dynamic |
| 2 | Buds+ | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/BudsPlus/ExtendedStatusUpdateTests.cs) | 13 | 87/84 | — | off | dynamic |
| 3 | Buds Live | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/BudsLive/ExtendedStatusUpdateTests.cs) | 9 | 15/97 | 100 | anc | normal |
| 4 | Buds Pro | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/BudsPro/ExtendedStatusUpdateTests.cs) | 10 | 89/94 | 100 | off | bass |
| 5 | Buds2 | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds2/ExtendedStatusUpdateTests.cs) | 10 | 100/100 | 51 | anc | dynamic |
| 6 | Buds2 Pro | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds2Pro/ExtendedStatusUpdateTests.cs) | 13 | 100/100 | 88 | off | bass |
| 7 | Buds FE | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/BudsFe/ExtendedStatusUpdateTests.cs) | 2 | 58/89 | — | off | normal |
| 8 | Buds Core | Blood synthetic only | — | — | — | — | — |
| 9 | Buds3 | [Upstream synthetic](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds3/ExtendedStatusUpdateTests.cs) | 4 | 100/100 | — | off | normal |
| 10 | Buds3 Pro | [Upstream synthetic](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds3Pro/ExtendedStatusUpdateTests.cs) | 2 | 100/100 | — | off | normal |
| 11 | Buds3 FE | [Upstream synthetic](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds3Fe/ExtendedStatusUpdateTests.cs) | 0 | 100/100 | — | off | normal |
| 12 | Buds4 | Blood synthetic only | — | — | — | — | — |
| 13 | Buds4 Pro | [Capture](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient.Tests/Buds4Pro/ExtendedStatusUpdateTests.cs) | 4 | 70/89 | — | anc | normal |
| 14 | Buds On | Blood synthetic only | — | — | — | — | — |

## All 62 upstream feature flags by model

The middle column lists the **upstream** model IDs from the replay table. A suffix such as 4≥8 means model 4 (Buds Pro) from extended status revision 8. Unlisted models lack that flag. These are protocol revisions, not firmware release numbers. The final column describes the corresponding Blood code. An implementation entry does not certify every revision.

The [14 specifications](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Model/Specifications) contain 403 feature entries, 46 with revision constraints. The table uses the first argument of each rule as in [Supports](https://github.com/timschneeb/GalaxyBudsClient/blob/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Model/Specifications/IDeviceSpec.cs). Upstream can provisionally allow a feature before the revision is known. Its decoder can also expose data outside the UI rules.

**1** Buds · **2** Buds+ · **3** Buds Live · **4** Buds Pro · **5** Buds2 · **6** Buds2 Pro · **7** Buds FE · **8** Buds Core · **9** Buds3 · **10** Buds3 Pro · **11** Buds3 FE · **12** Buds4 · **13** Buds4 Pro · **14** Buds On

| Upstream flag | Upstream model IDs | Blood finding and source |
|---|---|---|
| `SeamlessConnection` | 1≥3, 2≥11, 3≥3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Seamless switching, including legacy revision gates. [Code](../src/status.blood) |
| `AmbientExtraLoud` | 2≥9, 6≥13, 10 | Extra level on Plus, 2 Pro and 3 Pro. [Code](../src/pages.blood) |
| `AmbientVoiceFocus` | 1 | Original Buds voice focus uses command 133. [Code](../src/pages.blood) |
| `AmbientSidetone` | 2≥8, 4≥8, 5≥6, 6≥1, 7, 8, 9, 10, 11, 12, 13 | Equivalent. The upstream rule declares revision 8 for Pro, but its decoder, like Blood, reads the value only from revision 9. [Code](../src/status.blood) |
| `AmbientPassthrough` | 3≥5 | Live pressure relief from revision 5. [Code](../src/pages.blood) |
| `AmbientSound` | 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Ambient mode with legacy commands for Buds and Plus. [Code](../src/cli.blood) |
| `Anc` | 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Separate Live ANC command and combined controls elsewhere. [Code](../src/commands.blood) |
| `NoiseControl` | 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Combined noise selection via command 120. [Code](../src/commands.blood) |
| `NoiseControlModeDualSide` | 4≥8, 5≥5, 6, 7, 8, 9, 10, 11, 12, 13 | Left/right cycles with both legacy and modern payloads. [Code](../src/extra.blood) |
| `NoiseControlAdaptive` | 12, 13 | Adaptive mode and cycle options on 4 and 4 Pro. [Code](../src/pages.blood) |
| `ExtraClearCallSound` | 6≥13 | Call clarity on 2 Pro from revision 13. [Code](../src/status.blood) |
| `BixbyWakeup` | 3≥1, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Difference. Wake-up remap checks reported value without an explicit Live revision 1 gate. [Code](../src/pages.blood) |
| `DetectConversations` | 4, 6, 10, 13 | Conversation detection and 5, 10 or 15 second timeout. [Code](../src/pages.blood) |
| `GamingMode` | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Partial. Game field absent for Pro, FE and Core. On may expose it despite no upstream gaming flag. See SSC caveat. [Code](../src/status.blood) |
| `DoubleTapVolume` | 2, 4≥7, 5≥5, 6, 7, 8, 9, 10, 11 | Edge double-tap volume with model and revision checks. [Code](../src/pages.blood) |
| `CaseBattery` | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Case percentage with unavailable values handled separately. [Code](../src/status.blood) |
| `BatteryType` | 1 | Battery type parsed from message 148. [Code](../src/diagnostics.blood) |
| `Voltage` | 1, 2, 3, 4 | Voltage from message 38, including the double format of the original Buds. [Code](../src/diagnostics.blood) |
| `Current` | 1 | Current from message 38 for the original Buds. [Code](../src/diagnostics.blood) |
| `FragmentedMessages` | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Both parse the fragment flag and buffer split byte streams. No generic reassembly was found in either. Blood skips flagged frames when updating session state. [Code](../src/session.blood) |
| `StereoPan` | 3≥7, 4≥5, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Left/right balance slider. [Code](../src/pages.blood) |
| `FirmwareUpdates` | 2≥8, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Difference. Plus page lacks the explicit revision 8 gate. Installation requires an external signature. [Code](../src/pages.blood) |
| `SpatialSensor` | 3≥9, 4, 5≥10, 6, 9, 10, 12, 13 | Partial. Pro spatial field read only above revision 1. Host tracking depends on actual sensor data. [Code](../src/status.blood) |
| `AmbientCustomize` | 4≥8, 5≥5, 6, 7, 8, 9, 10, 11, 13 | Custom left/right levels and tone or voice boost. [Code](../src/commands.blood) |
| `AmbientCustomizeLegacy` | 4≥8 | Pro uses legacy offsets and five levels. [Code](../src/commands.blood) |
| `NoiseControlsWithOneEarbud` | 4≥8, 5≥3, 6, 7, 8, 9, 10, 11, 12, 13 | Single-earbud toggle with Pro and Buds2 revision checks. [Code](../src/status.blood) |
| `AncNoiseReductionLevels` | 4, 7, 8, 11 | Two sensitivity settings where supported. [Code](../src/pages.blood) |
| `AdvancedTouchLock` | 5≥4, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Individual tap and hold masks. [Code](../src/commands.blood) |
| `AdvancedTouchLockForCalls` | 5≥7, 6≥1, 7, 8, 9, 10, 11, 12, 13, 14 | Answer/end and decline gestures. [Code](../src/commands.blood) |
| `AdvancedTouchLockSwipe` | 12, 13 | Swipe bit and preservation of quick-launch data. [Code](../src/commands.blood) |
| `CallPathControl` | 2≥13, 3≥8, 4≥10, 5≥7, 6≥1, 7, 8, 9, 10, 11, 12, 13, 14 | In-ear routing for calls, including inverted wire values. [Code](../src/status.blood) |
| `ChargingState` | 5≥10, 6≥11, 7, 8, 9, 10, 11, 12, 13, 14 | Charging flags from short and extended updates. Different revision checks on the short path. [Code](../src/status.blood) |
| `FmgRingWhileWearing` | 5≥9, 6≥4, 7, 8, 9, 10, 11, 12, 13, 14 | Restricted. No wearing-specific ring request, and ringing is blocked while worn. [Code](../src/session.blood) |
| `LegacyAmbientSoundVolumeLevels` | 1 | Five legacy volume labels. [Code](../src/pages.blood) |
| `BuildInfo` | 1, 2, 3, 4 | Build text and model-specific version decoding. [Code](../src/diagnostics.blood) |
| `GearFitTest` | 5, 6, 7, 8, 9, 10, 11, 12, 13 | Left and right fit results from message 158. [Code](../src/diagnostics.blood) |
| `DebugSku` | 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Left and optional right SKU from message 34. [Code](../src/diagnostics.blood) |
| `PairingMode` | 1, 2, 3, 4, 5, 9, 12 | Pairing command limited to the seven listed models. [Code](../src/session.blood) |
| `AmbientSoundVolume` | 1, 2, 3, 4, 5, 9, 12, 13 | Difference. Slider visibility uses reported ambient data. Live returns early and some additional models can expose it. [Code](../src/pages.blood) |
| `AutoAdjustSound` | 6≥3, 10, 13 | Decoder gap only. Blood does not read this value. Upstream decodes it but offers no switch in its interface. [Code](../src/status.blood) |
| `HeadTracking` | 6≥8, 10, 13 | Partial. Host orientation tracking exists. Separate device tracking state is incompletely decoded. [Code](../src/tracking.blood) |
| `CradleSerialNumber` | 6, 10, 13 | Case version and serial from message 205. [Code](../src/diagnostics.blood) |
| `SppLegacyMessageHeader` | 1 | Original Buds framing, covered by replay. [Code](../src/protocol.blood) |
| `DeviceColor` | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Left/right color identifiers, preferring right when present. [Code](../src/status.blood) |
| `Rename` | 5, 6, 7, 8, 9, 10, 11, 12, 13 | SMEP rename workflow. [Code](../src/rename.blood) |
| `SmartThingsFind` | 2≥12, 3≥4, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Link details, browser and deletion with Plus and Live revision gates. [Code](../src/pages.blood) |
| `UsageReport` | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 | Legacy and modern counters, metering and usage views. [Code](../src/extra.blood) |
| `HotCommandLanguageUpdate` | 9≥2, 10≥2, 12≥2, 13≥2, 14 | Decoder gap only. Upstream uses this flag to parse status fields, not to offer a setting. Bixby language is a different field. [Code](../src/status.blood) |
| `HiddenAtMode` | 2, 3, 4 | Hidden settings limited to Plus, Live and Pro. [Code](../src/commands.blood) |
| `CustomEqualizer` | 9, 10, 11, 12, 13, 14 | Nine bands and three slots, stored per device. [Code](../src/curves.blood) |
| `AdaptiveVolume` | 12, 13 | Adaptive volume on the 4 family. Upstream also decodes a Buds3 field outside this rule. [Code](../src/pages.blood) |
| `SirenDetect` | 12, 13 | Siren detection on the 4 family. [Code](../src/pages.blood) |
| `AutoPauseResume` | 12, 13, 14 | Device setting for 4, 4 Pro and On. Upstream decodes additional Buds3 status. [Code](../src/pages.blood) |
| `AdaptiveEq` | 12, 13 | Adaptive EQ on 4 and 4 Pro. [Code](../src/pages.blood) |
| `TouchpadLock` | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 | Master lock plus individual controls on newer models. [Code](../src/pages.blood) |
| `AdjustSoundSync` | 2, 3, 5, 6, 9, 10, 11, 12, 13, 14 | Partial. Sound sync is presented as game mode without equivalent SSC handling. [Code](../src/pages.blood) |
| `LoudSoundReduction` | 13 | Reduction toggle preserves the response field. [Code](../src/pages.blood) |
| `AncLevelSlider` | 13 | Five ANC levels on 4 Pro. [Code](../src/pages.blood) |
| `VoiceCommands` | 13, 14 | Partial. Enable switch on 4 Pro and On. Voice language and version are incomplete. [Code](../src/pages.blood) |
| `AmbientVoiceBoost` | 13 | Frontal voice boost and 15 background reduction positions. [Code](../src/pages.blood) |
| `AutomaticEarDetection` | 14 | Automatic left/right assignment with both notification formats. [Code](../src/session.blood) |
| `TouchHoldVolume` | 14 | On volume hold sends paired values via command 146. [Code](../src/pages.blood) |

## Recommended acceptance checks

1. Switch between two pairs with distinct EQ banks and confirm persistence per address. Test the history switch and the 30-day limit during normal use.
2. Port the complete Buds3 family assertions, and boundary tests immediately below and at each revision limit.
3. Obtain recordings for Core, 3, 3 Pro, 3 FE, 4 and On. For each device verify state after a write, reconnect and a change made from another host.
4. Verify PipeWire route restoration, portal shortcuts, D-Bus clients and Linux desktop startup in each packaging format.
5. Keep firmware installation experimental pending a trusted signing source and controlled hardware validation with recovery capability.

