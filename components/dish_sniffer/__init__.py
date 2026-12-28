import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID

CODEOWNERS = ["@dishSniffer"]
DEPENDENCIES = ["uart"]
AUTO_LOAD = ["sensor", "binary_sensor", "text_sensor"]

CONF_DISH_SNIFFER_ID = "dish_sniffer_id"
CONF_UART_SM_ID = "uart_sm_id"
CONF_UART_MS_ID = "uart_ms_id"

dish_sniffer_ns = cg.esphome_ns.namespace("dish_sniffer")
DishSnifferComponent = dish_sniffer_ns.class_("DishSnifferComponent", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(DishSnifferComponent),
        cv.Required(CONF_UART_SM_ID): cv.use_id(uart.UARTComponent),
        cv.Optional(CONF_UART_MS_ID): cv.use_id(uart.UARTComponent),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    uart_sm = await cg.get_variable(config[CONF_UART_SM_ID])
    cg.add(var.set_uart_sm(uart_sm))

    if CONF_UART_MS_ID in config:
        uart_ms = await cg.get_variable(config[CONF_UART_MS_ID])
        cg.add(var.set_uart_ms(uart_ms))
