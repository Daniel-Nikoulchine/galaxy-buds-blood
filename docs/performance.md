# Performance des Galaxy-Buds-Clients

## Ausgangsversion und fertiger Build

Linux x86-64, private gamescope-Sitzungen mit echter GPU, simulierte Buds und getrennte D-Bus-Dienste. Beide Programme liefen parallel. Die CPU-Zeit stammt aus den Thread-Zählern von Linux. Freiwillige Kontextwechsel dienen als Näherung für Aufwachvorgänge. Die Latenz reicht vom Einspeisen eines Pakets bis zum D-Bus-Signal. Sie enthält keine Funklaufzeit.

| Messgröße | Vorher | Nachher |
|---|---:|---:|
| Sichtbar, Bilder/s im Leerlauf | 12,5 | 0 |
| Sichtbar, freiwillige Kontextwechsel/s | 187,4 | 3,5 |
| Sichtbar, CPU-ms/s | 9,03 | 0,04 |
| Sichtbar, Median von 30 Statusänderungen | 39,39 ms | 0,36 ms |
| Versteckt, Median von 30 Statusänderungen | 43,84 ms | 0,26 ms |
| Versteckt, freiwillige Kontextwechsel/s | 12,5 | 0 |
| Ausführbare Datei | 6.875.368 Bytes | 5.589.240 Bytes |

Je vier Sekunden Leerlauf. Nach dem Verstecken zwölf Sekunden gewartet, damit beendete Grafikthreads die Differenz der Zähler nicht verfälschen. Alle vier Signalreihen erreichten 30/30. Null bedeutet keine beobachteten Ereignisse im Messfenster. Kleine Unterschiede einzelner Läufe können Messrauschen sein.

## Prüfumfang

Die Ausgangsversion bestand 79 Tests, der Endstand 85. Geprüft mit `make -j4 check desktop-test package-test package-xz`, danach `make dev`. Beide Arch-Pakete, AppImage und Flatpak lieferten den Demo-Status, reagierten auf EQ-Befehle und beendeten sich über D-Bus. Beim virtuellen X-Server meldete Mesa fehlendes DRI3. Die GPU-Messungen stammen aus gamescope.

Die Einzelwerte vergleichen jeweils Zwischenstände. Sie sind nicht addierbar. Die Zeilen 30 und 37 sowie 39 und 77 beruhen jeweils auf einem gemeinsamen Build-Vergleich. Wo nur ein Funktionstest oder Codevergleich vorliegt, ist daraus keine Zeitersparnis abzuleiten. Die Zeilennummern entsprechen der ursprünglichen Analyse. Mailbox wurde nach dem Vergleich verworfen. Bei der Firmwareprüfung blieb OpenSSL erhalten. Für AppImage sind OpenSSL 3 oder 4 und für 360°-Audio PipeWire auf dem Zielsystem nötig.

## Einzelbelege

| Nr. | Prüfung | Vorher | Nachher | Nachweis oder Einschränkung |
|---:|---|---|---|---|
| 1 | sichtbar, Leerlauf: Wakeups/s  /  CPU ms/s  /  Presents/s  /  GPU ms/s | 186  /  8.11  /  12.4  /  3.49 | 86.8  /  1.46  /  0  /  0 | 79/79, lint ok |
| 2 | sichtbar Leerlauf Wakeups/s  /  CPU ms/s ·  versteckt Wakeups/s ·  Meldung der Buds bis D-Bus-Signal | 84.7  /  1.50 ·  12.0 ·  36.4 ms | 3.5  /  0.07 ·  0 ·  0.67 ms | 81/81 (1 neuer Test), lint ok |
| 3 | 10 Tasten im Abstand 30 ms, Antwort nach 5 ms / 60 ms: angekommen | 1/10  /  1/10 | 10/10  /  5/10 | 79/79, lint ok |
| 4 | --start mit Tray: Bilder beim Anmelden  /  GPU-Geräte (ohne Tray: Fenster nach 3 s) | 4  /  1 | 0  /  0 | 80/80, lint ok |
| 5 | 360°-Filter ohne Wiedergabe: Blöcke/s  /  CPU ms/s  /  Zustand des Ausgangs | 188  /  2.22  /  running | 0  /  0.01  /  suspended/idle | privates PipeWire, Wiedergabe läuft weiter (188/s) |
| 6 | versteckt, nach 3× Öffnen und Schließen: PSS  /  privater Speicher | 36.9 MB  /  27.2 MB | 22.3 MB  /  12.6 MB | 81/81, lint ok |
| 7 | Anrufe nicht erreichbarer Buds in 66 s  /  Anruf, nachdem sie sich verbunden haben | 4  /  bis 20 s | 3 (Pausen wachsen bis 5 min)  /  1.00 s | 81/81, lint ok |
| 8 | Firmware 400 KiB, 10 Teile je Anfrage  /  255 Teile je Anfrage bei vollem Funkpuffer | 5.57 s  /  Abbruch mit Fehler | 0.02 s  /  0.02 s, Inhalt identisch | 81/81, lint ok |
| 9 | Log mit 150 KiB laden | 12.44 s (Abbruch nach 120 s, also ab rund 1.4 MB) | 0.12 s, keine feste Grenze | 81/81, lint ok |
| 10 | Kopfdrehung 30 Grad: 90 % erreicht bei 12,5 / 50 / 100 Werten/s ·  Posen bei Statuspaketen dazwischen | 451 / 472 / 426 ms ·  0 von 38 | 80 / 140 / 159 ms ·  38 von 38 | 82/82, neuer Test |
| 11 | 60 Klicks auf die offene Seite (nichts ändert sich): Bilder  /  CPU  /  GPU | 120  /  80 ms  /  29 ms | 0  /  44 ms  /  0 ms | 83/83, 13 Bilder pixelgleich, Wayland ok |
| 12 | Sichtbar: Instruktionen je Aufwachen durch ein Paket | 1110k | 879k (kein zweites Bild aus der Nachricht) | 82/82, 5 Bilder pixelgleich, Patch laesst sich sauber anwenden |
| 13 | Zwei Fenster offen: Wakeups/s X11  /  Wayland ·  Mausrad bis Bild im zweiten Fenster | 799  /  62 ·  15,2 ms (max. 15,8) | 6,5  /  0,5 ·  1,55 ms (max. 2,1) | 83/83, Patch ok |
| 14 | Zweites Fenster (Popup) 5x öffnen: Klick bis erstes Bild  /  CPU  /  Geräte/Pipelines  /  Grafikspeicher danach | 22,2 ms  /  23,6 ms  /  6/36  /  53,9 MB | 12,9 ms  /  11,3 ms  /  1/6  /  31,3 MB | 83/83, Popup-Bild pixelgleich |
| 15 | Zweiter Start ohne Parameter bei laufender App | 5/5 nach 350 ms noch offen | 5/5 nach 7,4–7,5 ms beendet | Privater D-Bus, tests/desktop.py. Gleichzeitige Kaltstarts nicht abgedeckt. |
| 16 | erstes Bild bei BlueZ mit 800 ms Antwortzeit (bei 1 ms unverändert 64-71 ms) | 853 ms | 203 ms | 81/81, lint ok |
| 17 | Erster Start: erzeugte Pipelines  /  erstes Bild (3 Läufe) | 6  /  55,4 / 60,5 / 56,0 ms | 4  /  54,9 / 53,8 / 55,7 ms (kaum messbar) | 83/83, 8 Bilder pixelgleich |
| 18 | Wiedergabetaste, 5 Player (je 20 ms): Taste bis Player  /  Fenster blockiert  /  mit hängendem Player blockiert | 92 ms  /  103 ms  /  404 ms | 21 ms  /  1,0 ms  /  1,0 ms | 83/83, tools.sh ok, gleiche Player und Reihenfolge |
| 19 | Schreibvorgänge desktop.ini: Farbe gewählt / dieselbe noch einmal | 2 / 2 | 1 / 0 | 82/82, Tools-Test, Dateiinhalt gleich |
| 20 | Schreibvorgänge desktop.ini je EQ-Änderung (Kurve, Band) | 2 / 2 | 1 / 1 | Inhalt gleich |
| 21 | Klick ohne Änderung  /  Paket ohne Änderung (Instruktionen) | 1829k  /  264k | 1800k  /  258k | 83/83, tools.sh ok, 8 Bilder pixelgleich |
| 22 | 360-Seite, 50 Messwerte/s: Bilder/s bei ruhigem Kopf  /  andere Seite | 49,8  /  49,8 | 13,3  /  0 (drehend weiter 47,8) | 83/83 (1 neuer Test) |
| 23 | Popup 3,4 s ueber offenem Fenster (2 Laeufe): Bilder aller Fenster | 55 / 52, 90 / 80 ms CPU | 29 / 29, 77 / 69 ms CPU | 83/83, Popup-Bild pixelgleich, blendet aus |
| 24 | Sichtbar: Paket ohne Aenderung auf der Seite: Bilder, Instruktionen | 0,5 Bilder/Paket, 886k | 0 Bilder, 239k | 82/82, 13 Bilder (Farbe, Hell, Sprache, Bilder, Leiste) pixelgleich |
| 25 | Verdecktes Wayland-Fenster, Akkustand ändert sich: Instruktionen  /  CPU je Paket | 1771k  /  0,59 ms | 415k  /  0,39 ms ·  beim Aufdecken 1 Bild | 83/83, Bild danach pixelgleich |
| 26 | Akkudiagramm, 100 Mausbewegungen bei 30 Tagen Verlauf | 1,74 ms CPU, 6,29 Mio. Instruktionen je Bewegung | 1,44 ms CPU, 4,83 Mio. Instruktionen | Kurven und Suchindex gemeinsam. Weiterhin ein Bild je Bewegung. Hover, Zoom und ungültige Zeilen getestet. |
| 27 | Start: Schriftsuchen  /  zweites, vollständiges Bild (3 Läufe je 7 Starts) | 14  /  47,4 / 48,2 / 47,4 ms | 7  /  45,0 / 45,7 / 44,9 ms | 83/83, 8 Bilder (Japanisch, Portugiesisch, Sprachliste mit CJK/Arabisch) pixelgleich |
| 28 | Erstes Bild nach dem Start (4 Läufe je 5 Starts) | 48,5 / 49,0 / 45,8 / 48,2 ms | 40,7 / 41,0 / 43,3 / 44,0 ms | 83/83 |
| 29 | Start mit globalen Tastenkürzeln unter (nachgestelltem) Hyprland: erstes Bild  /  Kürzel anmelden | 58,5 / 57,0 ms  /  11,7 ms, 5 Prozesse | 44,7 / 42,9 ms  /  0,3 ms, 0 Prozesse | 83/83, tools.sh ok, gleiche Anfragen wie hyprctl ·  ältere Hyprland-Versionen fallen jetzt richtig auf "keyword" zurück |
| 30 | Grafikspeicher beim Start, fünf Läufe | 24,6 MB, 16 Befehlsbuffer pro Gruppe | 20,8 MB, 2 pro Gruppe | Gleiche Anwendung mit zwei wgpu-Bibliotheken. Punkt 37 ebenfalls aktiv, Einzelanteil unbekannt. |
| 31 | Erster Start: Textur-Übertragung  /  RAM  /  Grafikspeicher | 8,39 MB  /  21,2 MB  /  28,6 MB | 0,08 MB  /  19,2 MB  /  24,6 MB | 83/83, 8 Bilder pixelgleich |
| 32 | Erste Puffer für Vierecke, Dreiecke, Linien und Bilder (je Fenster)  /  Grafikspeicher | 4096/4096/4096/1024 Einträge  /  28,6 MB | 1024/64/256/32 Einträge, wachsen bei Bedarf  /  28,6 MB (nicht messbar: wgpu reserviert Blöcke) | 83/83, Diagramm- und Seitenbilder gleich |
| 33 | PipeWire, 10 Verbindungen anlegen und entfernen | 1,79 ms je Vorgang | 0,69 ms je Vorgang | Privater Server, ungültiges Ziel und fehlender Link abgelehnt. Portlisten weiterhin über pw-link, Rückfall getestet. |
| 34 | Monitor nach Import von 5.000 Zeilen | 4.500 verbleiben laut alter Kürzung | 1.500 verbleiben | Unit-Test prüft erste und letzte Zeile (3500 und 4999). |
| 35 | CLI mit bereits verbundener App, Systembus der CLI gesperrt | 0/4 erfolgreich | 4/4 bestätigt in 5–7 ms, eine Verbindung | Simulierte Buds, EQ Bass und Dynamic sowie Geräuschmodus Aus und ANC. Explizite Gerätewahl bleibt direkt. |
| 36 | Deutsch, kopierte TSV-Daten | 484.361 Bytes | 38.888 Bytes | Größenvergleich. Die Suche nach dem Sprachblock läuft einmal pro Sprachwechsel. Alle 28 Optionen und eigene Datei getestet. |
| 37 | wgpu-Bibliothek mit Fat-LTO, abort und RELR | 5.401.128 Bytes | 4.289.184 Bytes | Größenvergleich mit Punkt 30. GPU-Test, Paketstarts und Demo bestanden. |
| 38 | Eingebettete Bilder, Größe der ausführbaren Datei | 6.912.232 Bytes | 5.585.128 Bytes | 90 RGBA-Vergleiche beim Packen und identische Screenshot-Prüfsumme. Erstbau benötigt Pillow. |
| 39 | AppImage mit extern geladenen Bibliotheken | 17.332.728 Bytes | 13.785.592 Bytes | Gemeinsam mit 77. OpenSSL beibehalten, keine eigene Schlüsselverarbeitung. Signierte 20-MiB-Datei im AppImage geprüft. Systembibliothek erforderlich. |
| 40 | Build mit vorbereitetem Cache | Release 5,08 s | Dev 5,24 s | Kein Zeitgewinn in diesem Lauf. Beide Programme liefern dieselbe Demo-Ausgabe. |
| 41 | make clean | Entfernt auch wgpu | Behält wgpu | Getrennter Testordner. Cache nach clean vorhanden, nach distclean entfernt. |
| 42 | AppRun, Median von 31 Demo-Statusabfragen im AppDir | Shell 4,75 ms | Symlink 3,51 ms | Identische Antworten. Pakettest mit gemountetem AppImage. Keine Messung der Mount-Zeit. |
| 43 | Instruktionen je Paket ohne Änderung (versteckt) | 206 Tsd. | 188 Tsd. | 82/82 |
| 44 | Versteckt: Statuspaket (gleich / geaendert) | 188k/282k Instr., 242/297 us, 61/122 mallocs | 42k/137k Instr., 56/134 us, 15/76 mallocs | 82/82, lint, 5 Bilder nach hide/show pixelgleich |
| 45 | Offene Batteriestatistik (30 Tage): Statuspaket | 1.54 ms CPU, 6058k Instr. | 0.98 ms CPU, 3215k Instr. | 82/82, lint, tools.sh, Bild pixelgleich |
| 46 | Instruktionen je Statuspaket (versteckt) | 304 Tsd. | 282 Tsd. | 82/82 |
| 47 | Tray-Signale NewTitle/NewToolTip bei 300 Statuspaketen ohne Titeländerung | 600 | 0 | 82/82 |
| 48 | CPU und malloc je Statuspaket, D-Bus-Schnittstelle aus | 595 µs, 465 | 326 µs, 123 | 82/82, Speichertest erweitert |
| 49 | Zwei Verbindungen nach simuliertem Abbruch | 2 SDP-Abfragen, 15,02 s | 1 SDP-Abfrage, 15,08 s | Kein Zeitgewinn beim festen Wiederanlauf. Cache für Adresse und Dienst, SDP bei Verbindungsfehler. |
| 50 | 5× Trennen: Fragen an BlueZ  /  Wartezeit bei BlueZ mit 300 ms Antwortzeit | 5  /  282 ms | 0  /  0.68 ms | 81/81, lint ok |
| 51 | Je Hyprland-Fensterereignis | 31k Instruktionen, 26 us | 1k Instruktionen, 2 us | 83/83, "configreloaded" meldet die Kürzel weiter neu an |
| 52 | 10 Tasten im Abstand 30 ms, Antwort nach 60 ms: angekommen | 5/10 | 10/10 | 80/80 (1 neuer Test), lint ok |
| 53 | epoll_ctl-Aufrufe zwischen zwei Verbindungen (306 Pakete) | 1231 | 617 | 83/83, Lint, Neuverbindung kommt an |
| 54 | Audio-Rechenzeit je Block (Musik / Kopf still / Stille) | 6,19 / 5,41 / 5,42 µs | 5,55 / 2,23 / 2,24 µs | Samples identisch (2,56 Mio.) |
| 55 | Stille nach Musik, Rechenzeit je Block (256 Samples) | 9.01 us | 5.41 us, Ausgabe sample-genau gleich | Vergleich über 2.56 Mio. Samples |
| 56 | Stummer Stream angeschlossen: gerechnete Blöcke/s, Prozess-CPU | 188/s, 1,51 ms/s | 0/s, 1,00 ms/s | Mit Musik weiter 187/s |
| 57 | Demo-Erzeugung je Block (256 Samples) | 18,2 µs | 1,10 µs | größte Abweichung 3e-8 |
| 58 | Audio-Blockgröße beim Tracking (Standard-Quantum 1024) | 1024 = 21,3 ms | 512 = 10,7 ms | 81/81, CPU +0,9 ms/s nur bei Musik |
| 59 | Firmware prüfen (20 MiB, CPU) | 95,3 ms | 65,0 ms | 83/83, Lint, beschädigte und unsignierte Datei weiter abgelehnt |
| 60 | 2,21 MB Mitschnitt, CPU-Median (9 Läufe) | 22,27 ms | 20,55 ms | 83/83, gleiche Ausgabe und Exitcodes auch bei defekten und gekürzten Daten |
| 61 | Katalog erneut öffnen und denselben Build erneut auswählen | 4 Abrufe laut altem Ablauf | 2 Abrufe | Mock zählt curl-Aufrufe und prüft unmittelbare Auswahl. Katalog fünf Minuten, manuelle Aktualisierung verwirft den Cache. |
| 62 | Verlauf am 30. und 31. Tag | Bei Überschreiten von 30 Tagen kürzen | Ab 31 Tagen auf 30 kürzen | Storage-Test prüft 0 und 1 entfernte Zeilen sowie den Erhalt der jüngeren Zeile. |
| 63 | CSV im Diagramm laden | Eine zusätzliche vollständige GLib-Kopie | Keine zusätzliche g_strdup-Kopie | Codevergleich und Diagrammtest mit alten, neuen und defekten Zeilen. Kein isolierter Zeitwert. |
| 64 | Status ohne ungenutztes Archiv | Bis 256 Samples und Rücklesen von bis zu 4096 Bytes | Kein Sample-Array und kein Rücklesen | Test mit 299 Aktualisierungen prüft aktuellen Akkustand. CSV bleibt erhalten. |
| 65 | Mitschnitt schreiben | Byteweise Aufnahme, vollständige Kopie beim Speichern | Blockweise Aufnahme, direkte Übergabe | Codevergleich und binärer Dateitest mit Nullbytes, zwei Blöcken, ausgehendem Paket und Modus 0600. Keine RSS-Messung. |
| 66 | Zeilenumbruch und Speichergrenze | Umbruch bei jedem Zeichnen, keine Bytegrenze | Umbruch je Breite gespeichert, 4 MiB Textgrenze | Tests für UTF-8, Breitenwechsel, Scrollen und Verdrängen von 1 MiB. Blockweises Kürzen statt Ringpuffer. |
| 67 | Kindersuche und geliehene Anzeigeknoten, 60 Klicks | 1.782 Tsd. Instruktionen je Klick | 1.777 Tsd. Instruktionen je Klick | Kein belastbarer Zeitgewinn. Beide Varianten erzeugen 0 zusätzliche Bilder. |
| 68 | Statische Icons, 60 Klicks | 49,1 ms CPU | 48,4 ms CPU | Keine belastbare Verbesserung. 0 zusätzliche Bilder in beiden Läufen. |
| 69 | Sprache nach Einstellungsrevision, 60 Klicks | 1.808 Tsd. Instruktionen je Klick | 1.784 Tsd. Instruktionen je Klick | CPU 40,6 gegenüber 40,7 ms. Sprachwechsel getestet. App-Zustand bleibt pro Aufruf geschützt. |
| 70 | Start: zweites Bild mit Ohrhörer-Bildern (3 Läufe) | 45,3 / 45,4 / 46,3 ms | 44,8 / 46,0 / 44,1 ms (Bildumbau in C, etwa -0,5 ms ·  ein eigener Thread lohnt nicht) | 83/83, 9 Bilder pixelgleich |
| 71 | Encoder  /  Instruktionen je Bild | 2  /  1488k | 1  /  1485k ·  Sammelpuffer verworfen (nur 0,6 %) | 83/83 |
| 72 | Mailbox statt Fifo: Bilder und CPU beim Kopfdrehen  /  Popup | 48,1/s, 30 ms/s  /  28 Bilder | 47,8/s, 31 ms/s  /  28 Bilder: kein Nutzen, NICHT übernommen | Probebau |
| 73 | Gewählte Grafikkarte | erste, die der Treiber nennt | integrierte zuerst (Sortierung im wgpu-Quelltext geprüft) ·  hier nur eine Karte, Ersparnis nicht messbar | 83/83, läuft auf derselben Karte |
| 74 | Popup öffnen (Median 3x5): Klick bis Bild  /  CPU | 13,5 ms  /  11,7 ms | 9,8 ms  /  8,2 ms | 83/83 |
| 75 | Erster Start: RAM  /  CPU (2 Läufe) | 19,3 MB  /  54,5 / 52,1 ms | 19,1 MB  /  53,7 / 53,3 ms (Zeit nicht messbar) | 83/83 |
| 76 | Design "wie System", Portal antwortet nach 60 ms: erstes Bild | 102 ms | 40 ms (nur der allererste Start wartet noch) | 83/83, tools.sh ok, Wechsel beim Laufen und zwischen Starts werden übernommen |
| 77 | OpenSSL und PipeWire erst bei Nutzung, fünf Starts | 17,8 MB anonymer RAM, 42,9 ms erstes Bild | 17,2 MB, 39,9 ms | ldd ohne beide Bibliotheken. Privates PipeWire 0 → 94 → 0 Audioblöcke/s. Firmwaretests positiv und negativ. |
| 78 | Start: Schriftsuchen (Fontconfig)  /  CPU der ersten 1,5 s (3 Läufe) | 28  /  57,2 / 57,0 / 56,6 ms | 14  /  53,5 / 54,6 / 53,2 ms | 83/83 |
| 79 | Lua nach Laden einer temporären Tabelle mit 100.000 Zahlen | 1.157 KiB | 4 KiB | Lua-interne Speicherzählung, gespeicherter Wert 100.000 bleibt erhalten. Keine Aussage über RSS. |
| 80 | Archiv mit gleichem Inhalt | gzip 9.355.629 Bytes | xz 8.452.368 Bytes | make package-xz als Option. gzip bleibt für die Release-Werkzeuge. |
| 81 | Release-Build und Tests | Serielle Prüfungen und erneuter wgpu-Bau | make -j4 und Wiederverwendung des lokalen wgpu-Baus | Arch-Quellpaket gebaut und geprüft. Cache per cmp geprüft. Keine isolierte Messung der gesamten Laufzeit. |

## Speicherbedarf im Hintergrund

Die folgenden Messungen liefen nacheinander in privaten gamescope-Sitzungen mit simulierten Buds. Parallele Läufe verfälschen den anteiligen Speicherbedarf (PSS), weil geteilte Bibliotheksseiten dann auf mehrere Prozesse verteilt werden. Angegeben ist PSS in MiB. Die RAM-Runde begann bei demselben Build wie die vorherige Tabelle mit 5.589.240 Bytes; der endgültige Build hat 5.023.992 Bytes. Die Werte vergleichen jeweils Zwischenstände und sind nicht addierbar.

| Messgröße | Vorher | Nachher | Änderung |
|---|---:|---:|---:|
| Fenster geöffnet, erster Start | 41,2 MiB | 34,4 MiB | −6,8 MiB |
| Fenster geöffnet, nach Schließen und erneutem Öffnen | 31,4 MiB | 24,5 MiB | −6,9 MiB |
| Im Tray nach dem ersten Öffnen und Schließen | 21,5 MiB | 9,2 MiB | −12,3 MiB |
| Im Tray nach 3× Öffnen und Schließen | 21,9 MiB | 9,6 MiB | −12,3 MiB (−56 %) |
| Direkt im Tray gestartet | 8,6 MiB | 3,7 MiB | −4,9 MiB (−57 %) |
| Privater Speicher (Heap und anonym) im Tray nach 3× | 9,5 MiB | 5,1 MiB | −4,4 MiB |
| Grafikbibliotheken im Tray (LLVM und wgpu) | 7,1 MiB | 1,5 MiB | −5,6 MiB |
| Ausführbare Datei | 5.589.240 Bytes | 5.023.992 Bytes | −565.248 Bytes |
| Erstes Bild nach dem Öffnen aus dem Tray | 74,1 ms | 71,9 ms | unverändert |
| Wiederöffnen nach dem Schließen | 24,6 ms | 24,6 ms | unverändert |

Die drei Werte im Tray stammen aus drei gepaarten Läufen je Build, jeweils nach dem dritten Öffnen und Schließen. Die Werte direkt nach dem ersten Schließen liegen um etwa 0,3 MiB niedriger, weil danach einzelne Caches und Codeseiten erneut geladen werden.

### Einzelbelege der RAM-Änderungen

| Nr. | Änderung | Vorher | Nachher | Nachweis oder Einschränkung |
|---:|---|---|---|---|
| 82 | Grafikbibliotheken nach dem letzten Fenster freigeben: schreibgeschützte Dateiseiten von wgpu und LLVM | 21,6 MiB PSS im Tray, 7,12 MiB Grafik | 16,1 MiB PSS, 1,50 MiB Grafik | Drei Öffnen/Schließen-Zyklen, private gamescope-Sitzung, Wiederöffnen 25,6 ms unverändert |
| 83 | Transparent Huge Pages für kleine Allokationen abschalten | 16,1 MiB PSS im Tray, 5,3 MiB privat | 12,0 MiB PSS, 5,2 MiB privat | Gleiche Läufe, AnonHugePages nicht mehr belegt; erster Start 41,2 → 35,3 MiB |
| 84 | Zusätzliche Glibc-Arena auf zwei begrenzen | 12,0 MiB | 11,9 MiB | Kleiner Gewinn, 0,2 bis 0,4 MiB im offenen Fenster. Grenze 1 war schlechter, 64 KiB Mmap-Schwelle ohne Gewinn und verworfen |
| 85 | Eingebettete WebP- und PNG-Seiten nach dem Dekodieren freigeben | 500 KiB PSS der schreibgeschützten Programmseiten | 396 KiB | Gleiches Fenster, `smaps` der Programmdatei; Gesamt-PSS innerhalb der Messschwankung |
| 86 | Zwischengespeicherte Seitenbäume nach dem Verstecken leeren | kein Unterschied in der Standardansicht | kein Unterschied messbar | Codebeleg: Seitenbäume, offene Listen und Skriptmaske werden vor dem Trim verworfen; Tool-Bäume werden beim nächsten Öffnen neu aufgebaut |
| 87 | Schreibgeschützte Code- und Datenseiten der Programmdatei nach dem Schließen freigeben | 11,9 MiB PSS im Tray | 10,1 MiB PSS | Sechs Läufe, Wiederöffnen weiter 25,6 ms; Seiten werden bei Bedarf aus dem Dateicache geladen |
| 88 | Fontconfig-Konfiguration und Schriftcaches nach dem Schließen freigeben | 10,1 MiB PSS im Tray | 9,95 MiB PSS | 0,15 MiB; Schriften werden beim nächsten Öffnen neu aufgelöst, Schriftauswahl und Darstellung geprüft |
| 89 | Textmessungs-Cache dauerhaft auf dem Heap halten und komplett freigeben | 10,0 MiB PSS, 5,4 MiB privat | 9,6 MiB PSS, 4,9 MiB privat | Etwa 0,45 MiB; vorher blieben FreeType- und HarfBuzz-Schriftdateien sowie das 500-KiB-Cache-Objekt bis zum Prozessende gemappt |
| 90 | Quellseiten der gewählten Sprachdatei nach dem Einlesen freigeben | Deutsche Tabelle 38.412 Bytes | Quellseiten freigegeben | Kein belastbarer Gesamtwert, weil kleiner als die Messschwankung; nur die gewählte Sprache wird geparst |
| 91 | Lua erst beim ersten Skript laden | liblua 44 KiB PSS, feste Abhängigkeit | 0 KiB ohne Skripte, `DT_NEEDED` entfernt | Desktop-Test mit automatischem Skript, Packet-Hook und Speichergrenze bestanden |
| 92 | Speicher auch beim direkten Tray-Start einmal zurückgeben | 4,57 MiB PSS | 4,23 MiB | 0,34 MiB; der erste Leerlauf vor dem Verbinden wird mitgenutzt |
| 93 | Release-Build mit `--opt=s` | 5.597.432 Bytes, 25,4 MiB offen | 5.023.992 Bytes, 24,5 MiB offen | 0,57 MB kleinerer Textabschnitt; erster Start, Wiederöffnen und Führung eines Statuspakets blieben gleich |

### Tests

`make -j4 check` bestand 85 von 85 Tests, Lint, nativen Syntaxcheck, Routing- und Firmwaretest. `make desktop-test` bestand mit nachgeladenem Lua-Skript, mehreren Öffnen/Schließen-Zyklen und Screenshots. `make package-test` baute und prüfte beide Arch-Pakete, AppImage und Flatpak.

### Nicht übernommen

Ein eigener Software-Renderer (llvmpipe) brauchte in einem Vergleich 47,4 MiB PSS statt 21,3 MiB und wurde verworfen.

Die Aufteilung in einen getrennten Oberflächenprozess wurde nicht umgesetzt. Der verbleibende Unterschied zum direkten Tray-Start liegt vor allem an 1,3 MiB schreibgeschützter LLVM-Daten, die der Treiber mit `NODELETE` dauerhaft mappt. Ein separater UI-Prozess müsste Seitenzustand, Tool-Zustand, Einstellungen, Popup-Fristen und Aktionen über eine lokale Schnittstelle übertragen und würde das Wiederöffnen von etwa 26 ms auf etwa 72 ms verlängern. Mit den Änderungen 82 bis 93 liegt der Tray-Verbrauch bereits bei 9,6 MiB und damit im zuvor genannten Ziel von 8 bis 10 MiB.
