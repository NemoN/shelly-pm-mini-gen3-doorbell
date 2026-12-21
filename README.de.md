# Shelly PM Mini Gen3 als Türklingelsensor für Home Assistant

[English](README.md) · **Deutsch**

<a href="https://www.buymeacoffee.com/NemoN"><img src="https://img.shields.io/badge/Buy%20me%20a%20coffee-343a40?style=for-the-badge&logo=buymeacoffee&logoColor=FFDD00"></a> <a href="https://paypal.me/nemon317"><img src="https://img.shields.io/badge/PayPal-343a40?style=for-the-badge&logo=paypal&logoColor=009CDE"></a>

Der Shelly PM Mini Gen3 erkennt auch kurze Tastendrücke an einer kabelgebundenen Türklingel. Dafür misst er die Stromaufnahme des Klingeltrafos. Eine ESPHome-Komponente liest den Messchip BL0942 aus und schaltet den Binärsensor bei jedem erkannten Tastendruck für eine Sekunde ein. Eine Automation in Home Assistant löst dann das lokale Ereignis **`doorbell_pressed`** aus. Die Ereignisdaten enthalten die Entitäts-ID des Sensors.

Der mechanische Gong funktioniert auch ohne WLAN und Home Assistant. Damit das Ereignis ankommt, muss die Verbindung zu Home Assistant beim Klingeln bestehen.

```mermaid
flowchart LR
    A["Klingeltrafo"] -->|Stromaufnahme| B["Shelly PM Mini Gen3"]
    B -->|I_FAST_RMS und I_WAVE| C["Erkennung in ESPHome"]
    C -->|Verschlüsselte native API| D["Binärsensor in Home Assistant"]
    D -->|von off auf on| E["doorbell_pressed"]
```

## Erste Schritte

1. **Hardware prüfen.** Du brauchst einen **Shelly PM Mini Gen3** (MiniPMG3, S3PM-001PCEU16), der bei 50 Hz ausschließlich den Klingeltrafo misst. Verwechslungsgefahr besteht mit dem **1PM Mini**. Die Firmware ist nur für den PM Mini Gen3 ausgelegt.
2. **ESPHome einrichten.** Lies vor dem Flashen die [Hinweise zu Hardware, Sicherheit und Firmware](docs/esphome.md). Die [Gerätekonfiguration](doorbell-pm.yaml) verwendet das Partitionslayout der Shelly-Firmware 2.2.0 mit der [Partitionstabelle](MiniPMG3-stock-2.2.0.csv) und dem [lokalen Treiber](components/doorbell_meter/).
3. **Home Assistant verbinden.** Folge der [Anleitung zur Integration](docs/home-assistant.md). Kopiere den Inhalt von [automation.yaml](home-assistant/automation.yaml) in den YAML-Editor einer einzelnen Automation. Prüfe vor dem Speichern die Entitäts-ID des Binärsensors.
4. **Einmal klingeln.** Öffne in Home Assistant **Entwicklerwerkzeuge → Ereignisse** und starte das Lauschen auf `doorbell_pressed`. Warte, bis **Detector ready** eingeschaltet ist, und drücke die Klingel einmal. In den Ereignisdaten sollte die Entitäts-ID deines Sensors stehen.

```json
{
  "entity_id": "binary_sensor.doorbell_pm_button"
}
```

## Bestehende Installation aktualisieren

Du kannst die bisherige Firmware weiterverwenden und nur die [Automation](home-assistant/automation.yaml) ersetzen. Trage im Auslöser die tatsächliche Entitäts-ID deines Sensors ein. Stelle alle Automationen, die bisher auf `haustuer_klingeln` reagieren, auf `doorbell_pressed` um.

Wenn du auch ESPHome aktualisierst, verwende `doorbell-pm.yaml` zusammen mit `components/doorbell_meter/`. Behalte den bisherigen Wert von `esphome.name` bei, damit der Hostname gleich bleibt. Übernimm in deiner privaten `secrets.yaml` den Wert von `gong_api_key` für `doorbell_api_key` und den von `gong_setup_password` für `doorbell_setup_password`. Prüfe nach dem Update erneut die Entitäts-ID des Sensors.

## Was wurde getestet?

| Test | Ergebnis |
|---|---|
| Mechanischer Gong T-86, jeweils etwa eine Sekunde gedrückt | 3-mal gehört, 3 Impulse erkannt |
| Derselbe Gong, jeweils kurz angetippt | 10-mal gehört, 10 Impulse erkannt |
| Home Assistant Core 2026.12.3, isolierter Test | 2 Wechsel von `off` auf `on`, 2 Ereignisse. Keine Ereignisse beim Start, bei reinen Attributänderungen oder beim Wiederverbinden. |

Beim Test am Gong wurden die Impulse in ESPHome gezählt. Der separate Test in Home Assistant verwendete simulierte Sensorzustände. Die [Dokumentation zu Messungen und Grenzen](docs/measurements.md) beschreibt die Abtastraten und den Ablauf für einen eigenen Klingeltest.

## Tests ausführen

Für die Treibertests brauchst du einen C++17-Compiler und eine POSIX-Shell. Der Ereignistest startet Home Assistant mit [uv](https://docs.astral.sh/uv/) in einem temporären Verzeichnis. Er stellt keine Verbindung zu deiner Installation her.

```sh
./tests/run.sh
uv run --python 3.14 --with homeassistant==2026.12.3 python tests/test_home_assistant.py
```

## Quellen und Lizenzhinweise

Die Partitionstabelle basiert auf [Free-Shelly OTA, Revision defb52f](https://github.com/oxynatOr/free-shelly-ota/blob/defb52f42d51f6bea783a187071a99aefc6ee581/partitions/MiniPMG3-stock-2.2.0.csv). Die Flags stammen aus dem Originalpaket von Shelly 2.2.0. Beachte die [Lizenz](third-party/free-shelly-ota/LICENSE) und den [Urheberrechtshinweis](third-party/free-shelly-ota/NOTICE) des ursprünglichen Projekts. Das Repository enthält weder kompilierte Firmware noch Zugangsdaten.
