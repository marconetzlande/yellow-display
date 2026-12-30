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

Ersetze in `entities.yaml` die Beispielwerte durch die Entitäts-IDs aus Home Assistant. Die Schlüssel links bleiben gleich. Für Licht, Heizung und Rollläden verwendet das Panel dieselben IDs zum Lesen und Steuern. Die Raumnamen auf dem Bildschirm stehen direkt in der YAML-Datei.

| Einträge in [entities.example.yaml](entities.example.yaml) | Erwartete Werte |
|---|---|
| `humidity`, `co2`, `indoor_temp`, `outdoor_temp` | %, ppm und Temperaturen in °C |
| `house_w`, `solar_w`, `grid_w`, `battery_w` | Watt. Positive Werte bedeuten beim Netz Bezug und bei der Batterie Ladung. |
| `battery_soc`, `battery_v`, `battery_a`, `charged_kwh`, `discharged_kwh` | %, V, A und zwei Energiezähler in kWh |
| `cell_min_v`, `cell_max_v`, `battery_temp`, `cell_alarm` | V, V, °C und `no_alarm`, `warning` oder `alarm` |
| `heat_*`, `lamp_*` | Vier Thermostate mit `current_temperature` und `temperature` sowie sechs Leuchten |
| `cover_living`, `cover_bedroom`, `cover_bath` | Rollläden mit Auf, Stopp und Ab |
| `washer_running`, `washer_w` | Statushelfer mit `on` und `off` sowie Leistung in W |
| `car_v`, `car_alarm` | Spannung in Volt und Automation mit Attribut `last_triggered` |

**Update einer älteren Installation** – Ergänze die drei `cover_*`-Einträge in deiner lokalen `entities.yaml`. Ersetze `car_raw` durch `car_v` und wähle einen Sensor in Volt. Die Firmware teilt den Messwert nicht mehr durch 100.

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

Füge `gelbes-panel.local` über die ESPHome-Integration in Home Assistant hinzu und gib den API-Schlüssel ein. Prüfe die Zielgeräte und erlaube dem Panel in der Integration Home-Assistant-Aktionen für Licht, Heizung und Rollläden.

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


## Bluetooth-Proxy für Home Assistant

Das Panel leitet Bluetooth-Low-Energy-Signale (BLE) über die verschlüsselte ESPHome-API an Home Assistant weiter. Home Assistant kann über das Panel auch bis zu drei aktive BLE-Verbindungen gleichzeitig aufbauen. Klassisches Bluetooth und Audio unterstützt der [ESPHome-Proxy](https://esphome.io/components/bluetooth_proxy/) nicht.

Prüfe nach dem Firmware-Update, ob das Panel über ESPHome verbunden ist und in Home Assistant unter **Einstellungen → Konnektivität → Bluetooth → Adapter** als Proxy erscheint. Teste mit einem BLE-Sensor in der Nähe, ob neue Messwerte ankommen. Prüfe auch Touch und WLAN, während Home Assistant über das Panel auf ein BLE-Gerät zugreift.

## Gewicht der Body Analyzer Scale B7

Trage die Bluetooth-Adresse deiner Waage als `scale_mac` in der lokalen `secrets.yaml` ein und baue die Firmware neu. Auch bei einem Update braucht die Datei diesen Eintrag. Ohne Waage kannst du die Beispieladresse aus [secrets.example.yaml](secrets.example.yaml) übernehmen.

Das Panel liest die [BLE-Pakete der IF_B7](https://docs.jupiter.au/anko-body-scale/concepts/advert-format/) direkt aus. Es braucht dafür weder eine Kopplung noch die MovingLife-App. Die Waage muss in Bluetooth-Reichweite des Panels stehen.

Beim Wiegen wacht das Display auf und zeigt das Gewicht in kg. Bricht die Messung ab, verschwindet der Zwischenwert nach sechs Sekunden ohne neue Messdaten. Nur ein stabiler Endwert löst die Frage **Mit oder ohne Kleidung?** aus. Tippe innerhalb von 30 Sekunden auf **Mit Kleidung** oder **Ohne Kleidung**. Ohne Antwort gilt **Unbekannt**. Die Auswahl erscheint drei Sekunden lang, danach kehrt das Panel zur vorherigen Seite zurück. Bei aktiver Touchsperre ist keine Auswahl möglich.

Das Panel zeigt unter dem Gewicht die 19 Bytes des aktuellen BLE-Pakets in Funkreihenfolge. Das erste Paket der Messung dient als Vergleich. Alle 100 ms zeigt das Panel das jüngste Paket und markiert jedes Byte gelb, das sich seit der letzten Aktualisierung geändert hat. Identische Pakete lassen die Markierungen stehen. Auch Zähler und Prüfsumme können gelb erscheinen. Die letzten Daten bleiben bis zum Ende der Wiegeansicht sichtbar. Die Zeile enthält auch die Bluetooth-Adresse der Waage.

Unter **Verlauf** in Home Assistant kannst du die sechs Sensoren des Gelben Panels zusammen auswählen.

- **Gewicht** zeigt den unveränderten Endwert in kg. Die Zustandsklasse `measurement` ermöglicht [Langzeitstatistiken](https://www.home-assistant.io/integrations/history/).
- **Kleidung** zeigt die Antwort zur letzten Messung. Für diesen Text gilt die Aufbewahrungsdauer des Recorders.
- **Impedanz Rohwert** zeigt Byte 12 und 13 der IF_B7-Herstellerdaten als vorzeichenlose 16-Bit-Zahl in Big-Endian-Reihenfolge (ab Index 0, ohne Herstellerkennung). Die Umrechnung in Ohm ist für diese Waage nicht bestätigt. Ältere Verlaufseinträge enthalten nur das untere Byte. Bei Code 0 zeigt das Panel zwei Striche und Home Assistant erhält den Zustand „unbekannt“.
- **Körperfett Schätzung** erscheint über dem Gewicht und im Verlauf als Prozentwert. Trage für ein Erwachsenenprofil `scale_height_cm`, `scale_age` und `scale_male` in der lokalen `entities.yaml` ein. Das Profil gilt für jede Messung. Die Kleidungsauswahl ändert das verwendete Gewicht nicht.
- **Körperfett Methode** kennzeichnet die Schätzung auf dem Display und in Home Assistant. BIA verwendet die [Formel von Wu et al.](https://pubmed.ncbi.nlm.nih.gov/25986468/) unter der für die B7 unbestätigten Annahme von Ohm und 50 kHz. Fehlt die Impedanz oder liegt das Ergebnis außerhalb des offenen Intervalls von 0 bis 100 Prozent, verwendet das Panel die [BMI-Formel von Deurenberg et al.](https://pubmed.ncbi.nlm.nih.gov/2043597/) für Erwachsene. Ein Wechsel der Methode kann Sprünge im Verlauf verursachen.

- **Waage Rohdaten** enthält die vollständigen BLE-Herstellerdaten des Endwerts als 38 Hexzeichen. Auf die Herstellerkennung `00 01` in Funkreihenfolge folgen die 17 Nutzbytes einschließlich Zähler und Prüfsumme. Die Bytepositionen oben beziehen sich auf die Nutzbytes. Fehlt bei der Auswahl noch die Impedanz, wartet das Panel bis zu zwei Sekunden auf das zugehörige Paket. Die Rohdaten enthalten die Geräteadresse und Messwerte. Behandle sie privat.

Das Panel übermittelt die Werte nach der Auswahl oder nach Ablauf der Frist. Es unterscheidet keine Personen. Alle Messungen dieser Waage landen im selben Verlauf, sofern der Recorder die Sensoren erfasst. Für die Rohdaten gilt wie für Kleidung die Aufbewahrungsdauer des Recorders. Das Panel selbst speichert keinen Verlauf.

## Bedienung

Die Leiste am unteren Rand öffnet sieben Seiten. Oben zeigt ein grüner Punkt die Verbindung zu Home Assistant an.

- **Start** zeigt oben Wohnungs- und Außentemperatur, relative Luftfeuchte und CO₂. Unten stehen Solarleistung, AC-Verbrauch, Netz und Ladestand. Tippe auf die Batterie unten rechts, um die Details zu öffnen.
- **Energie** zeigt die vier Leistungen für PV, Haus, Batterie und Netz. Ein Tipp auf die Übersicht öffnet die Batteriedetails. Mit der Taste Energie kommst du zurück zur Übersicht.
  - **Zellstatus** in den Batteriedetails zeigt die minimale und maximale Spannung der Zellen, deren Differenz in mV, die Batterietemperatur und den Alarm des Batteriemanagementsystems. Der Alarm stammt direkt vom BMS. Die Einzelwerte stehen nicht zur Verfügung. Das Panel speichert alle 30 Sekunden die Differenz für bis zu 60 Minuten. Das Maximum bezieht sich auf diese Stichproben seit dem letzten Start, höchstens auf eine Stunde.
  - Solar und Haus verwenden die AC-Leistungswerte des Energy Monitor. Positive Netzleistung bedeutet Bezug, negative Einspeisung. Negative Batterieleistung bedeutet Entladung, positive Leistung Ladung. Beide kWh-Zähler sind Gesamtwerte seit der letzten Zählerrücksetzung.
  - Die vier Werte stammen aus separaten Messungen. Verluste im Wechselrichter und verschiedene Messzeitpunkte können die Differenz zwischen Quellen und Verbrauchern erklären.
- **Kurven** zeigt wahlweise Solarleistung, Verbrauch, Batterieleistung oder Ladestand. Das Panel merkt sich 120 Werte im Abstand von 30 Sekunden. Nach einem Neustart beginnt die Aufzeichnung neu. Lücken stehen für Daten ohne gültigen Messwert.
- **Heizung** zeigt je Raum Ist- und Solltemperatur. Minus und Plus ändern das Soll um 0,5 °C im Bereich 5 bis 30 °C. Im Wohnzimmer dient das Wandthermostat als Ziel. Das Panel wechselt den Heizmodus nicht. Zeitprogramme können Änderungen wieder überschreiben.
- **Licht** schaltet Küchenzeile, Küchentisch, Schreibtisch, beide Deckenleuchten und den LED-Streifen auf der Terrasse. Gelb bedeutet an. Die Steuerung braucht die ESPHome-Freigabe für Home-Assistant-Aktionen.
- **Info** zeigt Waschmaschine und Autobatterie. `car_v` liefert die Spannung direkt in Volt. Tippe auf das gelbe Banner, um die Seite zu öffnen. OK bestätigt die jeweilige Meldung nur am Panel.
- **Rollos** zeigt den Zustand in Wohnzimmer, Schlafzimmer und Bad. Auf, Stopp und Ab steuern jeweils nur den Rollladen dieser Zeile. Bei fehlenden Daten zeigt das Panel `--` und sperrt die Tasten.

Die Waschmeldung nutzt den Wechsel von `washer_running` von an auf aus bei weniger als 5 W. Die Autobatterie-Meldung nutzt den Zeitpunkt der Automation `car_alarm` und zusätzlich eine Spannung unter 12,60 V für fünf Minuten. Nach Bestätigung bleibt die Warnung für dieselbe Unterspannung stumm. Es findet kein Ladevorgang durch das Display statt. Meldungen liegen im Arbeitsspeicher. Bei einem Neustart oder einer unterbrochenen Verbindung kann das Panel Ereignisse verpassen.

## Bedienung über Home Assistant

- light.gelbes_panel_display regelt die Beleuchtung. Bei ausgeschaltetem Display weckt der erste Tipp das Panel.
- switch.gelbes_panel_netzansicht öffnet die Energieübersicht oder kehrt zur Startseite zurück.
- switch.gelbes_panel_nachtmodus aktiviert die Zeitautomatik. Zwischen 22 und 7 Uhr (Europe/Berlin) dimmt das Panel nach 30 Sekunden ohne Berührung auf höchstens 22 %. Beide Werte sind einstellbar. Der erste Tipp weckt es.

### Seiten und Bedienung

Die zusätzlichen Entitäten sind in [controls.yaml](controls.yaml) definiert. Die Namen in der Tabelle sind die Zusätze zum Gerätenamen Gelbes Panel.

| Entität | Funktion |
|---|---|
| Seite | Öffnet Start, Energie, Kurven, Heizung, Licht, Info, Rollos, Batterie oder Zellstatus. Der Wert folgt auch der Touchbedienung. Netzansicht ist für alle drei Energieansichten an. |
| Startseite | Seite nach einem Neustart und Ziel der automatischen Rückkehr. |
| Rueckkehr | Sekunden seit der letzten Berührung oder Seitenwahl bis zur Rückkehr. 0 schaltet die Funktion aus. |
| Automatik | Wechselt zwischen den sieben Hauptseiten und hat Vorrang vor der Rückkehr. In der Detailansicht einer eigenen Meldung pausieren beide Funktionen. |
| Wechselintervall, Bedienpause | Standardmäßig wechselt die Seite alle 15 Sekunden. Nach einer Berührung pausiert der Wechsel für 60 Sekunden. Beide Zeiten sind einstellbar. |
| Nachtbeginn, Nachtende | Legen das Zeitfenster für den Nachtmodus fest. Gleiche Uhrzeiten deaktivieren das Zeitfenster. |
| Abschaltverzoegerung | Schaltet das Display nach der gewählten Anzahl Sekunden ohne Bedienung aus. 0 deaktiviert die Abschaltung. |
| Taghelligkeit | Normale Helligkeit von 1 bis 100 %, anfangs 100 %. Der Regler von Display ändert diesen Wert ebenfalls, wenn das Panel an und die Dimmung aus ist. |
| Timeout, Nachthelligkeit | Wartezeit in Sekunden und maximale Helligkeit in Prozent für den Nachtmodus. Bei Dimmung gilt der kleinere Wert aus Tag- und Nachthelligkeit. |
| Aufwecken | Schaltet das Licht ein und beendet die Dimmung. |
| Touchsperre, Sperrdauer | Sperrt die Bedienung für 10 bis 600 Sekunden. Zum Entsperren in Home Assistant ausschalten oder bei hellem Display oben links mindestens drei Sekunden drücken und loslassen. |

Startseite, Rückkehr, Automatik, Timeout sowie Tag- und Nachthelligkeit bleiben nach einem Neustart erhalten. Du kannst die Taghelligkeit auch bei ausgeschaltetem Display ändern. Das Panel bleibt dabei aus. Beim Aufwecken gilt die neue Taghelligkeit.

### Eigene Meldungen

Wähle zuerst **Prioritaet** (Information, Warnung oder Alarm) und **Meldedauer** (0 bis 86400 Sekunden, 0 für unbegrenzt). Schreibe dann bis zu 80 Zeichen in **Meldung**. Ein Alarm weckt das Display. Eine neue Meldung ersetzt nur die Meldung derselben Priorität. Nicht unterstützte Zeichen erscheinen als Fragezeichen.

Alternativ kannst du in den Entwicklerwerkzeugen von Home Assistant die Aktion direkt ausführen. Die Priorität ist 0 für Information, 1 für Warnung und 2 für Alarm.

```yaml
action: esphome.gelbes_panel_meldung
data:
  nachricht: "Testmeldung"
  prioritaet: 0
  dauer: 60
```

Tippe bei einer Meldung auf die Kopfzeile oder auf Info und wähle eine eigene Meldung aus, um den ganzen Text zu lesen. **OK** bestätigt die Meldung. **Meldung loeschen** entfernt die eigene Meldung mit der höchsten Priorität ohne Bestätigung. **Meldungsquellen** nennt alle aktiven Quellen. **Meldung aktiv** umfasst auch Waschmaschine und Autobatterie. Eigene Meldungen liegen nur im Arbeitsspeicher.

### Aktivität und Ereignisse

- **Aktiv** bleibt nach einer Berührung 30 Sekunden an. **Letzte Beruehrung** zeigt den Zeitpunkt als UTC-Text mit Sekundengenauigkeit, sobald die Uhr synchronisiert ist. Der Knopf Aufwecken zählt nicht als Berührung.
- **Gedimmt** zeigt die automatische Dimmung an. **Aktive Seite** gibt die aktuelle Ansicht als Text aus.
- **Touch** meldet den Bereich oder die Geste (`aufwecken`, `navigation`, `batterie`, `zellstatus`, `kurven`, `licht`, `heizung`, `rollos`, `ok`, `beruehrung`). Das Ereignis bestätigt keine Ausführung eines Befehls.
- **Bestaetigung** meldet beim Tipp auf OK die Quelle (`meldung`, `waschmaschine` oder `autobatterie`).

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
