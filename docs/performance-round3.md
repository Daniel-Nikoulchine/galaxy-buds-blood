# Performance, dritte Runde vom 31.12.2026

Ausgangspunkt ist der Release nach [Runde 2](storage-round2.md) mit
8.388 KiB installierter Größe. Gemessen auf CachyOS x86-64 mit Clang und
LLD 23.1.7. Die 36 Prüfpunkte tragen die Nummern 94 bis 129 aus der
vorherigen Analyse. Jede Zeile wurde einzeln gegen die Ausgangsversion
untersucht. Nicht jede Untersuchung führt zu einer Änderung.

## Ergebnis

| Messgröße | Vorher | Nachher | Änderung |
|---|---:|---:|---:|
| Fensterstart bis zum ersten sichtbaren Bild | 82,851 ms | 82,021 ms | -0,830 ms |
| RAM im grafischen Test (PSS) | 71.249 KiB | 71.203 KiB | -46 KiB |
| CPU-Ticks im grafischen Test | 12,5 | 12,5 | unverändert |
| Equalizer-Reaktionszeit | 0,471 ms | 0,466 ms | -0,006 ms |
| Bildschirmaufnahme | Hash `690145…` | derselbe Hash | pixelgleich |
| Bilddekodierung, 98 Fälle | 37,930 ms | 33,233 ms | -12,4 % |
| Tray im Leerlauf, 5 s ohne Kopfhörer | 0 CPU-Ticks | 0 CPU-Ticks | unverändert |
| Ausführbare Datei | 4.644.536 Bytes | 4.650.520 Bytes | +5.984 Bytes |
| Installierte Größe | 8.388 KiB | 8.396 KiB | +8 KiB |
| Blood-Tests | 85 | 86 | +1 Test |

Die 16 gewerteten grafischen Messläufe (je acht pro Programm) sind als
[CSV](performance-round3.csv) beigelegt. Lauf 0 war der Aufwärmlauf und
zählt nicht zum Median. Die
Startzeit ist unter Xvfb mit simulierten Kopfhörern gemessen, nicht auf
einer echten GPU und nicht mit Bluetooth-Hardware.

## Einzelprüfungen

| Nr. | Kandidat und Änderung | Entscheidung | Nachweis und Messung |
|---:|---|---|---|
| 94 | Systemdesign auch beim ersten Start asynchron abrufen | Übernommen | `native/theme.c` fragt immer asynchron ab, teilt sich die Sitzungsverbindung und verwirft eine alte Antwort nach einem neueren Signal. `tests/theme.c` misst 8 bis 15 µs bis zur Rückkehr, Grenze 250 ms. Vorher blockierte der erste Start bis zu 1000 ms auf den Portalaufruf. Der Test prüft außerdem, dass eine verspätete dunkle Antwort den Wechsel auf hell nicht überschreibt. |
| 95 | Hyprland-Anfragen vollständig asynchron bearbeiten | Übernommen | `native/hypr.c` führt Anfragen in einem eigenen `GThreadPool` aus. `tests/hypr.py` hält die Antwort auf `j/binds` fest: der Aufruf kehrt sofort zurück, das Ergebnis kommt später über den Mainloop. |
| 96 | Hyprland-Tastenkürzel gesammelt registrieren | Übernommen | Eine `[[BATCH]]`-Anfrage enthält alle neuen Bindungen. Im Test werden zwei Kürzel mit `j/binds` und genau einer Sammelanfrage angemeldet. Fällt eine Bindung auf die ältere Syntax zurück, betrifft das nur diese Bindung. |
| 97 | Nur geänderte Tastenkürzel neu registrieren | Übernommen | Der Worker vergleicht den gewünschten Stand mit dem installierten Stand. Ein unveränderter Stand erzeugt keine Anfrage, eine einzelne Änderung entfernt und setzt nur dieses Kürzel neu. `tests/hypr.py` prüft die Anfragezahlen 2, 2, 6 und 8 für diese Fälle. |
| 98 | Konfigurationsdateien außerhalb des UI-Threads speichern | Übernommen | `native/tools.c` schreibt unveränderliche Textkopien in einem eigenen Thread. Der Mainloop hält weiter allein die `GKeyFile`. `buds_finish_saves` wartet beim Beenden auf den letzten Stand. `tests/tools.c` prüft den gespeicherten Wert in `desktop.ini`. |
| 99 | Mehrere aufeinanderfolgende Einstellungen zusammengefasst speichern | Übernommen | Ein 75-ms-Timer sammelt Änderungen, und höchstens ein neuer Stand wartet auf den Schreiber. Der Test setzt 100 Werte in Folge und findet weiterhin genau einen Timer. Ein gleicher Wert erhöht weder Revision noch Timer. Nach dem Speichern steht der letzte Wert 99 in der Datei. |
| 100 | Vorhandene D-Bus-Verbindungen wiederverwenden | Übernommen | `buds_bus_get` hält je Bus eine Verbindung und gibt jedem Aufrufer eine eigene Referenz. Popup, Tools, Tastenkürzel, Desktop-D-Bus und die Instanzprüfung nutzen sie. Der Test prüft identische Zeiger. 5000 Abfragen dauern stabil 0,257 bis 0,318 ms statt 0,070 bis 0,077 ms, also etwa viermal schneller. Der absolute Gewinn ist mit rund 37 ns je Aufruf klein; der erste Aufruf verbindet weiterhin einmal. |
| 101 | Temporäre Timer und Speicherzuweisungen im Eventloop reduzieren | Übernommen | `buds_timer` liefert direkt eine `GSource`, die auf Ablauf geprüft, zerstört und freigegeben wird, statt `g_timeout_add` mit einer Closure je Wartezeit. Leere Aktionslisten werden nicht mehr kopiert und `report` wird nicht mehr doppelt erzeugt. `tests/window.c` prüft 100 Timer-Lebenszyklen. |
| 102 | Bildpuffer auf tatsächlich benötigte Größe reduzieren | Übernommen | Farbbilder nutzen 320×320×4 = 409.600 Byte, Strichzeichnungen 108×108×4 = 46.656 Byte statt 1.048.576 Byte. Das sind 60,94 % weniger für den Farbpuffer. `tools/artwork.py` lehnt größere Assets ab; alle 90 WebP und vier PNG passen. |
| 103 | Bildpuffer beim Bildwechsel wiederverwenden | Verworfen | `malloc` plus Nullsetzen von 409.600 Byte dauert gemessen etwa 2,6 µs je Aufruf (5,1 ms für 2000). Ein dauerhaft gehaltener Puffer würde dagegen rund 400 KiB RAM im sichtbaren Fenster belegen. Das Verhältnis zum Nutzen beim seltenen Bildwechsel spricht dagegen. |
| 104 | Doppelte Initialisierung des Bildspeichers vermeiden | Verworfen | Eine Variante, die nur den Rand vor dem Dekodieren leert, wurde gegen die volle Initialisierung geprüft. Über 98 Bildfälle waren die Pixel gleich, die Zeit lag bei 38,072 statt 37,930 ms. Kein Gewinn nachweisbar, die einfache volle Initialisierung bleibt. |
| 105 | Farbbilder beim Wechsel zwischen Hell- und Dunkelmodus behalten | Übernommen | Der Cache-Schlüssel enthält bei Farbbildern nur Bildindex und `-1` als Tint. Die Helligkeit ändert nur bei Strichzeichnungen die Tint-Farbe 28 oder 237. Ein Themenwechsel lädt Farbbilder deshalb nicht neu. Die Bildschirmaufnahme bleibt pixelgleich. |
| 106 | Bildauswahl über vorbereitete Indizes beschleunigen | Übernommen | `tools/images.py` erzeugt `picture_by_id` und `default_picture` mit Ein-Byte-Indizes. `buds_picture_index` sucht direkt statt linear. `tests/window.c` vergleicht 5628 Modell-/ID-Paare mit der linearen Suche. 5,628 Mio. Abfragen dauern 1,92 statt 70,79 ms, Faktor 36,9. |
| 107 | Bild-Cache-Schlüssel ohne dynamische Strings verwalten | Übernommen | `Pane.artwork` speichert `Option<(i32, i32)>` statt eines formatierten Strings. Der Mediencheck erzeugt keine Zeichenkette mehr. Alle 86 Tests und die pixelgleichen Aufnahmen bestätigen das Verhalten. |
| 108 | Transparente Bildbereiche bei der Pixelverarbeitung überspringen | Übernommen | Die Rundung vormultiplizierter Farben erledigt `tools/artwork.py` einmal beim Packen; undurchsichtige Pixel werden dort übersprungen. Die Laufzeitschleife über alle WebP-Pixel in `native/pane.c` entfällt. 98 Fälle inklusive Strichzeichnung sind pixelgleich, die Dekodierung sinkt von 37,930 auf 33,233 ms, also 12,4 %. |
| 109 | Bereits verwendete Bilder zwischen Fenstern teilen | Übernommen | `Pane.load_artwork` dekodiert jede Seite einmal und lädt denselben Puffer in alle offenen Fenster hoch. Vorher dekodierte jedes Fenster erneut. Die Tools-Tests decken den Popup-Pfad ab; alle Tests und Aufnahmen bestehen. |
| 110 | Wiederkehrende Textbreiten zwischenspeichern | Bereits vorhanden | Der Breiten-Cache in `tools/pkgui.patch` (`wgpu_linux.c`, 1024 Einträge, Schlüssel aus Eigentümer, Text-Hash, Größe und Face) ist bereits in der vorherigen Runde enthalten. In dieser Runde geprüft und nicht doppelt geändert. Die 86 Tests und identischen Aufnahmen bleiben. |
| 111 | Nur tatsächlich veränderte UI-Komponenten aktualisieren | Bereits vorhanden | `Pane.refresh` vergleicht aufgezeichnete Knotenlisten und invalidiert nur geänderte Fenster. Der pkgui-Patch überspringt verdeckte Wayland-Fenster und gleiche Frames über `s->shown`. Bereits durch die Runden 1 und 2 belegt, hier ohne zusätzliche Änderung erneut geprüft. |
| 112 | Bei 0 % Ambiente alle Reflexionen überspringen | Übernommen | Bei `wet == 0` wird der Reflexionszweig in `src/audio.blood` nicht ausgeführt. Im Release-Test sinkt Modus 0 von 40,32 auf 33,71 ms (-16,4 %), im Entwicklungsbuild von 36,86 auf 27,87 ms (-24,4 %). Alle 391.680 verglichenen Ausgabewerte sind bytegleich. |
| 113 | Lautsprechergeometrie über Audioblöcke zwischenspeichern | Übernommen | `AudioRoom` speichert Rate, Breite, Winkel, Verzögerungen, Verstärkungen und Filterkoeffizienten. Im Release sinkt Modus 1 von 41,75 auf 40,03 ms (-4,1 %), Modus 4 von 12,67 auf 11,03 ms (-12,9 %), alles bytegleich. |
| 114 | Filterkoeffizienten nur bei Parameteränderungen berechnen | Übernommen | Derselbe Cache liefert `keep`, `take` und `gain` ohne erneute Berechnung, solange Rate, Breite und Winkel gleich bleiben. Zusammen mit Nr. 112 sinkt Modus 0 auf 31,86 ms (-21,0 %), Modus 1 auf 39,84 ms (-4,6 %), Modus 3 auf 37,81 ms (-9,6 %), Modus 4 auf 10,97 ms (-13,4 %). |
| 115 | Wiederkehrende trigonometrische Berechnungen reduzieren | Übernommen | Die Geometrieberechnung mit `sin`, `cos`, `pow` und `exp` entfällt, wenn der Cache passt oder der Winkel unverändert bleibt. Das ist Teil derselben Änderung wie Nr. 113 und 114; die dortigen Messungen belegen den bytegleichen Effekt. |
| 116 | SIMD-Vektorisierung der Audioverarbeitung untersuchen | Verworfen | Im Entwicklungsbuild war die SIMD-Variante in Modus 0 schneller (24,67 statt 26,14 ms), im Release deutlich langsamer: 57,93 statt 31,86 ms in Modus 0, 66,59 statt 39,84 ms in Modus 1, 91,12 statt 65,14 ms in Modus 2. Wegen der Release-Verschlechterung nicht übernommen. |
| 117 | Unveränderliche Verzögerungswerte vorberechnen | Verworfen | Die Variante mit gespeicherten Echo-Verzögerungen brauchte im O2-Vergleich in Modus 0 26,64 statt 25,73 ms. Kein Gewinn, die einfache Berechnung je Block bleibt. |
| 118 | Speicherzugriffe im Audio-Ringpuffer reduzieren | Verworfen | Die Variante mit vorbereitetem Ringindex brauchte im O2-Vergleich 26,07 statt 25,73 ms in Modus 0. Kein Gewinn, die bisherige Maskierung bleibt. |
| 119 | Sonderbehandlung für lautlose Audioblöcke | Bereits vorhanden | `native/spatial.c` überspringt Stille nach `2 * DELAY` bereits seit Runde 1 (Einträge 54 bis 56 in [performance.md](performance.md)). In dieser Runde wurde nur der gemeinsame Typ nach `native/audio.h` verschoben, um ihn in C-Tests zu prüfen. Der neue Audio-Vergleichstest deckt ihn mit ab. |
| 120 | Identische Bluetooth-Statusinformationen früher erkennen | Übernommen | `Session.receive_into` vergleicht bei Paket 96 und 97 den alten und neuen Status und setzt `dirty` nur bei echter Änderung. Der neue Test in `src/session_tests.blood` sendet denselben Status erneut, zählt den Frame, erwartet aber kein Neuzeichnen; eine folgende echte Änderung liefert weiterhin `dirty`. |
| 121 | Mehrere unmittelbar eintreffende Statusänderungen zusammenfassen | Bereits vorhanden | `receive_into` verarbeitet bis zu acht Pakete je Aufruf und sammelt sie in einem `dirty`-Wert. Die Änderung aus Nr. 120 erhält dieses Verhalten; der Session-Test prüft mehrere Pakete in einem Aufruf. |
| 122 | Bluetooth-Paketpuffer wiederverwenden | Übernommen | `src/main.blood` legt den 4096-Byte-Empfangspuffer einmal je aktiver Verbindung an und verwendet ihn in jeder Schleife weiter. Vorher wurde er bei jedem `Session.receive`-Aufruf neu angelegt und genullt. Der Tray-Test mit getrennten Kopfhörern zeigt 0 CPU-Ticks in 5 s nach dem Start, sowohl vorher als auch nachher. |
| 123 | Unnötige Kopien beim Dekodieren vermeiden | Keine Änderung | `Stream.feed` kopiert die Nutzdaten genau einmal in einen eigenen Paketpuffer und liest den Rahmen über Sichten. Eine weitere Kopie wurde nicht gefunden. Ein Verzicht auf die Besitzkopie würde die Lebensdauer des Empfangspuffers über die Thread-Grenze verlängern und wurde verworfen. Rahmen- und Empfangstests bestehen. |
| 124 | Ereigniswarteschlange ohne Verschieben der Einträge | Übernommen | Klicks und Tastendrücke liegen als `std.VecDeque` vor und werden mit `push_back` und `pop_front` bedient statt bei jedem Eintrag mit `slice(1, len)` verschoben. Lint meldet keinen `remove_front_in_loop`-Hinweis mehr. Die 86 Tests bestehen. |
| 125 | Übersetzungsabfragen für häufige Begriffe beschleunigen | Übernommen | `buds_text_separator` sucht Tab und Zeilenumbruch per `strchr` in C, statt für jede Abfrage eine Blood-Zeichenkette samt `contains` zu erzeugen. Der Sprachtest vergleicht weiter alle 6995 Einträge in 27 Sprachen und prüft die eigene Language-Datei. |
| 126 | Wiederkehrende Formatierungen und String-Allokationen reduzieren | Übernommen | Bei `--decode` und `--replay` wird `report(s)` nur noch einmal berechnet und für D-Bus und Ausgabe verwendet. Leere Aktionslisten werden nicht mehr gefiltert. `make check` prüft die Befehle, die 86 Tests bestehen. |
| 127 | Einstellungen nur bei tatsächlichen Änderungen persistieren | Bereits vorhanden, Test ergänzt | `tool_pref_set_ptr` und `tool_pref_set_text_raw` vergleichen bereits vor dem Setzen. Der neue Test in `tests/tools.c` setzt 100 Werte, setzt 99 zweimal und prüft unveränderte Revision und unveränderten Timer sowie den Wert 99 in `desktop.ini`. |
| 128 | Hintergrundarbeit bei getrennten Kopfhörern reduzieren | Keine Änderung nötig | Der direkte Tray-Start ohne Kopfhörer brauchte nach 2 s Startzeit in 5 s 0 CPU-Ticks und 21 freiwillige Kontextwechsel, vorher wie nachher. `Session.due()` liefert im Zustand `Idle` keinen Termin, es gibt also keinen periodischen Timer. Der Speicherstand lag unter Xvfb bei 79.983 statt 79.967 KiB. |
| 129 | Compileroptimierungen mit umfangreicheren realistischen Profilen testen | Verworfen | PGO aus Demo, Status, Buds2-Dekodierung und Fenster mit EQ ergab 4.698.600 statt 4.644.536 Byte. Der Startmedian lag über 16 Läufe bei 76,055 statt 75,572 ms, der RAM bei 71.297 statt 71.211 KiB, die CPU-Ticks bei 13 statt 13. Der kleinere EQ-Unterschied von 0,453 statt 0,466 ms liegt im Rauschbereich. Kein Profil im Release. |

## Audio-Rohwerte

Alle Werte sind Millisekunden für den jeweiligen Testmodus, Median
mehrerer Durchläufe. Modus 0 ist trocken, Modus 1 fester Raum, Modus 2
bewegter Kopf, Modus 3 wechselnde Parameter, Modus 4 kleine Blöcke.
Die Ausgabedateien aller Varianten waren bytegleich (391.680 Werte je
Vergleich).

| Variante | Quelle | Modus 0 | Modus 1 | Modus 2 | Modus 3 | Modus 4 |
|---|---|---:|---:|---:|---:|---:|
| Ausgang | Release | 40,32 | 41,75 | 65,33 | 41,82 | 12,67 |
| ohne Reflexion | Release | 33,71 | 41,51 | 65,11 | 38,36 | 12,66 |
| mit Cache | Release | 38,63 | 40,03 | 65,54 | 40,97 | 11,03 |
| ohne Reflexion und mit Cache | Release | 31,86 | 39,84 | 65,14 | 37,81 | 10,97 |
| SIMD | Release | 57,93 | 66,59 | 91,12 | 61,70 | 17,43 |

## Verifikation

- `make -j4 check desktop-test archive-test` erfolgreich: 86 von 86
  Blood-Tests, Lint, nativer Syntaxcheck, Firmware, Routing, Tools-Tests,
  Desktop-Test sowie beide Archive mit identischer Installation.
- Die Tools-Tests führten den Theme-Test (8 bis 15 µs), den Hyprland-Test,
  5628 Bildabfragen, 100 Timer-Lebenszyklen und den Audio-Vergleich aus.
- `make -o buds -j3 package-test` erfolgreich mit allen sieben
  Prüfsummen und den vier Paketformaten (beide Arch-Pakete, AppImage,
  Flatpak). Für `patchelf` lag eine temporär entpackte, gegen die
  Paketdatenbank geprüfte Binärdatei im `PATH`.
- Die 18 grafischen Läufe insgesamt und die 15 Bildvergleichsrunden sind in
  den Tabellen und in [performance-round3.csv](performance-round3.csv) erfasst.

## Grenzen

Die GUI-Messungen liefen unter Xvfb mit simulierten Kopfhörern. Bildrate
auf echter GPU, Bluetooth-Latenz und Verhalten mit realer Hardware sind
nicht gemessen. Die Audiozahlen messen die Rechenzeit des DSP, nicht
die PipeWire-Pufferung. Die Einzelwerte sind nicht addierbar, weil sich
mehrere Änderungen auf denselben Arbeitsweg auswirken. Der Zuwachs der
Programmdatei um 5.984 Byte stammt aus zusätzlichem Code für Hyprland,
Theme, Einstellungen und Tests; die installierte Größe wächst um 8 KiB.
