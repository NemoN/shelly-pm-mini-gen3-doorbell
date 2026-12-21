# Türklingel mit Shelly PM Mini Gen3 und ESPHome

Ein kurzer Druck auf den Klingeltaster blendet in Home Assistant das Livebild der UniFi-Haustürkamera für **25 Sekunden** auf jedem eingeschalteten Fernseher ein. Der mechanische Gong funktioniert unabhängig von Home Assistant. Ausgeschaltete Fernseher bleiben aus.

Bei einem T-86 mit integriertem Klingeltrafo erfasste der Shelly im ersten Praxistest **3 von 3 langen und 10 von 10 kurzen** hörbaren Klinglern. Die Auswertung läuft direkt auf dem ESP32-C3. [Messwerte und Grenzen des Versuchs](docs/messung.md)

```mermaid
flowchart TD
    G["Klingeltaster und Gong"] -->|Stromimpuls am Trafo| M["Shelly PM Mini Gen3 · BL0942"]
    M -->|I_FAST_RMS und I_WAVE| E["ESPHome · gong_meter"]
    E -->|Klingeltaster von off auf on| H["Home Assistant"]
    T["Testereignis haustuer_klingeln"] --> H
    H --> P{"Philips an?"}
    H --> S{"Samsung an?"}
    P -->|Ja| A["HA Video Toast TV"]
    S -->|Ja| B["Tizen Notifier"]
    C["UniFi Protect über HA-Kameraproxy"] -.-> A
    C -.-> B
```

## Welche Dateien brauche ich?

| Ziel | Einstieg |
|---|---|
| Hardware und Firmware prüfen | [ESPHome einrichten](docs/esphome.md) |
| Gerät im ESPHome Device Builder verwalten | [klingel-pm.yaml](klingel-pm.yaml), [Partitionen](MiniPMG3-stock-2.2.0.csv) und [lokale Komponente](components/gong_meter/) |
| Klingel und Fernseher in HA verbinden | [Anleitung](docs/home-assistant.md) und [Automation für den YAML-Editor](home-assistant/automation.yaml) |
| Kurze Tastendrücke prüfen | [Messverfahren, Testplan und Fehlersuche](docs/messung.md) |
| Änderungen am Treiber prüfen | [C++-Tests](tests/run.sh) mit simuliertem Messchip |

## Kompatibilität

| Teil | Erprobter Stand |
|---|---|
| Messgerät | Shelly **PM Mini Gen3**, S3PM-001PCEU16, MiniPMG3, ohne Relais |
| Flash | 8 MiB, DIO, Partitionslayout von Shelly 2.2.0 |
| Messchip | BL0942 an GPIO6 und GPIO7, 50 Hz |
| Firmware | ESPHome 2026.12.2, ESP-IDF 6.1.1 |
| Home Assistant | Core 2026.12.3, verschlüsselte native ESPHome-API |
| Fernseher | Philips mit Android TV und Samsung mit Tizen |

> [!WARNING]
> Die Variante **1PM Mini** hat ein anderes Layout. Ein direkter Upload der ESPHome-Binärdateien über die Shelly-Oberfläche ist ungeeignet. Der Erstwechsel kann den Bootloader ersetzen und die Gerätekonfiguration löschen. [Voraussetzungen und Risiken](docs/esphome.md#erstwechsel)

## Lokal prüfen

Im Projektordner mit Python 3, [uv](https://docs.astral.sh/uv/) und einem C++17-Compiler ausführen. Für einen reinen Softwaretest genügen die ersten beiden Befehle.

```sh
umask 077
./tests/run.sh
python3 init_secrets.py
uv run --with esphome==2026.12.2 esphome config klingel-pm.yaml
uv run --with esphome==2026.12.2 esphome compile klingel-pm.yaml
```

Der Build überträgt nichts an ein Gerät. Für ein bereits eingerichtetes Gerät immer die vorhandenen Schlüssel verwenden. Neu erzeugte Schlüssel passen nur zu einem neuen Build. Die erzeugten Firmwaredateien enthalten Zugangsdaten und bleiben lokal.

## Herkunft

Die Partitions-CSV basiert auf [Free-Shelly OTA, Stand defb52f](https://github.com/oxynatOr/free-shelly-ota/blob/defb52f42d51f6bea783a187071a99aefc6ee581/partitions/MiniPMG3-stock-2.2.0.csv). Die Partitionsflags wurden mit dem offiziellen 2.2.0-Paket abgeglichen und ergänzt. Für diese Fremddatei liegen [Lizenz](third-party/free-shelly-ota/LICENSE) und [Hinweise](third-party/free-shelly-ota/NOTICE) bei. Das Repository enthält weder Herstellerfirmware noch TV-Apps oder signierte Installationspakete.
