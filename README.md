# Gelbes Panel

Ein Touchdisplay mit ESPHome. Es zeigt verschiedene Daten aus Home Assistant.

**Hardware** · ESP32-4827S043 mit ESP32-S3, 16 MiB Flash, 8 MiB Octal-PSRAM, RGB-LCD mit 480 × 272 Pixeln und GT911. Der CH340 nutzt UART0, der Touchsensor GPIO19 und GPIO20. Vergleiche bei anderen Board-Revisionen zuerst die Pinbelegung in [gelbes-panel.yaml](gelbes-panel.yaml).

Für andere Boards, Touchcontroller und Auflösungen gibt es eine [Anleitung zur Portierung in AGENTS.md](AGENTS.md).

## Einrichtung unter Windows

Du brauchst Python 3.11 und PowerShell. Noto Sans ist im Ordner [fonts](fonts/) enthalten. Öffne PowerShell im Projektordner. Die Kopierbefehle legen nur Dateien an, die noch fehlen.

```powershell
py -3.11 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
if (!(Test-Path secrets.yaml)) { Copy-Item secrets.example.yaml secrets.yaml }
if (!(Test-Path entities.yaml)) { Copy-Item entities.example.yaml entities.yaml }
```

Trage in `secrets.yaml` die WLAN-Daten, einen eigenen API-Schlüssel und ein eigenes OTA-Passwort ein. Diese Befehle erzeugen jeweils einen neuen Zufallswert für `api_key` und `ota_password`. Bewahre die Werte für spätere Updates auf.

```powershell
.\.venv\Scripts\python.exe -c "import secrets,base64; print(base64.b64encode(secrets.token_bytes(32)).decode())"
.\.venv\Scripts\python.exe -c "import secrets; print(secrets.token_urlsafe(32))"
```

Ersetze in `entities.yaml` die Beispielwerte durch die Entitäts-IDs aus Home Assistant. Die Schlüssel links bleiben gleich. Für Licht und Heizung verwendet das Panel dieselben IDs zum Lesen und Steuern. Die Raumnamen auf dem Bildschirm stehen direkt in der YAML-Datei.

| Einträge in [entities.example.yaml](entities.example.yaml) | Erwartete Werte |
|---|---|
| `humidity`, `co2`, `indoor_temp`, `outdoor_temp` | %, ppm und Temperaturen in °C |
| `house_w`, `solar_w`, `grid_w`, `battery_w` | Watt. Positive Werte bedeuten beim Netz Bezug und bei der Batterie Ladung. |
| `battery_soc`, `battery_v`, `battery_a`, `charged_kwh`, `discharged_kwh` | %, V, A und zwei Energiezähler in kWh |
| `cell_min_v`, `cell_max_v`, `battery_temp`, `cell_alarm` | V, V, °C und `no_alarm`, `warning` oder `alarm` |
| `heat_*`, `lamp_*` | Vier Thermostate mit `current_temperature` und `temperature` sowie sechs Leuchten |
| `washer_running`, `washer_w` | Statushelfer mit `on` und `off` sowie Leistung in W |
| `car_raw`, `car_alarm` | Spannung in Hundertstel Volt und Automation mit Attribut `last_triggered` |

## Firmware bauen und installieren

```powershell
$env:PYTHONUTF8 = '1'
.\.venv\Scripts\python.exe -m esphome config gelbes-panel.yaml
.\build.ps1
```

Das Skript verwendet ESPHome 2026.6.5 und legt `gelbes-panel.factory.bin` im Projektordner ab. Der erste Build braucht Internetzugang. ESP-IDF braucht einen Pfad ohne Leerzeichen. Falls der Temp-Pfad Leerzeichen enthält, setze vor dem Build z. B. `$env:ESPHOME_BUILD_PATH = 'C:\esp-build\gelbes-panel'`.

Bei 272 Bildzeilen muss die Zeilenzahl des DMA-Puffers die Bildhöhe ohne Rest teilen. Das Skript ändert den RGB-Treiber in der virtuellen Umgebung vorübergehend von zehn auf acht Zeilen und stellt ihn danach wieder her. Nutze für jeden Build das Skript und starte keine weiteren Builds in derselben Umgebung zur gleichen Zeit.

**Erstinstallation über USB** · Sichere vorher die Originalfirmware. Prüfe den COM-Port im Geräte-Manager und ersetze `COM3` durch den Port deines Boards. Der Upload überschreibt die Firmware.

```powershell
.\.venv\Scripts\python.exe -m esphome upload gelbes-panel.yaml --device COM3
```

Füge `gelbes-panel.local` über die ESPHome-Integration in Home Assistant hinzu und gib den API-Schlüssel ein. Prüfe die Zielgeräte und erlaube dem Panel in der Integration Home-Assistant-Aktionen für Licht und Heizung.

## OTA-Update über WLAN

Nach dem ersten Flashen über USB kannst du neue Firmware direkt über WLAN übertragen (Over-the-Air, kurz OTA). Das Panel braucht dafür nur Strom und eine Netzwerkverbindung zum PC. Ein USB-Datenkabel ist nicht mehr nötig.

1. Prüfe, ob das Panel im WLAN erreichbar ist. Behalte in `secrets.yaml` das `ota_password` der installierten Firmware bei. ESPHome liest es beim Upload automatisch aus. Der `api_key` dient der Verbindung zu Home Assistant.
2. Öffne PowerShell im Projektordner. Baue die Firmware nach jeder Änderung neu. Führe den Upload erst nach erfolgreichem Build im selben Fenster aus, damit ESPHome den von `build.ps1` gesetzten Build-Pfad verwendet.

   ```powershell
   .\build.ps1
   .\.venv\Scripts\python.exe -m esphome upload gelbes-panel.yaml --device gelbes-panel.local
   ```

3. Lass das Panel während der Übertragung am Strom. Es startet nach dem Upload automatisch neu. Prüfe danach die Verbindung zu Home Assistant und die geänderte Funktion.

**Falls der Upload scheitert**, ersetze `gelbes-panel.local` hinter `--device` durch die aktuelle IP-Adresse des Panels aus dem Router. Bei einem Passwortfehler prüfe das bisherige OTA-Passwort. Ist es verloren oder kommt das Panel nicht mehr ins WLAN, kannst du die Firmware wie bei der Erstinstallation über USB aufspielen.

Halte `secrets.yaml`, `entities.yaml`, Firmware, Flash-Sicherungen, Build-Verzeichnisse und Protokolle privat. Auch die Firmware kann Zugangsdaten enthalten.


## Bedienung

Die Leiste am unteren Rand öffnet sechs Seiten. Oben zeigt ein grüner Punkt die Verbindung zu Home Assistant an.

- **Start** zeigt oben Wohnungs- und Außentemperatur, relative Luftfeuchte und CO₂. Unten stehen Solarleistung, AC-Verbrauch, Netz und Ladestand. Tippe auf die Batterie unten rechts, um die Details zu öffnen.
- **Energie** zeigt die vier Leistungen für PV, Haus, Batterie und Netz. Ein Tipp auf die Übersicht öffnet die Batteriedetails. Mit der Taste Energie kommst du zurück zur Übersicht.
  - **Zellstatus** in den Batteriedetails zeigt die minimale und maximale Spannung der Zellen, deren Differenz in mV, die Batterietemperatur und den Alarm des Batteriemanagementsystems. Der Alarm stammt direkt vom BMS. Die Einzelwerte stehen nicht zur Verfügung. Das Panel speichert alle 30 Sekunden die Differenz für bis zu 60 Minuten. Das Maximum bezieht sich auf diese Stichproben seit dem letzten Start, höchstens auf eine Stunde.
  - Solar und Haus verwenden die AC-Leistungswerte des Energy Monitor. Positive Netzleistung bedeutet Bezug, negative Einspeisung. Negative Batterieleistung bedeutet Entladung, positive Leistung Ladung. Beide kWh-Zähler sind Gesamtwerte seit der letzten Zählerrücksetzung.
  - Die vier Werte stammen aus separaten Messungen. Verluste im Wechselrichter und verschiedene Messzeitpunkte können die Differenz zwischen Quellen und Verbrauchern erklären.
- **Kurven** zeigt wahlweise Solarleistung, Verbrauch, Batterieleistung oder Ladestand. Das Panel merkt sich 120 Werte im Abstand von 30 Sekunden. Nach einem Neustart beginnt die Aufzeichnung neu. Lücken stehen für Daten ohne gültigen Messwert.
- **Heizung** zeigt je Raum Ist- und Solltemperatur. Minus und Plus ändern das Soll um 0,5 °C im Bereich 5 bis 30 °C. Im Wohnzimmer dient das Wandthermostat als Ziel. Das Panel wechselt den Heizmodus nicht. Zeitprogramme können Änderungen wieder überschreiben.
- **Licht** schaltet Küchenzeile, Küchentisch, Schreibtisch, beide Deckenleuchten und den LED-Streifen auf der Terrasse. Gelb bedeutet an. Die Steuerung braucht die ESPHome-Freigabe für Home-Assistant-Aktionen.
- **Info** zeigt Waschmaschine und Autobatterie. Das Panel teilt den Rohwert von `car_raw` durch 100. Der Sensor hat keine Einheit, die Skalierung ist aus der Warnschwelle 1260 für 12,60 V abgeleitet. Tippe auf das gelbe Banner, um die Seite zu öffnen. OK bestätigt die jeweilige Meldung nur am Panel.

Die Waschmeldung nutzt den Wechsel von `washer_running` von an auf aus bei weniger als 5 W. Die Autobatterie-Meldung nutzt den Zeitpunkt der Automation `car_alarm` und zusätzlich den Rohwert unter 1260 für fünf Minuten. Nach Bestätigung bleibt die Warnung für dieselbe Unterspannung stumm. Es findet kein Ladevorgang durch das Display statt. Meldungen liegen im Arbeitsspeicher. Bei einem Neustart oder einer unterbrochenen Verbindung kann das Panel Ereignisse verpassen.

## Bedienung über Home Assistant

- light.gelbes_panel_display regelt die Beleuchtung. Bei ausgeschaltetem Display weckt der erste Tipp das Panel.
- switch.gelbes_panel_netzansicht öffnet die Energieübersicht oder kehrt zur Startseite zurück.
- switch.gelbes_panel_nachtmodus aktiviert die Zeitautomatik. Zwischen 22 und 7 Uhr (Europe/Berlin) dimmt das Panel nach 30 Sekunden ohne Berührung auf höchstens 22 %. Der erste Tipp weckt es. Über den Schalter lässt sich die Automatik abschalten.

## 3D-Druck

Im Ordner [3d-print](3d-print/) liegen die Clipblende v7, die Clipprobe v7 und eine Passprobe. Alle Maße sind in Millimetern. Drucke zuerst die Proben und prüfe Platinenstärke, Clippositionen und USB-Ausschnitt. Die Konstruktion geht von 1,6 mm Platinenstärke aus. Die Sichtseite liegt auf dem Druckbett.

Die Skripte nutzen nur die Python-Standardbibliothek und überschreiben die jeweiligen STL-Dateien im selben Ordner.

```powershell
.\.venv\Scripts\python.exe 3d-print/clipblende.py
.\.venv\Scripts\python.exe 3d-print/passprobe.py
```

## Tests

Die [Vorlage für GitHub Actions](tests/check.yml.example) prüft die ESPHome-Beispiele, die Panel-Logik und die Reproduktion der STL-Dateien. Um die automatischen Tests zu aktivieren, kopiere sie nach `.github/workflows/check.yml` und committe die Datei mit Workflow-Berechtigung. Der C++-Test lässt sich mit einem C++17-Compiler auch ohne Display ausführen.

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tests/test_panel.cpp -o /tmp/test_panel
/tmp/test_panel
```

## Lizenz

Der eigene Quellcode, die Dokumentation und die 3D-Modelle stehen unter der [WTFPL Version 2](LICENSE).

Die unveränderten Schriftdateien Noto Sans Regular und SemiBold stammen aus dem [Noto-Projekt](https://github.com/notofonts/noto-fonts/tree/main/hinted/ttf/NotoSans). Für sie gilt die [SIL Open Font License 1.1](fonts/OFL.txt). Copyright 2015-2021 Google LLC. All Rights Reserved. Copyright 2018 The Noto Project Authors.

Dieses Repository verteilt keine Firmware. Der Build erzeugt Bitmap-Zeichen aus Noto Sans und bindet den C++-Laufzeitcode von [ESPHome unter GPLv3](https://github.com/esphome/esphome/blob/2026.6.5/LICENSE) ein. Prüfe vor einer Weitergabe der Firmware die Lizenzpflichten aller Komponenten, insbesondere die Bereitstellung des zugehörigen Quellcodes und der Lizenzhinweise. Gib keine Firmware mit persönlichen Zugangsdaten weiter.
