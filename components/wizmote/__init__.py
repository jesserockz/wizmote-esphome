from esphome import automation
from esphome.components import espnow
import esphome.config_validation as cv
import esphome.codegen as cg
from esphome.const import CONF_ID, CONF_TRIGGER_ID

CODEOWNERS = ["@jesserockz"]
DEPENDENCIES = ["espnow"]

wizmote_ns = cg.esphome_ns.namespace("wizmote")
WizMoteListener = wizmote_ns.class_("WizMoteListener")
WizMotePacket = wizmote_ns.class_("WizMotePacket")
WizMoteReceiveAction = wizmote_ns.class_("WizMoteReceiveAction", automation.Action)

CONF_ON_BUTTON = "on_button"
CONF_ESPNOW_ID = "espnow_id"
CONF_ESPNOW_TRIGGER_ID = "espnow_trigger_id"
CONF_ESPNOW_ACTION_ID = "espnow_action_id"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(WizMoteListener),
        cv.GenerateID(CONF_ESPNOW_ID): cv.use_id(espnow.ESPNowComponent),
        cv.GenerateID(CONF_ESPNOW_TRIGGER_ID): cv.declare_id(espnow.OnReceiveTrigger),
        cv.GenerateID(CONF_ESPNOW_ACTION_ID): cv.declare_id(WizMoteReceiveAction),
        cv.Optional(CONF_ON_BUTTON): automation.validate_automation(single=True),
    }
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    espnow_comp = await cg.get_variable(config[CONF_ESPNOW_ID])

    trigger = cg.new_Pvariable(config[CONF_ESPNOW_TRIGGER_ID], espnow_comp)
    cg.add(espnow_comp.register_receive_trigger(trigger))

    action = cg.new_Pvariable(config[CONF_ESPNOW_ACTION_ID], var)
    await automation.build_automation(
        trigger,
        [
            (espnow.ESPNowRecvInfoConstRef, "info"),
            (cg.std_ns.class_("vector").template(cg.uint8), "data"),
        ],
        [],
    )
    cg.add(trigger.add_actions([action]))

    if CONF_ON_BUTTON in config:
        await automation.build_automation(
            var.get_on_button_trigger(),
            [(WizMotePacket, "data")],
            config[CONF_ON_BUTTON],
        )
