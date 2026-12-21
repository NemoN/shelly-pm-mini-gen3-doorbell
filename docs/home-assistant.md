# Publish a doorbell event in Home Assistant

The device exposes a binary sensor over the encrypted ESPHome API. Home Assistant watches that sensor and fires **`haustuer_klingeln`** on its local event bus. The event name means “front doorbell” in German. The existing device names and event name are retained for compatibility.

## 1. Connect the device

1. In **Settings → Devices & services**, select the discovered **Klingel PM** device. Alternatively, add the ESPHome integration using the device's hostname or IP address and port 6053.
2. Enter the encryption key stored as `gong_api_key` in ESPHome's private `secrets.yaml`. The setup access point password is a separate credential.
3. Open the device and identify the binary sensor named **Klingeltaster**. Copy its actual entity ID. Home Assistant may have assigned a different ID in your installation.
4. Wait for **Erkennung bereit** to turn on. With the bell at rest, **Klingeltaster** should be off.

The automation only reads sensor states. The ESPHome device does not need permission to call Home Assistant actions. See the [ESPHome integration guide](https://www.home-assistant.io/integrations/esphome/).

## 2. Install the event publisher

In **Settings → Automations & scenes**, create an empty automation. Open **Edit in YAML**, paste the contents of [automation.yaml](../home-assistant/automation.yaml), replace the sensor ID if necessary and save. Install only one copy of this automation.

| Sensor transition | Result |
|---|---|
| `off` → `on` | One `haustuer_klingeln` event |
| `on` → `off` | No event |
| First observation, `unknown` or `unavailable` → `on` | No event |
| Attribute update with unchanged state | No event |

The event's `data.entity_id` comes from `trigger.entity_id`. If you change the sensor ID, only the trigger needs editing. Running the actions manually bypasses the state trigger and omits that variable. Use a real button press for the installation test.

A press that occurs while Home Assistant is disconnected can increment the device counter without delivering an event. The automation deliberately skips initial and restored states to avoid false rings. The counter resets on device restart.

## 3. Check one real press

1. In **Developer Tools → Events**, enter `haustuer_klingeln` under **Listen to events** and start listening.
2. Note the pulse counter and press the doorbell once. The counter should increase by one. The binary sensor should turn on for about one second.
3. Check for one event with the expected source entity ID. Stop listening after the test. The automation trace shows when the state trigger ran.

If the counter stays unchanged, check the [detector diagnostics](measurements.md). If the counter increases but the sensor is unavailable, check the ESPHome connection. If the sensor changes but no event appears, check the automation's enabled state, trigger ID and event spelling. To stop publishing events, disable this automation.

## Entity reference

| Device label | Example entity ID | Purpose |
|---|---|---|
| Klingeltaster | `binary_sensor.klingel_pm_klingeltaster` | One-second pulse |
| Erkennung bereit | `binary_sensor.klingel_pm_erkennung_bereit` | Detector ready |
| Klingelimpulse seit Start | `sensor.klingel_pm_klingelimpulse_seit_start` | Pulse count since boot |
| FAST RMS Leserate | `sensor.klingel_pm_fast_rms_leserate` | Successful FAST reads per second |
| I WAVE Leserate | `sensor.klingel_pm_i_wave_leserate` | Successful WAVE reads per second |
| UART Fehler seit Start | `sensor.klingel_pm_uart_fehler_seit_start` | UART errors since boot |
| Auslösefaktor | `number.klingel_pm_auslosefaktor` | Detection threshold, default 1.35 |

## Automated check

[The integration test](../tests/test_home_assistant.py) loads the actual YAML into a temporary Home Assistant Core instance, changes the binary sensor state and checks both the event count and payload. The [test command](../README.md#run-the-tests) requires no physical device.
