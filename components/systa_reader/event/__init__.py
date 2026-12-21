import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import event
from .. import SystaReader, DISPLAY_CHANNELS

CONF_PARENT_ID = "systa_reader_id"
CONF_CHANNEL = "channel"

# Keys of the operating unit, bits 0-5 of "<ch> 04 01 <keys> <room>"
KEY_TYPES = ["back", "minus", "down", "up", "plus", "enter"]

CONFIG_SCHEMA = event.event_schema(event.Event, icon="mdi:gesture-tap-button").extend({
    cv.GenerateID(CONF_PARENT_ID): cv.use_id(SystaReader),  # optional with one systa_reader
    # display channel of the operating unit: 0f (no jumper), 11 (service), 10
    cv.Optional(CONF_CHANNEL, default="0f"): cv.one_of(*DISPLAY_CHANNELS, lower=True),
})


async def to_code(config):
    parent = await cg.get_variable(config[CONF_PARENT_ID])
    var = await event.new_event(config, event_types=KEY_TYPES)
    cg.add(parent.add_key_event(DISPLAY_CHANNELS[config[CONF_CHANNEL]], var))
