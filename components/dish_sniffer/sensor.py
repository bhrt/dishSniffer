import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import (
    DEVICE_CLASS_ENERGY,
    DEVICE_CLASS_TEMPERATURE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_KILOWATT_HOURS,
    UNIT_MINUTE,
    UNIT_PERCENT,
    UNIT_WATT_HOURS,
)

from . import CONF_DISH_SNIFFER_ID, DishSnifferComponent

DEPENDENCIES = ["dish_sniffer"]

CONF_PROGRESS = "progress"
CONF_ELAPSED_MINUTES = "elapsed_minutes"
CONF_REMAINING_MINUTES = "remaining_minutes"
CONF_DELAY_MINUTES = "delay_minutes"
CONF_TOTAL_ENERGY_WH = "total_energy_wh"
CONF_TOTAL_ENERGY_KWH = "total_energy_kwh"
CONF_LAST_CYCLE_ENERGY_WH = "last_cycle_energy_wh"
CONF_LAST_CYCLE_INLET_TEMP = "last_cycle_inlet_temp"
CONF_LAST_CYCLE_WASH_TEMP = "last_cycle_wash_temp"
CONF_LAST_CYCLE_RINSE_TEMP = "last_cycle_rinse_temp"
CONF_TOTAL_WASHES = "total_washes"
CONF_FRAMES_TOTAL = "frames_total"
CONF_FRAMES_SM = "frames_sm"
CONF_FRAMES_MS = "frames_ms"

SENSOR_DEFS = {
    CONF_PROGRESS: (
        "set_progress_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_PERCENT,
            icon="mdi:progress-clock",
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_ELAPSED_MINUTES: (
        "set_elapsed_minutes_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_MINUTE,
            icon="mdi:timer-outline",
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_REMAINING_MINUTES: (
        "set_remaining_minutes_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_MINUTE,
            icon="mdi:timer-sand",
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_DELAY_MINUTES: (
        "set_delay_minutes_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_MINUTE,
            icon="mdi:timer-play-outline",
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_TOTAL_ENERGY_WH: (
        "set_total_energy_wh_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_WATT_HOURS,
            accuracy_decimals=0,
            device_class=DEVICE_CLASS_ENERGY,
            state_class=STATE_CLASS_TOTAL_INCREASING,
        ),
    ),
    CONF_TOTAL_ENERGY_KWH: (
        "set_total_energy_kwh_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_KILOWATT_HOURS,
            accuracy_decimals=2,
            device_class=DEVICE_CLASS_ENERGY,
            state_class=STATE_CLASS_TOTAL_INCREASING,
        ),
    ),
    CONF_LAST_CYCLE_ENERGY_WH: (
        "set_last_cycle_energy_wh_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_WATT_HOURS,
            accuracy_decimals=0,
            device_class=DEVICE_CLASS_ENERGY,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_LAST_CYCLE_INLET_TEMP: (
        "set_last_cycle_inlet_temp_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_LAST_CYCLE_WASH_TEMP: (
        "set_last_cycle_wash_temp_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_LAST_CYCLE_RINSE_TEMP: (
        "set_last_cycle_rinse_temp_sensor",
        sensor.sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    CONF_TOTAL_WASHES: (
        "set_total_washes_sensor",
        sensor.sensor_schema(
            icon="mdi:counter",
            accuracy_decimals=0,
            state_class=STATE_CLASS_TOTAL_INCREASING,
        ),
    ),
    CONF_FRAMES_TOTAL: (
        "set_frames_total_sensor",
        sensor.sensor_schema(
            icon="mdi:counter",
            accuracy_decimals=0,
            state_class=STATE_CLASS_TOTAL_INCREASING,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    ),
    CONF_FRAMES_SM: (
        "set_frames_sm_sensor",
        sensor.sensor_schema(
            icon="mdi:arrow-down-bold",
            accuracy_decimals=0,
            state_class=STATE_CLASS_TOTAL_INCREASING,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    ),
    CONF_FRAMES_MS: (
        "set_frames_ms_sensor",
        sensor.sensor_schema(
            icon="mdi:arrow-up-bold",
            accuracy_decimals=0,
            state_class=STATE_CLASS_TOTAL_INCREASING,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    ),
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_DISH_SNIFFER_ID): cv.use_id(DishSnifferComponent),
        **{cv.Optional(key): schema for key, (_, schema) in SENSOR_DEFS.items()},
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_DISH_SNIFFER_ID])
    for key, (setter, _) in SENSOR_DEFS.items():
        if key in config:
            sens = await sensor.new_sensor(config[key])
            cg.add(getattr(parent, setter)(sens))
