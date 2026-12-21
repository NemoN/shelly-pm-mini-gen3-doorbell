"""One owner of the PM Mini Gen3 BL0942 bus. No generic BL0942 component alongside."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, sensor, uart
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32", "uart"]
AUTO_LOAD = ["sensor", "binary_sensor"]
Meter = cg.esphome_ns.namespace("doorbell_meter").class_("Meter", cg.Component, uart.UARTDevice)
CHANNELS = {
    "fast_peak": ("raw", 0), "wave_peak": ("raw", 0),
    "fast_base": ("raw", 0), "wave_base": ("raw", 0),
    "fast_rate": ("Hz", 1), "wave_rate": ("Hz", 1),
    "uart_errors": ("", 0), "score": ("", 2), "rings": ("", 0),
    "voltage": ("V", 1), "current": ("mA", 2), "power": ("W", 2),
    "energy": ("Wh", 3), "frequency": ("Hz", 2)
}
CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(Meter),
    cv.Required("ring"): binary_sensor.binary_sensor_schema(),
    cv.Required("ready"): binary_sensor.binary_sensor_schema(),
    cv.Optional("voltage_reference", default=15883.34116): cv.positive_float,
    cv.Optional("current_reference", default=251065.6814): cv.positive_float,
    **{cv.Required(k): sensor.sensor_schema(unit_of_measurement=unit, accuracy_decimals=digits,
                                          entity_category="diagnostic")
       for k, (unit, digits) in CHANNELS.items()},
}).extend(cv.COMPONENT_SCHEMA).extend(uart.UART_DEVICE_SCHEMA)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "doorbell_meter", baud_rate=9600, require_rx=True, require_tx=True,
    data_bits=8, parity="NONE", stop_bits=1)

async def to_code(config):
    var = await uart.new_uart_component(config)
    for k in CHANNELS:
        obj = await sensor.new_sensor(config[k])
        cg.add(getattr(var, "set_" + k)(obj))
    cg.add(var.set_ring(await binary_sensor.new_binary_sensor(config["ring"])))
    cg.add(var.set_ready(await binary_sensor.new_binary_sensor(config["ready"])))
    cg.add(var.set_references(config["voltage_reference"], config["current_reference"]))
