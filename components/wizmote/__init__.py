from esphome import automation
import esphome.config_validation as cv
import esphome.codegen as cg
from esphome.const import CONF_ID

CODEOWNERS = ["@jesserockz"]
DEPENDENCIES = ["espnow"]

wizmote_ns = cg.esphome_ns.namespace("wizmote")
WizMoteListener = wizmote_ns.class_("WizMoteListener")
WizMotePacket = wizmote_ns.class_("WizMotePacket")

CONF_ON_BUTTON = "on_button"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(WizMoteListener),
        cv.Optional(CONF_ON_BUTTON): automation.validate_automation(single=True),
    }
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])

    if CONF_ON_BUTTON in config:
        await automation.build_automation(
            var.get_on_button_trigger(),
            [(WizMotePacket, "data")],
            config[CONF_ON_BUTTON],
        )
