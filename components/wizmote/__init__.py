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
WizMoteReceiveAction = wizmote_ns.class_("WizMoteReceiveAction", automation.Action)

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

    # Direkt an den offiziellen on_receive / on_unknown_peer Trigger von espnow koppeln
    trigger = cg.new_Pvariable(
        cv.declare_id(espnow.ESPNowReceiveTrigger)("wizmote_espnow_trigger"),
        espnow_comp,
    )
    cg.add(espnow_comp.register_receive_trigger(trigger))

    action = cg.new_Pvariable(
        cv.declare_id(WizMoteReceiveAction)("wizmote_receive_action"),
        var,
    )
    await automation.build_automation(
        trigger,
        [
            (espnow.ESPNowRecvInfoConstRef, "info"),
            (cg.std_ns.class_("vector").template(cg.uint8), "data"),
        ],
        [{"then": []}],
    )
    cg.add(trigger.add_actions([action]))

    if CONF_ON_BUTTON in config:
        await automation.build_automation(
            var.get_on_button_trigger(),
            [(WizMotePacket, "data")],
            config[CONF_ON_BUTTON],
        )
