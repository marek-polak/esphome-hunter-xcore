import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.const import CONF_ID, CONF_PIN

DEPENDENCIES = []

hunter_roam_ns = cg.esphome_ns.namespace("hunter_roam")
HunterRoam = hunter_roam_ns.class_("HunterRoam", cg.PollingComponent)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(HunterRoam),
        cv.Required(CONF_PIN): pins.gpio_output_pin_schema,
    }
).extend(cv.polling_component_schema("15s"))


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    
    pin = await cg.gpio_pin_expression(config[CONF_PIN])
    cg.add(var.set_pin(pin))
