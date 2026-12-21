# Shelly PM Mini Gen3 doorbell for Home Assistant

**English** · [Deutsch](README.de.md)

<a href="https://www.buymeacoffee.com/NemoN"><img src="https://img.shields.io/badge/Buy%20me%20a%20coffee-343a40?style=for-the-badge&logo=buymeacoffee&logoColor=FFDD00"></a> <a href="https://paypal.me/nemon317"><img src="https://img.shields.io/badge/PayPal-343a40?style=for-the-badge&logo=paypal&logoColor=009CDE"></a>

Detect short presses of a wired doorbell from the current drawn by its transformer. An ESPHome component samples the Shelly's BL0942 metering chip and turns each detected press into a one-second binary sensor pulse. A Home Assistant automation publishes the local event **`doorbell_pressed`** with the source entity ID.

The mechanical chime continues to work without Wi-Fi or Home Assistant. Event delivery requires a live connection.

```mermaid
flowchart LR
    A["Doorbell transformer"] -->|Current draw| B["Shelly PM Mini Gen3"]
    B -->|I_FAST_RMS and I_WAVE| C["ESPHome detector"]
    C -->|Encrypted native API| D["HA binary sensor"]
    D -->|off to on| E["doorbell_pressed"]
```

## Getting started

1. **Check the hardware.** This project targets **MiniPMG3** (S3PM-001PCEU16), the metering-only Shelly PM Mini Gen3, on a dedicated doorbell transformer at 50 Hz. The **1PM Mini** is a different device.
2. **Set up ESPHome.** Read the [firmware and hardware guide](docs/esphome.md) before flashing. The [device configuration](doorbell-pm.yaml) uses the Shelly 2.2.0 partition layout, the [partition CSV](MiniPMG3-stock-2.2.0.csv) and the [local driver](components/doorbell_meter/).
3. **Connect Home Assistant.** Follow the [integration guide](docs/home-assistant.md), then copy [automation.yaml](home-assistant/automation.yaml) into the YAML editor for a single automation. Check the sensor ID before saving.
4. **Verify a press.** In Home Assistant, listen for `doorbell_pressed` under **Developer Tools → Events**. Wait for the detector to be ready and press the bell once. The event data should contain the source sensor.

```json
{
  "entity_id": "binary_sensor.doorbell_pm_button"
}
```

## Updating an existing installation

You can keep your current firmware and use just the new [automation](home-assistant/automation.yaml). Set the trigger to your actual sensor ID, replace the previous automation and update any listeners from `haustuer_klingeln` to `doorbell_pressed`.

If you also update ESPHome, use `doorbell-pm.yaml` and `components/doorbell_meter/` together. Keep your existing `esphome.name` to preserve the hostname. Copy the values of `gong_api_key` and `gong_setup_password` to `doorbell_api_key` and `doorbell_setup_password`, respectively, in your private `secrets.yaml`. Check the sensor ID again after updating.

## What was tested?

| Test | Result |
|---|---|
| Mechanical T-86 chime, roughly one-second presses | 3 audible rings, 3 detected pulses |
| Same chime, short taps | 10 audible rings, 10 detected pulses |
| Home Assistant Core 2026.12.3, isolated test | 2 rising edges, 2 events. No events on startup, attribute updates or reconnection. |

The physical test measured ESPHome pulses. The Home Assistant test used simulated sensor states. These tests cover different parts of the path. See [measurements and limitations](docs/measurements.md) for the sampling rates and field test procedure.

## Run the tests

The driver suite needs a C++17 compiler and a POSIX shell. The event test uses [uv](https://docs.astral.sh/uv/) to run Home Assistant in a temporary directory. It does not connect to your installation.

```sh
./tests/run.sh
uv run --python 3.14 --with homeassistant==2026.12.3 python tests/test_home_assistant.py
```

## Attribution

The partition CSV is adapted from [Free-Shelly OTA, revision defb52f](https://github.com/oxynatOr/free-shelly-ota/blob/defb52f42d51f6bea783a187071a99aefc6ee581/partitions/MiniPMG3-stock-2.2.0.csv). The flags were added from the original Shelly 2.2.0 package. See the upstream [license](third-party/free-shelly-ota/LICENSE) and [notice](third-party/free-shelly-ota/NOTICE). Firmware binaries and credentials are excluded from this repository.
