# ESPHome einrichten

## Voraussetzungen

Der PM Mini misst ausschließlich den Klingeltrafo. Andere Verbraucher im gleichen Messpfad können Fehlalarme auslösen. Der Versuch wurde mit einem mechanischen T-86, einem 50-Hz-Netz und einem Shelly PM Mini Gen3 ohne Relais durchgeführt. Das Modul misst die Aufnahme des Trafos auf der Netzseite. Der Gong bleibt unabhängig von WLAN und Home Assistant funktionsfähig.

**Netzspannung ist lebensgefährlich.** Ein- und Ausbau gehören in die Hände einer Elektrofachkraft. Bei angeschlossener Netzspannung niemals einen USB- oder UART-Adapter anschließen. Für einen seriellen Zugriff muss das Gerät vollständig vom Netz getrennt sein. Siehe die [Sicherheitshinweise von ESPHome](https://esphome.io/guides/physical_device_connection/).

## Erstwechsel

Die [Gerätedokumentation](https://devices.esphome.io/devices/shelly-pm-mini-gen3/) beschreibt die Anschlüsse. Beim getesteten Gerät waren Modell, Firmwarestand und Speicherlayout vor dem ersten Schreibzugriff bekannt. Die [FreeShelly-Geräteseite](https://oxynator.github.io/free-shelly-ota/devices/MiniPMG3/) beschreibt die Unterschiede zwischen den Layouts.

| Bereich | Anfang | Größe |
|---|---|---|
| Partitionstabelle | `0xf000` | 4 KiB im Originalpaket |
| `app_0` | `0x20000` | 3 MiB |
| `app_1` | `0x400000` | 3 MiB |

Bei diesem Einzelgerät lief Shelly 2.2.0 in Slot 1. Der Probelauf meldete Slot 0 als Ziel. Nach dem einmaligen OTA-Wechsel mit FreeShelly startete ESPHome aus `app_0`. Das ESPHome-Protokoll bestätigte die Adresse `0x20000`. Die neuen WLAN-Daten wurden über das Einrichtungsportal eingegeben.

Das Ergebnis gilt für das getestete Gerät. Vor einem eigenen Wechsel eine private Gerätesicherung und die Möglichkeit zur seriellen Wiederherstellung klären. Der Wechsel ersetzt den Bootloader und löscht den Konfigurationsspeicher. Der Installer meldete abgewiesene eFuse-Schreibversuche. Ob einzelne Bits dauerhaft geändert wurden, wurde nicht ausgelesen. [Hintergrund zu eFuses](https://oxynator.github.io/free-shelly-ota/background/#efuse)

Die hier verwendete Konfiguration deaktiviert den automatischen OTA-Rollback und erlaubt dem verschlüsselten ESPHome-Updater Partitionszugriffe. Änderungen an Bootloader und Partitionstabelle können das Gerät unerreichbar machen. Ein normaler ESPHome-Build ergibt kein Paket für den Shelly-Erstwechsel.

## Device Builder

Das Projekt verwendet die gleiche Dateistruktur wie der ESPHome-Konfigurationsordner. Die folgenden Dateien gemeinsam übernehmen.

```text
klingel-pm.yaml
MiniPMG3-stock-2.2.0.csv
components/gong_meter/
    __init__.py
    gong_meter.h
    gong_meter.cpp
    meter_core.h
```

1. Vorhandene Dateien sichern. Beim Hinzufügen zu einer bestehenden Installation nur die zwei benötigten Einträge in der ESPHome-`secrets.yaml` ergänzen. Die Datei enthält oft die Schlüssel weiterer Geräte.
2. Für ein neues Gerät erzeugt `python3 init_secrets.py` eine lokale Datei, falls noch keine existiert. [secrets.example.yaml](../secrets.example.yaml) zeigt die Namen. `gong_api_key` ist ein Base64-kodierter 32-Byte-Schlüssel. `gong_setup_password` schützt den Einrichtungszugang. Für bestehende Geräte die ursprünglichen Werte beibehalten.
3. Im Device Builder die Konfiguration validieren. Die Bereitstellung im Dashboard erfordert keinen neuen Flash, wenn der passende Build schon läuft.
4. Bei einem frisch gestarteten Gerät ohne WLAN mit `Klingel-PM-Setup` verbinden. Im [Einrichtungsportal](https://esphome.io/components/captive_portal/) das Zielnetz auswählen. Den Zugang nur in vertrauenswürdiger Umgebung benutzen.
5. Im Protokoll den erfolgreichen API-Verbindungsaufbau und den Messbus mit 38.400 Baud prüfen. Mindestens 20 Sekunden lang nicht klingeln und auf **Erkennung bereit** warten. Dann [Home Assistant einrichten](home-assistant.md).

Bei der Aufnahme des Testgeräts validierte Device Builder 2026.12.1 die YAML und generierte den Quellcode. Auf dem Gerät lief bereits 2026.12.2. Vor künftigen Updates die Builder-Version und das Layout prüfen. [Verschlüsseltes ESPHome-OTA](https://esphome.io/components/ota/esphome/) nutzt in dieser Konfiguration den API-Schlüssel.

## Fehlersuche

| Beobachtung | Prüfen |
|---|---|
| Komponente unbekannt | Liegt der vollständige Unterordner neben der YAML unter `components/gong_meter/`? |
| Online im Dashboard, API-Anmeldung schlägt fehl | Schlüssel des installierten Builds und Port 6053 prüfen. |
| Erkennung wird nicht bereit | Leseraten, beide Ruhewerte und UART-Fehler prüfen. Den BL0942 nur mit einem Treiber betreiben. |
| Häufige UART-Fehler | GPIO6 als TX, GPIO7 als RX mit Pull-up und 8N1 prüfen. Die Anfangsrate 9.600 ist beabsichtigt. |
| Messwerte wirken unplausibel | Spannung, Strom, Leistung und Energie verwenden Schätzwerte ohne individuelle Werkskalibrierung. Sie eignen sich weder zur Abrechnung noch als Schutzeinrichtung. |
