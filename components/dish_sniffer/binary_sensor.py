import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import DEVICE_CLASS_DOOR, DEVICE_CLASS_PROBLEM

from . import CONF_DISH_SNIFFER_ID, DishSnifferComponent

DEPENDENCIES = ["dish_sniffer"]

CONF_REMOTE_ARMED = "remote_armed"
CONF_DOOR_OPEN = "door_open"
CONF_BOOSTER = "booster"
CONF_IGIENE = "igiene"
CONF_AUTO_DOOR_RELEASE = "auto_door_release"
CONF_RINSE_AID_LOW = "rinse_aid_low"

BINARY_SENSOR_DEFS = {
    CONF_REMOTE_ARMED: (
        "set_remote_armed_binary_sensor",
        binary_sensor.binary_sensor_schema(icon="mdi:remote"),
    ),
    CONF_DOOR_OPEN: (
        "set_door_open_binary_sensor",
        binary_sensor.binary_sensor_schema(device_class=DEVICE_CLASS_DOOR),
    ),
    CONF_BOOSTER: (
        "set_booster_binary_sensor",
        binary_sensor.binary_sensor_schema(icon="mdi:rocket-launch-outline"),
    ),
    CONF_IGIENE: (
        "set_igiene_binary_sensor",
        binary_sensor.binary_sensor_schema(icon="mdi:shield-sun-outline"),
    ),
    CONF_AUTO_DOOR_RELEASE: (
        "set_auto_door_release_binary_sensor",
        binary_sensor.binary_sensor_schema(icon="mdi:door-open"),
    ),
    CONF_RINSE_AID_LOW: (
        "set_rinse_aid_low_binary_sensor",
        binary_sensor.binary_sensor_schema(device_class=DEVICE_CLASS_PROBLEM),
    ),
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_DISH_SNIFFER_ID): cv.use_id(DishSnifferComponent),
        **{cv.Optional(key): schema for key, (_, schema) in BINARY_SENSOR_DEFS.items()},
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_DISH_SNIFFER_ID])
    for key, (setter, _) in BINARY_SENSOR_DEFS.items():
        if key in config:
            sens = await binary_sensor.new_binary_sensor(config[key])
            cg.add(getattr(parent, setter)(sens))
