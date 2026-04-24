import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID
from esphome.components import mqtt

DEPENDENCIES = ["mqtt"]

mqtt_zone_control_ns = cg.esphome_ns.namespace("mqtt_zone_control")
MqttZoneControl = mqtt_zone_control_ns.class_("MqttZoneControl", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(MqttZoneControl),
        cv.Required("mqtt_client_id"): cv.use_id(mqtt.MQTTClientComponent),
        cv.Optional("zone_count", default=8): cv.int_range(min=1, max=8),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    
    mqtt_client = await cg.get_variable(config["mqtt_client_id"])
    cg.add(var.set_mqtt_client(mqtt_client))
    
    if "zone_count" in config:
        cg.add(var.set_zone_count(config["zone_count"]))
