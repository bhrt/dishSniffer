import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor

from . import CONF_DISH_SNIFFER_ID, DishSnifferComponent

DEPENDENCIES = ["dish_sniffer"]

CONF_STATE = "state"
CONF_PROGRAM = "program"
CONF_PHASE = "phase"
CONF_BASKETS = "baskets"
CONF_DOOR_STATE = "door_state"

TEXT_SENSOR_DEFS = {
    CONF_STATE: (
        "set_state_text_sensor",
        text_sensor.text_sensor_schema(icon="mdi:dishwasher"),
    ),
    CONF_PROGRAM: (
        "set_program_text_sensor",
        text_sensor.text_sensor_schema(icon="mdi:format-list-bulleted"),
    ),
    CONF_PHASE: (
        "set_phase_text_sensor",
        text_sensor.text_sensor_schema(icon="mdi:water-sync"),
    ),
    CONF_BASKETS: (
        "set_baskets_text_sensor",
        text_sensor.text_sensor_schema(icon="mdi:tray-full"),
    ),
    CONF_DOOR_STATE: (
        "set_door_state_text_sensor",
        text_sensor.text_sensor_schema(icon="mdi:door"),
    ),
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_DISH_SNIFFER_ID): cv.use_id(DishSnifferComponent),
        **{cv.Optional(key): schema for key, (_, schema) in TEXT_SENSOR_DEFS.items()},
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_DISH_SNIFFER_ID])
    for key, (setter, _) in TEXT_SENSOR_DEFS.items():
        if key in config:
            sens = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(parent, setter)(sens))
