# Festplattenverbrauch, zweite Messreihe vom 31.12.2026

Ausgangspunkt ist der Release nach [Runde 1](storage.md). Gemessen auf CachyOS
x86-64 mit Blood 0.0.25, Clang und LLD 23.1.7. Alle Größen sind Byte, außer
wenn eine Einheit dabeisteht. Die Versuche sind einzeln gegen die jeweils
genannte Referenz zu lesen. Ihre Einsparungen lassen sich nicht addieren.

## 16 Einzelprüfungen

| Nr. | Versuch und Vergleich | Entscheidung |
|---|---|---|
| 1 | 6.995 TSV-Zeilen, 587 Schlüssel. Neuer Datenblock 295.885 statt 484.361, dazu Bereichstabelle und Ladecode. Programm 4.832.056 → 4.645.240. | Übernommen. Alle 6.995 Aufrufe von buds_text gegen TSV geprüft, ebenso RTL, Platzhalter und benutzerdefinierte Dateien. |
| 2 | WGPU-Exporte nach direkter Verwendung im Linux-Renderer. 228 → 62. Bibliothek 4.289.184 → 3.908.184. | Übernommen. Die Listen aus nm -Du für buds und nm -D --defined-only für die private Bibliothek stimmen für wgpu-Funktionen exakt überein. Kein Ersatz für eine allgemeine WGPU-Bibliothek. |
| 3 | Rust opt-level=s für die native Bibliothek allein 3.907.144, zusammen mit Nr. 2 noch 3.568.504. Startmedian 78,00 bzw. 77,97 statt 75,30 ms. | Verworfen wegen möglicher Verlangsamung. Die bisherige Rust-Optimierungsstufe bleibt. |
| 4 | LLD mit --icf=safe beim WGPU-Linken. SHA-256 identisch zur Referenz, 4.289.184. | Kein zusätzlicher Effekt. |
| 5 | .blood_loc und .blood_blame nach Nr. 1 mit objcopy extrahiert. 98.383 und 86.318, mit zlib Stufe 9 separat 14.631 und 34.446. | Nur Datenexperiment. Beide Abschnitte sind geladen und der Laufzeitcode greift auf sie zu. Ein komprimierter Ersatz ist ohne Änderung des Diagnosepfads nicht belegt. |
| 6 | Clang -fmerge-all-constants nach Nr. 1 ergibt 4.645.096 statt 4.645.240. .rodata wächst dabei um 16 Byte. | Verworfen. 144 Byte Gesamtdifferenz rechtfertigen geänderte Adressidentität von Konstanten nicht. |
| 7 | Abgleich der PNG-Namen mit native/images.h. 90 von 90 Seitenansichten referenziert, keine verwaiste Datei. | Alle Modelle und Farben erhalten. |
| 8 | Vergleich von 16×16-RGBA-Kacheln mit sichtbaren Pixeln. 11.890 verschiedene unter 11.909 vollständigen Kacheln. | Nur 19 Wiederholungen vor Kompression. Kein zusätzlicher Zusammensetzungsaufwand zur Laufzeit eingeführt. |
| 9 | Verlustfreies WebP mit exaktem RGBA-Vergleich, immer die kleinere Datei gewählt. Referenz 2.103.276 und 32,07 ms. Methode/Qualität 4/75 ergibt 2.102.776 und 31,85 ms, 5/100 ergibt 2.074.380 und 33,06 ms, 6/75 ergibt 2.103.118 und 32,15 ms. | Unverändert. 500 Byte bei 4/75 rechtfertigen keine zweite Kodierung aller Bilder. Die anderen Varianten waren langsamer. Je 20 Dekodierungen des Satzes über WebPDecodeRGBAInto, Median der Thread-CPU-Zeit. |
| 10 | LLD --no-rosegment nach Nr. 1 ergibt 4.645.176 statt 4.645.240. | 64 Byte. Segmenttrennung beibehalten. |
| 11 | --exclude-libs,ALL nach Nr. 1 erzeugt eine bytegleiche Datei. | Keine zusätzlichen Symbole entfernt. Die WGPU-Exporte sind in Nr. 2 erfasst. |
| 12 | Clang-Instrumentierung und llvm-profdata mit Demo-Status, Buds2-Dekodierung und Demo-Fenster samt EQ. 4.627.032 statt 4.645.240 nach Nr. 1. Start 77,75 statt 75,97 ms. | Kein Profil im Release. Kleine Trainingsmenge und möglicher Startnachteil. |
| 13 | Picture mit 16-Bit-ID, 8-Bit-Modell und 32-Bit-Bildlänge. Maxima 361, 11 und 33.196. 45 Einträge, 56 → 40 Byte je Datensatz, Programm 4.645.240 → 4.644.536. | Übernommen. Neugenerierung aus Constants.cs ergibt identischen Header. Keine gepackten oder falsch ausgerichteten Zeiger. |
| 14 | Suche nach nullterminierten Modellnamen mit Präfix Galaxy Buds im Programm nach Nr. 1. 28 Treffer, 16 verschiedene, insgesamt 145 Byte Wiederholungen einschließlich Übersetzungen. | Keine weitere Tabelle. Das ist eine Stichprobe der Modellnamen, keine vollständige Analyse beliebiger Herstellerdaten. |
| 15 | AppImage Zstd-Stufe 19 gegen Voreinstellung mit denselben Binärdateien. 13.240.824 → 13.163.000. Demo-Status 28,09 → 28,40 ms. | Standard beibehalten. Bei 16 Starts je Variante kein Geschwindigkeitsvorteil nachweisbar. |
| 16 | Identisches Tar mit gzip -9n 5.105.723 → 5.091.155. Entpacken einschließlich Prozess und Ausgabe 25,30 → 25,09 ms, je 16 Läufe in ABBA-Folge. XZ -9e dagegen 4.439.620 → 4.440.772. | gzip übernommen, XZ unverändert. Beide Archive installieren dieselben Dateien. |

## Sprachtest

Je Runde zehn Durchläufe über die vollständige Tabelle mit Sprachwechsel,
Einlesen der Testdaten und Vergleich aller Texte. Gleicher Testcode in beiden
Builds. Laufzeit in Mikrosekunden per g_get_monotonic_time.

- Vorher 43718, 42747, 42833, 42827, 41738, 41246, 41406, 41488, 41530
- Nachher 26356, 25344, 25511, 26606, 25182, 25125, 25059, 25145, 25224

Mediane 41,738 und 25,224 ms. Die eigenen Dateien verwenden weiter den
alten Import für deutsche Schlüssel. Der erste Prototyp gab beim normalen
Laden einen Nullzeiger an einen nicht optionalen Blood-Zeigertyp zurück.
Der Test mit Französisch deckte das auf. Die korrigierte Schnittstelle
übergibt eine Adresse als Ganzzahl und bildet nur für eigene Dateien einen
Zeiger. Beide Testversionen bestanden anschließend den vollständigen Abgleich.

## Verifikation

- make -j4 check desktop-test archive-test erfolgreich, 85/85 Blood-Tests,
  native Prüfungen, Firmware, Routing, beide Archive und Desktop.
- make -o buds -j3 package-test erfolgreich. Das getestete Programm wurde
  für die Binärpakete wiederverwendet, das Arch-Quellpaket separat gebaut.
  Die sieben Prüfsummen und die vier Pakettests bestanden. Für AppImage kam
  ein temporär entpacktes, gegen die Paketdatenbank geprüftes patchelf zum Einsatz.
- make install-prebuilt unter temporärem DESTDIR und du -sk ergeben
  8.388 statt 8.944 KiB. Beide Binärdateien des finalen Builds stimmen per
  SHA-256 mit den getesteten Varianten pic und subset überein.

## Laufzeit und Grenzen

[Rohdaten aller GUI-Reihen](storage-round2.csv). Jeweils private D-Bus-Sitzung,
deaktivierter Systembus, Xvfb 1024×768, Demo und frisches Konfigurations- und
Zustandsverzeichnis. Runde 0 ist zum Aufwärmen enthalten und in den Medianen
ausgeschlossen. Zeit bis zum ersten hellen Bildpunkt über Pillow, PSS aus
smaps_rollup nach 250 ms, CPU-Ticks aus /proc/PID/stat. EQ misst die Zeit
vom D-Bus-Befehl bis zum geänderten Status, einschließlich zweier Prozesse
und Bus-Kommunikation. Es ist keine Messung der Bluetooth-Latenz.

Die linke Seite der Variantenkennung bezeichnet das Programm. base ist die
Referenz, lang enthält Nr. 1, pic zusätzlich Nr. 13 und pgo enthält Nr. 1
und Nr. 12. Rechts steht für lib die ursprüngliche WGPU-Bibliothek, für
subset Nr. 2, für small Nr. 3 und für both Nr. 2 und 3 zusammen.
Die finale Variante ist pic:subset. In den ersten drei Reihen handelt es
sich um gekürzte Graustufen-Hashes. Ab quiet wurde der SHA-256 des
vollständigen RGB-Bildes gespeichert.

| Reihe | Aufbau | Ergebnis |
|---|---|---|
| gpu | Je 12 Starts mit altem Programm, vier WGPU-Varianten | Siehe Nr. 2 bis 4 und CSV. Mit subset 75,90 statt 75,30 ms. |
| steps | Je 9 Starts mit fünf Varianten | Start base:lib 78,97 ms, lang:lib 75,97, pic:lib 75,63, pic:subset 76,19, pgo:lib 77,75. |
| final | Je 18 Starts, teilweise während des Paketbaus | 75,91 → 77,54 ms, EQ 0,524 → 0,545 ms. |
| quiet | Je 30 Starts ohne parallelen Build, zehn EQ-Wechsel mit 25 ms Pause | 74,894 → 74,780 ms, 13 → 13 CPU-Ticks, 71.289 → 70.936 KiB PSS. EQ 0,430 → 0,460 ms. Alle 62 Bildschirmaufnahmen einschließlich Aufwärmen identisch. |
| eq | Je 8 Starts mit 80 Wechseln und 12 ms Pause, Reihenfolge abwechselnd | EQ 0,416 → 0,428 ms, CPU jeweils 16 Ticks. |
| eq25 | Je 8 Starts mit 50 Wechseln und 25 ms Pause, Reihenfolge abwechselnd | EQ 0,431 → 0,429 ms, CPU jeweils 15 Ticks. |

CLI-Mediane aus je 100 Starts pro Variante und Befehl, Reihenfolge zufällig
gemischt. Alle Ausgaben wurden byteweise gegen die Referenz geprüft.

| Variante | Demo-Status ms | Buds2-Dekodierung ms |
|---|---:|---:|
| base:lib | 2,836 | 2,888 |
| lang:lib | 2,877 | 2,930 |
| pic:lib | 2,870 | 2,890 |
| pic:subset | 2,858 | 2,867 |
| pgo:lib | 2,834 | 2,847 |

Xvfb meldete fehlendes DRI3. Die Messung belegt weder Bildraten auf echter
GPU noch Verhalten mit realen Kopfhörern. Der Start schwankt zwischen den
Reihen. Ein unveränderter Zeitbedarf für jede einzelne Aktion lässt sich
nicht garantieren. Die Größe der Installation ist unabhängig davon gemessen.
