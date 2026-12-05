import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import CONF_ID

from .. import (
    CONF_BATTERY,
    CONF_CELL,
    CONF_CELL_ARRAYS,
    CONF_PYTES_E_BOX_ID,
    CV_NUM_BATTERIES,
    CV_NUM_CELLS,
    PYTES_E_BOX_COMPONENT_SCHEMA,
    validate_battery_in_range,
    PytesEBoxBatteryCellTextSensor,
    PytesEBoxBatteryTextSensor,
)


CONF_BASE_STATE = "base_state"
CONF_VOLTAGE_STATE = "voltage_state"
CONF_CURRENT_STATE = "current_state"
CONF_TEMPERATURE_STATE = "temperature_state"
CONF_BARCODE = "barcode"
CONF_DEV_TYPE = "dev_type"
CONF_FIRM_VERSION = "firm_version"
CONF_COULOMB_STATUS = "coulomb_status"
CONF_BAT_STATUS = "bat_status"
CONF_CMOS_STATUS = "cmos_status"
CONF_DMOS_STATUS = "dmos_status"
CONF_BAT_PROTECT_ENA = "bat_protect_ena"
CONF_PWR_PROTECT_ENA = "pwr_protect_ena"
CONF_BAT_EVENTS = "bat_events"
CONF_POWER_EVENTS = "power_events"
CONF_SYSTEM_FAULT = "system_fault"
CONF_DEVICE_TIME = "device_time"
CONF_BALANCE_VOLTAGE_STATE = "balance_voltage_state"
CONF_BALANCE_TEMPERATURE_STATE = "balance_temperature_state"

BAT_TYPES: list[str] = [
    CONF_BASE_STATE,
    CONF_VOLTAGE_STATE,
    CONF_CURRENT_STATE,
    CONF_TEMPERATURE_STATE,
    CONF_BARCODE,
    CONF_DEV_TYPE,
    CONF_FIRM_VERSION,
    CONF_COULOMB_STATUS,
    CONF_BAT_STATUS,
    CONF_CMOS_STATUS,
    CONF_DMOS_STATUS,
    CONF_BAT_PROTECT_ENA,
    CONF_PWR_PROTECT_ENA,
    CONF_BAT_EVENTS,
    CONF_POWER_EVENTS,
    CONF_SYSTEM_FAULT,
    CONF_DEVICE_TIME,
    CONF_BALANCE_VOLTAGE_STATE,
    CONF_BALANCE_TEMPERATURE_STATE,
]

CELL_TYPES: list[str] = [
    CONF_BASE_STATE,
    CONF_VOLTAGE_STATE,
    CONF_CURRENT_STATE,
    CONF_TEMPERATURE_STATE,
]

CELLS_ARRAYS_SCHEMA = cv.ensure_list(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(PytesEBoxBatteryCellTextSensor),
            cv.Required(CONF_CELL): CV_NUM_CELLS,
        }
    ).extend({cv.Optional(marker): text_sensor.text_sensor_schema() for marker in CELL_TYPES})
)

CONFIG_SCHEMA = PYTES_E_BOX_COMPONENT_SCHEMA.extend(
    {
        cv.GenerateID(): cv.declare_id(PytesEBoxBatteryTextSensor),
        cv.Required(CONF_BATTERY): CV_NUM_BATTERIES,
        cv.Optional(CONF_CELL_ARRAYS): CELLS_ARRAYS_SCHEMA,
    }
).extend({cv.Optional(marker): text_sensor.text_sensor_schema() for marker in BAT_TYPES})

FINAL_VALIDATE_SCHEMA = validate_battery_in_range


async def to_code(config):
    paren = await cg.get_variable(config[CONF_PYTES_E_BOX_ID])

    bat = cg.new_Pvariable(config[CONF_ID], config[CONF_BATTERY])
    await cg.register_component(bat, config)
    for marker in BAT_TYPES:
        if marker_config := config.get(marker):
            sens = await text_sensor.new_text_sensor(marker_config)
            cg.add(getattr(bat, f"set_{marker}_text_sensor")(sens))
    cg.add(paren.register_listener(bat))

    for cells_config in config.get(CONF_CELL_ARRAYS, []):
        cell_var = cg.new_Pvariable(cells_config[CONF_ID], config[CONF_BATTERY], cells_config[CONF_CELL])
        await cg.register_component(cell_var, cells_config)
        for marker in CELL_TYPES:
            if marker in cells_config:
                sens = await text_sensor.new_text_sensor(cells_config[marker])
                cg.add(getattr(cell_var, f"set_{marker}_text_sensor")(sens))
        cg.add(paren.register_listener(cell_var))
