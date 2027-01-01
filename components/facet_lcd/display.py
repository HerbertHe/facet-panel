import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import display, esp32
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32"]
ns = cg.esphome_ns.namespace("facet_lcd")
FacetLCD = ns.class_("FacetLCD", display.Display, cg.PollingComponent)

def metadata(config):
    display.add_metadata(config[CONF_ID], 320, 480, byte_order="big", draw_rounding=1)
    return config

CONFIG_SCHEMA = cv.All(display.FULL_DISPLAY_SCHEMA.extend({
    cv.GenerateID(): cv.declare_id(FacetLCD),
}).extend(cv.polling_component_schema("never")), cv.only_on_esp32, metadata)

async def to_code(config):
    esp32.add_idf_component(name="espressif/esp_lcd_axs15231b", ref="2.0.2")
    esp32.include_builtin_idf_component("esp_lcd")
    var = cg.new_Pvariable(config[CONF_ID])
    await display.register_display(var, config)
