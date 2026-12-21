"""Run the repository automation against a temporary Home Assistant event bus."""

import asyncio
from pathlib import Path
from tempfile import TemporaryDirectory

import yaml
from homeassistant import bootstrap, core, loader


AUTOMATION = Path(__file__).resolve().parents[1] / "home-assistant" / "automation.yaml"
SENSOR = "binary_sensor.klingel_pm_klingeltaster"
EVENT = "haustuer_klingeln"


async def exercise(config_dir, automation):
    hass = core.HomeAssistant(config_dir)
    loader.async_setup(hass)
    hass.config.skip_pip = True
    config = {"automation": [automation]}
    instance = await bootstrap.async_from_config_dict(config, hass)
    assert instance is hass
    await hass.async_start()
    events = []

    @core.callback
    def collect(event):
        events.append(event.data)

    hass.bus.async_listen(EVENT, collect)
    try:
        await hass.async_block_till_done()

        async def change(state, expected, **attrs):
            hass.states.async_set(SENSOR, state, attrs)
            await hass.async_block_till_done()
            assert events == [{"entity_id": SENSOR}] * expected, (state, events)

        await change("on", 0)  # Initial state
        await change("off", 0)
        await change("on", 1)
        await change("on", 1, signal=2)  # Only attributes changed
        await change("off", 1)
        await change("unavailable", 1)
        await change("on", 1)
        await change("unknown", 1)
        await change("on", 1)
        await change("off", 1)
        await change("on", 2)
        print("PASS two rising edges, two doorbell events, no startup or reconnect events")
    finally:
        await hass.async_stop()


if __name__ == "__main__":
    with TemporaryDirectory() as directory:
        asyncio.run(exercise(directory, yaml.safe_load(AUTOMATION.read_text(encoding="utf-8"))))
