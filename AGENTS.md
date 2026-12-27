# Gelbes Panel auf ein anderes Display portieren

## Automatischer Abschluss von Projektänderungen

Nach jedem Änderungsauftrag in diesem Projekt automatisch den gesamten
Diff einschließlich neuer Dateien prüfen, die betroffenen Funktionen testen,
die geprüften Änderungen committen und auf den Projektbranch bei `origin`
pushen. Bei reinen Fragen und Prüfaufträgen nichts veröffentlichen.
Ausdrückliche Vorgaben zum lokalen Arbeiten haben Vorrang.

- Vor dem Commit die öffentliche Dateiauswahl und den Inhalt auf private
  Daten, Zugangsdaten, fremde Änderungen und Lizenzprobleme prüfen. Nur
  Dateien des Auftrags gezielt vormerken. `git diff --cached --check` ausführen.
- Bei Firmwareänderungen C++-Tests, ESPHome-Prüfung mit den Beispielwerten
  in einer separaten Kopie und den passenden Build ausführen. Kein automatischer
  Upload auf Geräte. Für reine Dokumentation Verweise und Beispiele prüfen.
- Bei Fehlern zuerst die Ursache beheben. Bei ungeklärten Risiken oder
  Konflikten den Push stoppen und den Grund nennen. Keine fremden Commits
  überschreiben. Nach dem Push die Commit-ID mit dem Remote-Branch vergleichen
  und Tests, Commit und offene Änderungen melden.

## Umfang einer Portierung

Diese Anleitung gilt für das gesamte Repository. Erhalte das ESP32-4827S043
als Referenz. Kläre zuerst, ob sich nur die Home-Assistant-Installation, die
Hardware oder auch das Layout ändert.

| Änderung | Wo du anfängst |
|---|---|
| Gleiches Board, anderes Zuhause | Lege lokale `secrets.yaml` und `entities.yaml` nach [README](README.md) an. Prüfe Raumnamen, Einheiten und Schwellwerte. Baue die Firmware neu. |
| Anderes Board, gleiche nutzbare Auflösung | Passe Board, Speicher, Display, Touch und Beleuchtung an. Prüfe die Orientierung, bevor du die Oberfläche änderst. |
| Andere Auflösung oder Hochformat | Plane zusätzlich Layout, Schriftgrößen und Trefferflächen gemeinsam neu. |

## 1. Hardware identifizieren

Notiere Modell **einschließlich Suffix und Platinenrevision**, SoC, Flash,
PSRAM-Typ und -Größe, LCD-Controller, Bus, native Auflösung, Touchcontroller,
Beleuchtung und USB-Anbindung. Vergleiche Schaltplan und Herstellerbeispiel
mit dem Aufdruck und den Startmeldungen. Dokumentiere Quellen und offene
Fragen im Port. Rate keine GPIOs aus der Gehäusefarbe oder Bildschirmdiagonale.

Auf der Referenzplatine gibt es einen SPI-Anschluss, das LCD nutzt aber
einen parallelen RGB-Bus. Die vorhandene Firmware gab einen Hinweis auf
GT911. Ein I²C-Scan zeigte ein Gerät bei `0x5D`, danach erkannte der
GT911-Treiber den Controller. Ein Scan allein belegt den Typ nicht.

Zum Abgleich der Referenz dienen die [Boardvarianten bei ESP3D](https://esp3d.io/esp3d-tft/version_1x/hardware/esp32-s3/sunton-43-4827/)
und die [Timing-Beispiele von Arduino_GFX](https://github.com/moononournation/Arduino_GFX/wiki/Dev-Device-Declaration#esp32-4827s043).
Suche für das Zielboard die Dokumentation der exakten Revision.

Vor dem ersten Schreibzugriff auf ein fremdes Board Port und Geräteidentität
prüfen, die Originalfirmware mit der ermittelten Flashgröße sichern und
die Sicherung durch erneutes Auslesen vergleichen. Halte den Weg zurück
zum USB-Bootloader fest. Bewahre Sicherung, Gerätekennungen und Logs privat auf.

## 2. Hardware und Anwendung trennen

Beginne mit [gelbes-panel.yaml](gelbes-panel.yaml). Für ein zweites dauerhaft
unterstütztes Board nutze einen eigenen YAML-Einstieg mit eindeutigem
Gerätenamen. Teile gemeinsame Komponenten über ESPHome-Packages. Erhalte
die IDs `screen` und `backlight` oder ändere alle Verweise gemeinsam.
Lass Messwertlogik, Verlauf und Meldungen in [panel.h](panel.h) unabhängig
vom Display. Ändere die Zuordnung der HA-Entitäten nur für fachliche Änderungen.

Die Werte in dieser Tabelle gelten für die Referenzplatine.

| Abschnitt | Referenz | Beim Port prüfen |
|---|---|---|
| `esp32`, `psram`, `logger` | ESP32-S3, ESP-IDF, 16 MiB Flash, 8 MiB Octal-PSRAM, CH340 an UART0 | Boardprofil, Speicherbus, Takt, Logausgabe und freier RAM nach dem Start |
| `output`, `light` | LEDC an GPIO2 | Pin, Polarität, PWM oder separater Controller. Bei fehlender Dimmung auch Nachtmodus und Aufwecken anpassen. |
| `display` | RGB565, 480 × 272, `mipi_rgb`, Modell `RPI` | Treiber, Initialisierung, Datenleitungen in Bitreihenfolge, Farbreihenfolge und Synchronisation |
| `i2c`, `touchscreen` | GT911, SDA 19, SCL 20, Reset 38 | Bus, Adresse, Reset, Interrupt, Achsen und Kalibrierung. GPIO19/20 können mit nativem USB kollidieren. |

- **RGB-Panel** – Prüfe DE, HSYNC, VSYNC, PCLK und die RGB-Pins. Die Referenz
  nutzt 9 MHz mit invertiertem Pixeltakt. Front Porch, Pulsbreite und Back
  Porch sind horizontal 1/1/43 und vertikal 3/1/12. Übernimm für andere
  Panels die Werte des jeweiligen Datenblatts. Siehe [ESPHome MIPI RGB](https://esphome.io/components/display/mipi_rgb/).
- **SPI-Panel** – Wähle einen zum Controller passenden Treiber, z. B.
  [ESPHome MIPI SPI](https://esphome.io/components/display/mipi_spi/).
  Konfiguriere SPI-Bus, CS, DC und gegebenenfalls Reset. Entferne die
  RGB-Signale und RGB-Timings. Prüfe bei gemeinsamem Bus die Chip-Select-Pins
  für Touch und SD-Karte sowie die Zeit für ein vollständiges Neuzeichnen.
- **Touch** – Wähle den Treiber unabhängig vom LCD. Prüfe beim
  [GT911](https://esphome.io/components/touchscreen/gt911/) zuerst die
  Kommunikation. Bei einem resistiven Controller ermittle die Kalibrierung
  am Zielgerät. Ohne Touch muss es einen anderen Weg zu allen Seiten geben.

Teste zunächst mit einem Rahmen, vier unterschiedlich markierten Ecken und
roten, grünen und blauen Flächen. Protokolliere Berührungen in allen Ecken
und in der Mitte, bevor du reale Licht- oder Heizbefehle zulässt. Korrigiere
Rotation, Achsentausch und Spiegelung jeweils nur einmal.

## 3. Puffer und Build prüfen

Ein einzelnes RGB565-Vollbild braucht `Breite × Höhe × 2` Byte. Das sind
261 120 Byte bei 480 × 272 und 768 000 Byte bei 800 × 480. Rechne weitere
Puffer und den Speicherbedarf von ESPHome hinzu.

Beim ersten Start der Referenz funktionierten WLAN und Touch, während
ESP-IDF den LCD-Puffer mit `ESP_ERR_INVALID_ARG` ablehnte. Der RGB-Treiber
in ESPHome 2026.6.5 reserviert im Original zehn volle Zeilen pro DMA-Puffer.
Für diesen Treiber muss die physische Bildhöhe durch die Zeilenzahl teilbar
sein. Bei 272 Zeilen ergeben acht Zeilen genau 34 Pufferabschnitte. Bei
480 Zeilen gehen bereits zehn Zeilen ohne Rest auf.

[build.ps1](build.ps1) setzt den Wert vorübergehend auf acht und stellt
den Treiber in `finally` wieder her. Das Skript ist auf `gelbes-panel.yaml`,
den Gerätenamen und den Ausgabepfad der Referenz zugeschnitten. Für einen
Port alle drei Stellen prüfen. Den Patch nur bei nachgewiesenem Bedarf
anwenden und bei einem Versionswechsel den Treibercode erneut prüfen.
Keine parallelen Builds in derselben virtuellen Umgebung starten.
Für ESP-IDF einen eigenen Build-Pfad ohne Leerzeichen wählen.

## 4. Layout und Touch gemeinsam ändern

Die Oberfläche entsteht direkt in der C++-Lambda unter `display`. Die
Trefferprüfung steht separat in `touchscreen.on_touch`. Der Ursprung liegt
oben links. Nutze für beide dieselben Rechtecke, etwa in einem gemeinsamen
Layout-Header. Definiere die rechte und untere Grenze exklusiv.

| Bereich | Referenz in Pixeln | Verhalten |
|---|---|---|
| Kopfzeile | y = 0–39 | Bei einer Meldung öffnet ein Tipp die Infoseite. |
| Inhalt | y = 42–217 | Startseite mit vier Spalten und zwei Reihen. Batterie unten rechts öffnet die Details. |
| Navigation | y = 222–271 | Sieben Hauptseiten mit je 68 oder 69 Pixeln Breite. |

Passe in [panel.h](panel.h) die Breite in `tab_edge` an die Auflösung nach
der Rotation an. Zeichne Tab `i` von `tab_edge(i)` bis ausschließlich
`tab_edge(i+1)`. Auch `tab_at` nutzt diese Grenzen. Prüfe die Reihenfolge
in `tab_views` und [controls.yaml](controls.yaml). Rollos liegt im siebten
Tab und hat in Home Assistant den Index 8. Die Indizes 6 und 7 gehören zu
Batterie und Zellstatus. Passe auch `cover_button` und die Tests an.

Prüfe vor jedem Arrayzugriff die Grenzen. Ersetze auch die festen Teiler
für Kurven, Licht und Heizungszeilen sowie die Trefferflächen für
Batteriedetails, Zellstatus und OK. Bei schmalen Displays sind zwei Spalten
mit vier Reihen eine Option. Prüfe Diagrammachsen, lange Zahlen, negative
Werte und Meldungen mit Noto Sans aus [fonts](fonts/), einschließlich
`°`, `₂`, Umlauten und Prozentzeichen. Behalte die Schriftlizenz bei.

## 5. Port abnehmen

1. Richte die lokalen YAML-Dateien nach der [README](README.md) ein.
   Prüfe Referenz und Port jeweils mit
   `.\.venv\Scripts\python.exe -m esphome config <datei.yaml>`.
   Nutze für den Referenz-Build `.\build.ps1`. Für einen Port ohne Patch
   genügt `.\.venv\Scripts\python.exe -m esphome compile <datei.yaml>`.
2. Führe [tests/test_panel.cpp](tests/test_panel.cpp) wie in der README aus.
   Ergänze bei Layoutänderungen Tests für Kanten, Zwischenräume, letzte
   Pixel und ungültige Indizes. Der Logiktest prüft keine Verdrahtung.
3. Prüfe nach einem freigegebenen USB-Flash Kaltstart, PSRAM, Bildstabilität,
   Farben, Touch und alle sieben Seiten. Der erste Tipp bei dunklem Bildschirm
   darf nur aufwecken. Prüfe Nachtmodus, Verbindungsverlust und Wiederanmeldung.
4. Prüfe Zielgeräte und Einheiten vor der Freigabe von Home-Assistant-Aktionen.
   Teste Licht, Heizung und Rollläden erst danach. Kontrolliere, dass pro Tipp nur
   der gewünschte Befehl ausgelöst wird. Teste OTA erst nach stabilem USB-Start.
5. Dokumentiere Modell, Revision, Quellen, Build-Befehl, Testergebnisse und
   offene Hardwaretests. Prüfe bei einer neuen Platinenform auch die Maße,
   Clippositionen und Anschlüsse in [3d-print](3d-print/). Veröffentliche
   keine lokalen YAML-Dateien, Flash-Abbilder, Firmware oder Geräteprotokolle.

## 6. OTA-Updates nach dem ersten USB-Flash

Erhalte beim Portieren den `wifi`-Block und unter `ota` die Plattform
`esphome` mit `password: !secret ota_password`. Beide müssen bereits in
der per USB installierten Firmware aktiv sein. Prüfe vor dem ersten
WLAN-Update, ob das richtige Panel nach einem Kaltstart erreichbar ist.

1. Verwende die YAML-Datei des Zielboards und dessen Build-Verfahren aus
   Abschnitt 5. Behalte das bisherige OTA-Passwort bei. Verwende für die
   Referenz die [OTA-Anleitung in der README](README.md#ota-update-über-wlan).
2. Lade nach erfolgreichem Build in derselben PowerShell-Sitzung die Firmware
   mit `.\.venv\Scripts\python.exe -m esphome upload <datei.yaml> --device <ziel>`
   hoch. Ersetze `<ziel>` durch den **aktuell auf dem Gerät aktiven**
   Hostnamen mit `.local` oder die geprüfte IP-Adresse. Das gilt auch, wenn
   der neue Build den Gerätenamen ändert. Lass ESPHome die OTA-Datei auswählen.
   Die Datei `*.factory.bin` im Projektordner ist für die Erstinstallation.
3. Prüfe nach dem automatischen Neustart die neue Funktion, die Verbindung zu
   Home Assistant, Bild und Touch. Dokumentiere Build, Übertragung und
   Gerätetest getrennt. Falls WLAN oder OTA-Zugang ausfallen, verwende den
   zuvor geprüften USB-Weg zur Wiederherstellung.
