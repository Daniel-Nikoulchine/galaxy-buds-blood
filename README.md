# Galaxy Buds für Linux in Blood

Inoffizieller Linux-Client auf Basis von [GalaxyBudsClient](https://github.com/timschneeb/GalaxyBudsClient), neu geschrieben in [Blood](https://github.com/anomalyco/blood). Die Desktop-App und die Kommandozeile teilen sich die Protokoll- und Geräteverwaltung. Die GTK-4-Oberfläche ist direkt in Blood über FFI umgesetzt. Kleine C-Statushalter und Callback-Brücken bleiben für BlueZ, D-Bus, Lua, den Echtzeitfilter für PipeWire und eingebettete Bilddaten. Die App läuft ohne .NET.

## Start

Das Linux-Archiv enthält die ausführbare Datei `buds` für x86-64 und den zugehörigen Quellcode. In einem Terminal im entpackten Verzeichnis starten.

```sh
./buds --demo
./buds
```

Die Demo verwendet simulierte Buds2 und sendet keine Bluetooth-Befehle. Im normalen Modus zeigt die App gekoppelte Geräte. Kopple die Buds bei Bedarf in den Bluetooth-Einstellungen, öffne das Etui und wähle das Gerät unter **Gekoppelte Geräte** aus. Danach verbindet sich die App beim Start von selbst. Andere Buds-Apps können den Steuerkanal belegen. Die Audioausgabe verwaltet weiterhin der Desktop.

## Funktionen

Die Seiten enthalten dieselben Einträge in derselben Reihenfolge wie das Original. Eigene Zusätze wie kompaktes Layout, Tray-Klicks und die D-Bus-Schnittstelle des Originals stehen unter **Einstellungen → Entwickleroptionen**.

- Links, rechts und Ladeetui mit Ladestand, Tragezustand und bis zu 256 Änderungen pro Verbindung.
- Geräuschunterdrückung, Umgebungsgeräusche, individuelle Lautstärke, Balance, fünf EQ-Voreinstellungen und Normalmodus. Modelle mit eigenem Equalizer bieten zusätzlich neun Bänder von 63 Hz bis 16 kHz.
- Touchsperre, einzelne Gesten, langes Drücken, Anrufoptionen und Gerätewechsel.
- Diagnose mit Firmware, Produktkennung, Temperatur, Spannung, Strom, Selbsttest und Passtest, soweit vom Gerät bereitgestellt.
- SmartThings-Find-Status, Nutzungsbericht, Kopplungsmodus und Werkseinstellungen. Zurücksetzen und Löschen von Ortungsdaten verlangen eine zweite Bestätigung.
- Akkudiagramm mit Zoom, Verschieben, Zeit- und Ladungsmessung sowie Einblendungen für Geräuschmodus, Tragestatus und verbundenen Ohrhörer.
- Firmware-Katalog mit Download, Paketmonitor mit Mitschnitten und eigenen Nachrichten. Buds+, Live und Pro bieten zusätzlich die Seiten des versteckten Modus.
- Verbindungs-Popup mit sechs Positionen und kompakter Ansicht oder wahlweise eine Desktop-Benachrichtigung.
- Gerätebilder in der gemeldeten Farbe oder einer selbst gewählten, wahlweise schlichte Symbole. Unbekannte Geräte lassen sich unter **Gekoppelte Geräte → Neu** von Hand zuordnen.
- 27 Sprachen, helles Design, Akzentfarben, kompaktes Layout, ausblendbare Seitenleiste, durchscheinender Hintergrund und Fahrenheit unter **Einstellungen**. Die Unschärfe hinter dem Fenster übernimmt der Compositor.
- Suchton. **Vorher beide Ohrhörer ablegen.** Die App fordert den Stopp nach 20 Sekunden, bei erkanntem Tragen und beim regulären Trennen an. Bei Verbindungsverlust kann der Stoppbefehl ausbleiben.

Die Bedienelemente hängen vom Modell und der gemeldeten Protokollrevision ab. Die Desktop-App schreibt Änderungen am Akkustand und Tragezustand mit Unix-Zeitstempel unter `$XDG_STATE_HOME/galaxy-buds-blood/<Bluetooth-Adresse>.csv`. Standardmäßig liegt das Verzeichnis unter `~/.local/state`. Unbekannte Werte bleiben leer. Eine leere Zeile markiert das Verbindungsende. Die Dateien werden lokal aufbewahrt, bis du sie löschst. **System → Akkustatistik** stellt sie als Diagramm dar. Änderungen, die du an die Buds sendest, können auf dem Gerät erhalten bleiben.

## Kommandozeile

Mit `--status` liest du den aktuellen Gerätestatus einer verbundenen Desktop-App über D-Bus. Ohne aktive Verbindung öffnet die CLI selbst den Steuerkanal. Für direkte Gerätebefehle und die explizite Auswahl mit `--device` trenne zuvor die Desktop-Sitzung. Bei mehreren Geräten wählst du die Nummer aus `--list`.

```sh
./buds --list
./buds --status
./buds --diagnose
./buds --sensor-test
./buds --device 1 --status
./buds --device 1 --noise anc
./buds --device 1 --eq dynamic
./buds --help
```

`--status` und erfolgreiche Änderungen geben JSON aus. Unbekannte Akkustände sind `null`. Der Exitcode ist 0 bei Erfolg, 1 bei einem Verbindungs- oder Datenfehler und 2 bei ungültigen Optionen oder einer uneindeutigen Auswahl.

Für Tests ohne Funkverbindung eignen sich die mitgelieferten binären SPP-Aufzeichnungen. `--decode` gibt den letzten Status als JSON aus. `--replay` öffnet ihn in einer interaktiven Demo.

```sh
./buds --demo --noise ambient
./buds --decode "Galaxy Buds2" tests/fixtures/Buds2_rev10.bin
./buds --replay "Galaxy Buds4 Pro" tests/fixtures/Buds4Pro_rev4.bin
```

## Desktop, Skripte und Tastenkürzel

**Mit Systemstart starten** legt einen XDG-Menüeintrag mit dem absoluten Pfad der gerade laufenden Datei an. Die Option `--start` verbindet beim Start ein eindeutig erkanntes Gerät. Nach einem Verbindungsfehler versucht die App es nach 15 Sekunden erneut. `buds-control disconnect` beendet die Wiederholungen.

Bei einem aktiven StatusNotifierWatcher lässt sich die App im Tray ausblenden. Ein Klick zeigt sie wieder an. Ein Mittelklick wechselt den Geräuschmodus. Skripte können die laufende App über den D-Bus der Benutzersitzung steuern. Die Schnittstelle heißt `io.github.blood.GalaxyBuds` und liegt unter `/StatusNotifierItem`. Die Methoden sind `Status()` für JSON und `Action(string)` zum Auslösen einer Aktion. Das Signal `Changed` meldet Statusänderungen. Eine erfolgreiche Methodenrückgabe bestätigt die Annahme der Aktion, die Geräteantwort folgt separat.

```sh
packaging/buds-control status
packaging/buds-control monitor
packaging/buds-control noise
packaging/buds-control eq
packaging/buds-control touch
```

Weitere Aktionen sind `show`, `hide`, `connect`, `disconnect`, `quit`, `ambient-up`, `ambient-down`, `anc-level`, `find`, `edge`, `conversation`, `one-earbud`, `pair`, `battery`, `toggle`, `ambient`, `anc`, `eq-toggle`, `find-start`, `find-stop`, `play-pause`, `play`, `pause`, `next` und `previous`. `find` startet den lauten Suchton ohne Rückfrage, aber nur bei abgelegten Ohrhörern, und stoppt ihn beim nächsten Aufruf. Nach der Installation ist `buds-control` im Suchpfad verfügbar. Wer Tastenkürzel lieber fest in Hyprland einträgt, findet Vorlagen in `packaging/hyprland.lua` und für ältere Konfigurationen in `packaging/hyprland.conf`. Das Installationsziel bearbeitet keine vorhandene Desktop-Konfiguration.

Langes Drücken belegst du unter **Touchpad**, Bixby unter **Erweiterte Einstellungen** und die Tray-Klicks unter **Einstellungen → Entwickleroptionen** mit Buds-Funktionen, Medientasten, einem Programm oder einer Tastenkombination. Letztere löst `wtype` unter Wayland oder `xdotool` unter X11 aus. Für langes Drücken wähle dort **Benutzerdefinierte Aktion …**. Medienbefehle gehen über MPRIS an den laufenden Player. Tastenkürzel verwaltest du unter **Erweiterte Einstellungen → Tastaturabkürzungen**. Mit **Global aktiv, solange die App läuft** gelten sie überall. Unter Hyprland trägt die App sie zur Laufzeit ein, überspringt belegte Kombinationen und entfernt sie beim Beenden. Andere Desktops brauchen das Portal `GlobalShortcuts`. Zusätzlich schreibt der Editor `~/.config/galaxy-buds-blood/keys.lua` zum Einbinden von Hand.

**D-Bus-Schnittstelle des Originals** stellt `me.timschneeberger.GalaxyBudsClient` mit denselben Objekten, Methoden und Eigenschaften bereit, etwa für vorhandene Widgets und Skripte. Die Option ist ab Werk aus, weil das Original nicht startet, solange der Name belegt ist.

## Sprachen

Deutsch und Englisch sind vollständig. Die Texte der übrigen 25 Sprachen stammen aus dem Original und decken je nach Sprache rund 70 bis 210 der etwa 395 Texte ab. Der Rest erscheint auf Englisch. Mit der Sprache **Eigene** liest die App `~/.config/galaxy-buds-blood/language.tsv`, je Zeile deutscher Text, Tabulator, Übersetzung. `tools/languages.py` erzeugt die mitgelieferte Tabelle aus dem Original.

## Lua-Skripte

```sh
./buds --script packaging/example.lua --demo
./buds --script packaging/example.lua --decode "Galaxy Buds2" tests/fixtures/Buds2_rev10.bin
```

`--script DATEI` steht vor den übrigen Optionen. Die Desktop-App lädt außerdem alle Dateien aus `~/.config/galaxy-buds-blood/scripts/*.lua`. Mit `--start` verbindet sich die App bei genau einem erkannten Gerät automatisch. Verwende nur vertrauenswürdige Skripte. Die eingeschränkten Lua-Bibliotheken und das Limit von 200.000 Lua-Anweisungen je Aufruf bieten keine sichere Isolation. Bei einem Lua-Fehler deaktiviert die App das Skript.

- `on_status(s)` erhält Änderungen als Tabelle mit den Feldern der JSON-Ausgabe. Ohne Gerät kann sie leer sein.
- `on_raw(direction, data)` erhält binäre Datenblöcke und `on_packet(direction, id, payload)` einzelne Pakete. Die Richtung ist `in` oder `out`.
- In der Desktop-App nimmt `command(name)` eine Aktion an und liefert bei belegter Warteschlange `false`. Möglich sind `noise`, `eq`, `touch`, `ambient-up`, `ambient-down`, `find`, `edge`, `conversation`, die Geräuschmodi und die EQ-Profile aus `--help`. Die App wartet zwischen Skriptbefehlen mindestens 500 ms. Die Annahme bestätigt noch keine Ausführung am Gerät.

## Räumliches Audio

Unter **Erweiterte Einstellungen** können geeignete Modelle das 360°-Flag ändern und den Bewegungssensor aktivieren. Der Client empfängt Quaternionen, sendet alle zwei Sekunden ein Lebenszeichen und bietet eine Zentrierung. Während der Erfassung stellt er den Stereo-Filter `buds-spatial` in PipeWire bereit. **Aktive Wiedergabe automatisch mit PipeWire verbinden** leitet laufende Stereo-Streams über den Filter und stellt die Verbindungen beim Stoppen wieder her. Von Hand geht es ebenso. Verbinde dazu die Wiedergabequelle mit `in_L` und `in_R` und die Ausgänge `out_L` und `out_R` mit dem Kopfhörerausgang, beispielsweise in einem PipeWire-Patchbay. Eine parallele Direktverbindung würde den Ton verdoppeln. Die App verändert die Standardausgabe nicht. Der Filter folgt dem Original mit zwei virtuellen Lautsprechern, Laufzeitunterschied, Kopfabschattung und frühen Reflexionen. Breite und Raumklang sind einstellbar, eine 360°-Demo spielt ohne Kopfsensor.

Auf Wunsch sendet die App die Kopfposition an diesen Rechner: als OSC an UDP-Port 9000 (`/spatial/ypr` in Grad und `/spatial/quaternion`) und im OpenTrack-Format an UDP-Port 4242.

## Gerätedienst und Firmware

In der Geräteauswahl öffnen **Umbenennen** und **Firmware** die jeweiligen Dialoge. Die App prüft die gewählte Firmwaredatei vor der separaten Bestätigung. Für die Diagnose im Terminal liest `--diagnose` die verfügbaren Gerätedaten. Sind Spannung und Strom gemeinsam null, werden sie als fehlende Werte behandelt. `--sensor-test` fragt kurzfristig die Kopfposition ab und versucht anschließend, die ursprüngliche Einstellung wiederherzustellen.

```sh
./buds --inspect tests/fixtures/Buds2_rev10.bin
./buds --device 1 --rename "Meine Buds"
./buds --firmware firmware.bin
```

**Protokolle** in der Geräteauswahl speichert Trace oder Core-Dump als Datei. Im Terminal geht das mit `--trace` und `--coredump`. Bei Buds+, Buds Live und Buds Pro öffnet **System → Versteckter Modus** Seriennummer, Geräte-ID, Produktkennung, Bluetooth-Adressen, UART, Energie und ein AT-Terminal. Werte lassen sich erst nach dem Lesen und einer zweiten Bestätigung schreiben. Im Terminal heißt die Option `--at`. Der Paketmonitor sendet beliebige Nachrichten über SPP oder SMEP. `F012` liest den UART-Status. Andere Kommandos können Gerätedaten dauerhaft ändern.

`--inspect` listet Paket-IDs, Fragmente und Nutzdaten auf. `--rename` schreibt über SMEP, nachdem das Gerät seine maximale Namenslänge gemeldet hat. Für die spätere Erkennung merkt sich der Client die Modellzuordnung im lokalen Zustandsverzeichnis.

**Experimentell und nicht an Hardware getestet.** `--firmware` prüft eine lokale FOTA-Datei offline. Die Prüfung umfasst Tabellenformat, Größe, Segmentgrenzen, Segment-CRC und Modellkennung. Sie bestätigt weder Herkunft noch Signatur oder zulässige Versionsfolge. Verwende nur vertrauenswürdige Firmware für das genaue Modell. Eine falsche oder unterbrochene Installation kann das Gerät unbrauchbar machen.

Der Schreibbefehl lautet `./buds --device NUMMER --flash DATEI --confirm`. Er prüft zusätzlich die Modellangabe des verbundenen Geräts und verlangt zwei abgelegte Ohrhörer mit jeweils mindestens 50 Prozent Ladung. Der **Katalog** in der Geräteauswahl lädt Firmware von `fw.timschneeberger.me` in den lokalen Cache. Installiert wird dabei nichts. Für eine ältere Version gilt der gleiche Ablauf, soweit das Gerät sie akzeptiert. Die Übertragungsbestätigung belegt noch keine erfolgreiche Installation. Nach dem Neustart die Firmware in der Diagnose prüfen.

## Aufbau

Blood übernimmt das Buds-Protokoll, die Geräteverwaltung und die Bedienlogik für die Kommandozeile und den Desktop. Auch die GTK-4-Oberfläche mit Fenstern, Dialogen, Diagrammen, Popup, Konsole und Einstellungen liegt in `src/` und spricht GTK, GLib, Gdk und Cairo direkt über FFI an. Dazu kommen Einstellungen, Farbschemata, Übersetzungslogik, Tastenkürzel, Paketmonitor, Firmwareauswahl, BlueZ-Anbindung, Tray-D-Bus, Lua-Steuerung, die Kopf-Tracking-Anzeige und die Auswertung des Akkuverlaufs. Für 360-Audio berechnet Blood die Kopfhaltung, erzeugt OSC- und OpenTrack-Pakete und steuert die Audioverbindungen über `pw-link`.

In `native/` bleiben nur kleine Statushalter, Datentabellen und Callback-Brücken für die C-Abi-Exporte, die dynamische Sprachdatei, die eingebetteten Sprach- und Bilddaten, die Lua-Laufzeit, den Echtzeitfilter und die Wiedergabe von PipeWire sowie einige GLib-Aufrufe mit variablen Argumenten oder Zeiger-Ausgabeparametern. Die Schnittstellen sind in Blood als `extern service` und `@export` deklariert.

## Bauen und prüfen

Entwickelt unter CachyOS auf x86-64 mit Blood 0.0.25, Clang 23, GTK 4.24 und BlueZ 5.88. Die Include-Pfade in `package.blood` folgen Arch Linux. Andere Distributionen können abweichende Pfade für GLib und Graphene haben. Der C-Compiler muss C23 mit `#embed` unterstützen. Für die Laufzeit werden GTK 4 ab 4.10, GLib, JSON-GLib, Lua 5.5, libpipewire, libbluetooth sowie gtk4-layer-shell benötigt, für den Gerätezugriff zusätzlich der BlueZ-Dienst.

```sh
make check
make desktop-test
blood test --asan
make
./buds --demo
```

Für den Desktop-Test werden Xvfb, Python mit PyGObject und dbus-run-session benötigt. Er nutzt eine private Sitzung mit simuliertem Tray.

Optional installiert `make install` das Programm als `galaxy-buds-blood` sowie Icon und Menüeintrag unter `~/.local`. Dafür muss `~/.local/bin` im Suchpfad des Desktops stehen. `make package` erstellt das Linux-Archiv.

## Stand und Grenzen

Die Erkennung nutzt den von BlueZ gemeldeten Gerätenamen. Sie kennt Galaxy Buds, Buds+, Live, Pro, Buds2, Buds2 Pro, FE, Core, Buds3, Buds3 Pro, Buds3 FE, Buds4, Buds4 Pro und Buds On. Abweichende Namen können die Zuordnung verhindern. Die Kompatibilität aller Modelle und Firmwareversionen ist offen.

Die Tests lesen Originalpakete für Buds, Buds+, Live, Pro, Buds2, Buds2 Pro, FE und Buds4 Pro. Ein simulierter Kommunikationspartner prüft Verbindungsaufbau, Teilpakete, Befehle, Antworten, Zeitüberschreitungen und Abbruch. Mit Galaxy Buds2 (Protokollrevision 11, R177XXU0AYF1) wurden unter Linux Status, Gerätekennung, Temperaturen und Kopfbewegungsdaten gelesen. Die Ohrhörer bestätigten das erneute Setzen des aktiven EQ-Profils Normal. Auch der Statusabruf bei geöffneter App wurde geprüft.

Die Linux-Version unterstützt Lua-Skripte. Vorhandene C#-Skripte müssen portiert werden. Bewusst weggelassen sind der App-Updater sowie Absturzberichte und Datenspenden an die Entwickler des Originals. Das Popup braucht einen Compositor mit Layer-Shell, sonst erscheint eine Benachrichtigung. Der versteckte Modus ist nur gegen simulierte Antworten geprüft. Firmwareübertragung, Umbenennen, Suchton und Passtest wurden am realen Gerät nicht ausgeführt. Die akustische Wirkung des PipeWire-Filters wurde nicht überprüft.

## Herkunft und Lizenz

**Geänderte Fassung vom 29. Dezember 2026.** Galaxy Buds Blood basiert auf [GalaxyBudsClient von Tim Schneeberger und Mitwirkenden](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62) und steht unter der [GNU GPL Version 3](LICENSE). Für Linux wurden die Geräteverwaltung, das Protokoll und die GTK-4-Oberfläche in Blood neu umgesetzt und eine Kommandozeile sowie kleine C-Anbindungen für BlueZ, D-Bus, Lua und PipeWire ergänzt. Das Projekt ist unabhängig von Samsung.

Protokoll und Modellregeln basieren auf dem verlinkten Stand. Die acht Testaufzeichnungen stammen aus `GalaxyBudsClient.Tests/TestData/ExtendedStatusUpdate`.

### Grafiken

Die 95 PNG-Dateien wurden unverändert aus [GalaxyBudsClient/Resources](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62/GalaxyBudsClient/Resources) übernommen.

| Lokale Dateien | Original unter `Resources/` |
| --- | --- |
| 90 Gerätebilder in `assets/Buds*.png` | `Device/Realistic/` |
| Vier Zeichnungen in `assets/line/` | `Device/` |
| Desktop-Icon `assets/icon.png` | `icon.png` |

Das [Originalprojekt](https://github.com/timschneeb/GalaxyBudsClient/tree/b5906c4f0346f74a0c8ba65056c89c5225ae1d62#contributors) nennt [@TheLastFrame](https://github.com/TheLastFrame) für die Buds-Pro-Icons. Der dortige Flaticon-Hinweis gilt für das Android-Icon, das diese Distribution nicht enthält. Das Originalprojekt nennt die GPLv3 als Projektlizenz. Eine gesonderte Freigabe für die Weitergabe der realistischen Gerätebilder ist in den geprüften Quellen nicht dokumentiert.

### Haftungsausschluss des Originalprojekts

```
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR
THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```
