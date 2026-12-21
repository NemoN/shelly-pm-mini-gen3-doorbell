# ESPHome setup

## Hardware and safety

Use a Shelly **PM Mini Gen3** (MiniPMG3, S3PM-001PCEU16) that measures only the doorbell transformer. An unrelated load can look like a press. The tested installation uses a mechanical T-86 chime with a built-in transformer on a 50 Hz supply. The Shelly measures current on the mains side. Detection is independent of the mechanical circuit.

> [!WARNING]
> Mains voltage can be fatal. Have a qualified electrician handle installation and removal. Never connect USB or a serial adapter while the device is connected to mains power. See [ESPHome's electrical safety guidance](https://esphome.io/guides/physical_device_connection/).

## Check the flash layout before installation

The tested unit used an ESP32-C3 with 8 MiB of flash in DIO mode. Its stock firmware was Shelly 2.2.0. The [device pinout](https://devices.esphome.io/devices/shelly-pm-mini-gen3/) and [MiniPMG3 layout notes](https://oxynator.github.io/free-shelly-ota/devices/MiniPMG3/) identify the relevant hardware. Other models and earlier layouts may use different offsets.

| Region | Offset | Size |
|---|---|---|
| Partition table | `0xf000` | 4 KiB in the original package |
| `app_0` | `0x20000` | 3 MiB |
| `app_1` | `0x400000` | 3 MiB |

On the tested unit, the original application ran from slot 1. A FreeShelly preflight reported slot 0 as the update target. After the initial migration, the ESPHome log confirmed the running application at `0x20000`. This is a report from one device. Verify your unit separately.

The first migration replaces the bootloader and clears network and device settings. Prepare a private backup and a recovery plan before writing anything. The installer reported rejected eFuse writes. No independent eFuse readback was performed. See the [upstream eFuse notes](https://oxynator.github.io/free-shelly-ota/background/#efuse).

A standard ESPHome binary is unsuitable for upload through the stock Shelly interface. The commands below compile the ESPHome application locally. They do not create a stock migration package or flash a device.

## Build locally

Keep the following files together in the ESPHome configuration directory.

```text
doorbell-pm.yaml
MiniPMG3-stock-2.2.0.csv
components/doorbell_meter/
    __init__.py
    doorbell_meter.h
    doorbell_meter.cpp
    meter_core.h
```

For a new device, run these commands from the repository root with Python 3 and [uv](https://docs.astral.sh/uv/) installed.

```sh
umask 077
python3 init_secrets.py
uv run --with esphome==2026.12.2 esphome config doorbell-pm.yaml
uv run --with esphome==2026.12.2 esphome compile doorbell-pm.yaml
```

The [key generator](../init_secrets.py) creates a private `secrets.yaml` only if that file is absent. If you have an existing file, merge the two entries from [the example](../secrets.example.yaml) using your own values. For an existing device, retain its original keys.

| Secret | Purpose |
|---|---|
| `doorbell_api_key` | Base64-encoded 32-byte key for the encrypted API and native OTA |
| `doorbell_setup_password` | Password for the temporary setup network |

Back up the keys privately. The binaries contain credentials. Keep them out of source control and release attachments.

## Provision and verify

1. For a fresh ESPHome installation without saved Wi-Fi settings, connect to **Doorbell-PM-Setup**. Select the destination network in the [captive portal](https://esphome.io/components/captive_portal/).
2. In ESPHome Device Builder, copy the files listed above and supply the matching secrets. Validate the configuration. An already provisioned device can be managed without reflashing it.
3. Check the device log for an encrypted API connection and a 38,400 baud UART. The driver starts at 9,600 baud, probes the chip and selects the faster rate. GPIO6 is TX and GPIO7 is RX with an internal pull-up. Only one component should own this bus.
4. Leave the chime idle for at least 20 seconds. Wait for **Detector ready**, then [connect Home Assistant](home-assistant.md).

The original device ran ESPHome 2026.12.2 with ESP-IDF 6.1.1. Device Builder 2026.12.1 validated the configuration and generated source code. For subsequent [ESPHome OTA updates](https://esphome.io/components/ota/esphome/), keep the device's keys and partition layout. This configuration enables partition access and disables automatic OTA rollback. An incompatible update may require serial recovery.
