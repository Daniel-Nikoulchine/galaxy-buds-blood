# Festplattenverbrauch am 31.12.2026

Messung auf CachyOS x86-64, Clang und LLD 23.1.7, Blood 0.0.25.
Referenz und Release stammen aus demselben Quellstand. Der Referenzbuild war
bytegleich zur vorherigen Programmdatei. Die neue Datei stimmt per SHA-256
mit der getesteten Variante allopts überein.

## Einzeltests der Programmdatei

Jede Zeile enthält einen eigenen Build. Die Einsparungen sind nicht addierbar.
Die beiden rechten Spalten zeigen Medianzeiten in ms für je 120 zufällig
abwechselnde Prozesse mit `--demo --status` und `--decode "Galaxy Buds2" tests/fixtures/Buds2_rev10.bin`.
Jede Ausgabe wurde mit der Referenz verglichen.

| Variante | Byte | Status | Dekodieren |
|---|---:|---:|---:|
| base, bisherige Release-Optionen | 5023992 | 2,919 | 2,958 |
| gc, ungenutzte Code- und Datensektionen entfernen | 5015784 | 2,960 | 2,982 |
| lld, nur Linkerwechsel | 4916248 | 2,906 | 2,930 |
| icf, LLD mit sicherer Zusammenführung identischer Abschnitte | 4904296 | 2,908 | 2,928 |
| combined, LLD mit gc und icf | 4894360 | 2,908 | 2,935 |
| full, LLD mit LTO und expliziten Bibliotheken | 4834776 | 2,851 | 2,897 |
| allopts, alle Release-Optionen in tools/cc.sh | 4832056 | 2,889 | 2,917 |

LTO brauchte explizite Verweise auf WGPU, XCB, RandR, FreeType und HarfBuzz.
Die sortierten NEEDED-Einträge aus readelf sind unverändert. Der Release-Build
benötigt nun LLD. Entwicklungsbuild und Testcompiler bleiben unverändert.

## Oberfläche

[Rohmessungen](storage.csv) unter Xvfb 1024×768 mit privatem D-Bus, leerem
Konfigurations- und Zustandsverzeichnis pro Start, simulierten Buds2 und
deaktiviertem Systembus. Reihenfolge pro Runde gemischt. Runde 0 jeweils
ausgeschlossen. Zeit bis zum ersten hellen Bildpunkt per Pillow ImageGrab,
PSS aus smaps_rollup nach 250 ms, CPU-Ticks aus /proc/PID/stat nach acht
EQ-Wechseln, EQ-Zeit vom D-Bus-Aufruf bis zum geänderten Status. In Serie 4
350 ms und 16 Wechsel. Nur innerhalb derselben Serie vergleichen, da sich
Parallelbetrieb und gemeinsam genutzte Bibliotheken auf PSS auswirken.

| Serie / Variante | Bild ms | PSS KiB | CPU-Ticks | EQ ms |
|---|---:|---:|---:|---:|
| 1 base | 82,026 | 67406,5 | 13 | 0,594 |
| 1 gc | 80,985 | 67443,5 | 13 | 0,570 |
| 1 lld | 79,485 | 66877,5 | 13 | 0,578 |
| 1 icf | 78,442 | 66885,5 | 13 | 0,552 |
| 1 combined | 78,346 | 67637,5 | 12,5 | 0,555 |
| 2 base | 79,057 | 59032,5 | 13 | 0,564 |
| 2 full | 78,320 | 59436 | 13 | 0,558 |
| 2 combined | 76,994 | 63113,5 | 13 | 0,530 |
| 3 base | 75,796 | 71270,5 | 12,5 | 0,498 |
| 3 allopts | 75,199 | 71149,5 | 12,5 | 0,506 |
| 4 base | 78,309 | 71127 | 13 | 0,469 |
| 4 allopts | 77,263 | 71164 | 13 | 0,465 |

Mediane aus je 12, in Serie 4 je 24 Messungen. EQ und PSS schwanken in
beide Richtungen. Die letzten Screenshots in Serie 4 waren bytegleich
(SHA-256 a00bc87dc83b9454906b2bd58304f81cc419e61e5c4feba47542affb09ff9e77).
Kein Nachweis für die Bildrate auf echter GPU, reale Bluetooth-Geräte oder
die Dauer der Kompilierung. Xvfb meldete fehlendes DRI3.

## Pakete und Arbeitsverzeichnis

| Maßnahme | Einzelbeleg |
|---|---|
| Installation | make install-prebuilt unter temporärem DESTDIR, du -sk von 9132 auf 8944 KiB |
| Binärarchiv ohne Quellbaum | Nur mit altem Programm und minimalen Installationsdateien 5333015 Byte gzip und 4591964 Byte XZ. Final einschließlich README, Paketdokumentation und Lua-Beispiel 9133916 → 5270024 Byte gzip und 8452368 → 4549632 Byte XZ |
| Archivtest | make archive-test entpackt beide Formate und prüft installierte Dateien mit diff -r, ausführbares Hilfsprogramm und Demo-Status |
| AppImage | 13445624 → 13384184 Byte, 26784 KiB altes AppDir entfernt |
| Flatpak | 4940296 Byte final, 10220 KiB Arbeitsverzeichnis und 24764 KiB lokales Export-Repository entfernt |
| Arch aus Quellen | 5031287 → 4975038 Byte, temporäres Quellarchiv nach Bau entfernt |
| Arch aus Binärpaket | 5031142 → 4972790 Byte, temporäres Binärarchiv nach Bau entfernt |
| Fehlerbehandlung | Erzwungener Abbruch mit Code 39 bei make, flatpak und makepkg. Alle drei temporären Paketpfade danach entfernt |
| Compiler-Duplikat | FIDEDUPERANGE über 140098080 Byte, Status 0. Btrfs meldet danach 133,61 MiB geteilt und 0 exklusiv. Beide SHA-256 identisch |
| Release-Kopie | cp --reflink=auto, Btrfs meldet für dist 5,03 MiB geteilt und 0 exklusiv. Auf anderen Dateisystemen ist eine normale Kopie möglich |
| WGPU-Kopie | 4,09 MiB laut Btrfs geteilt. Bibliothek bereits auf Vulkan und WGSL beschränkt, mit LTO und ohne Symbole gebaut |
| Entwicklungsdatei | 9682136 Byte altes buds-dev entfernt. Bei Bedarf mit make dev neu erstellbar |

Der Projektordner belegte vor den Änderungen 581556 KiB laut du -sk.
Btrfs zählt bei du geteilte Blöcke mehrfach. Die Zahlen nicht mit den
Einsparungen durch Blockteilung addieren. Der separate Git-Checkout und
Offline-Caches für Compilerquellen und Paketwerkzeuge bleiben erhalten.

## Verworfene Änderung

90 WebP-Dateien mit method=6, quality=100 und exact=True neu kodiert und
jeweils die kleinere Datei gewählt. Alle RGBA-Werte gleich. 2103276 → 2056618
Byte, aber 39,96 → 40,99 ms CPU-Zeit pro Satz im Median bei je 24 Durchgängen
mit WebPDecodeRGBAInto in ABBA-Reihenfolge. Daher unverändert gelassen.

## Funktionsprüfung

`make -j4 check desktop-test archive-test` erfolgreich, 85 von 85 Blood-Tests
sowie native Prüfungen, Routing, Firmware und Desktop. Anschließend
`make -o buds -j3 package-test` mit dem bereits getesteten Release und lokal
bereitgestelltem, per Paketdatenbank geprüftem patchelf. Alle sieben Prüfsummen
und vier Pakettests bestanden. Jeder Pakettest prüft Demo-Status, Fensterstart,
Equalizer und Beenden. Keine Veröffentlichung oder Systeminstallation.
