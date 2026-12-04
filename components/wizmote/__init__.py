from esphome import automation
from esphome.components import espnow
import esphome.config_validation as cv
import esphome.codegen as cg
from esphome.const import CONF_ID

CODEOWNERS = ["@jesserockz"]
DEPENDENCIES = ["espnow"]

wizmote_ns = cg.esphome_ns.namespace("wizmote")
WizMoteListener = wizmote_ns.class_("WizMoteListener")
WizMotePacket = wizmote_ns.class_("WizMotePacket")

CONF_ON_BUTTON = "on_button"
CONF_ESPNOW_ID = "espnow_id"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(WizMoteListener),
        cv.GenerateID(CONF_ESPNOW_ID): cv.use_id(espnow.ESPNowComponent),
        cv.Optional(CONF_ON_BUTTON): automation.validate_automation(single=True),
    }
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])

    espnow_comp = await cg.get_variable(config[CONF_ESPNOW_ID])
    cg.add(espnow_comp.register_unknown_peer_handler(var))

    if CONF_ON_BUTTON in config:
        await automation.build_automation(
            var.get_on_button_trigger(),
            [(WizMotePacket, "data")],
            config[CONF_ON_BUTTON],
        )
