import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import CONF_ID
from .. import systa_ns, SystaReader, DISPLAY_TEXT_KINDS, KEY_TEXT_KINDS
from ..kinds import KINDS, ALIASES

SystaReaderText = systa_ns.class_("SystaReaderTextSensor", text_sensor.TextSensor, cg.Component)

CONF_PARENT_ID = "systa_reader_id"
CONF_MODE  = "mode"     # raw | field
CONF_FILTER= "filter"   # "all" | device | [devices...]
CONF_KIND  = "kind"     # field-only

MODE = cv.one_of("raw", "field", lower=True)

# allow single value or list of values
_FILTER_ONE = cv.one_of("all", "aqua", "aqua_ii", "modula", "espresso", "expresso_ii", "palletti_ii", "compact", "comfort", lower=True)
FILTER = cv.Any(_FILTER_ONE, cv.All(cv.ensure_list(_FILTER_ONE), cv.Length(min=1)))

FIELD_KIND = cv.one_of(
    # display text per channel, independent of the controller
    *DISPLAY_TEXT_KINDS,
    # last key pressed on the operating unit of that channel
    *KEY_TEXT_KINDS,
    # table-driven kinds (generated from the .ksy) and their old names
    *[k for k, v in KINDS.items() if v["platform"] == "text_sensor"],
    *[a for a, k in ALIASES.items() if KINDS[k]["platform"] == "text_sensor"],
    lower=True
)


# display channels per kinds.yaml source
_DISPLAY_CHANNELS = {"display_0f": [0x0F], "display_comfort": [0x0F, 0x11]}

# raw sink filter -> FC source address
_SOURCE = {"aqua": 0x0B, "aqua_ii": 0x24, "comfort": 0x0C, "compact": 0x0D, "expresso_ii": 0x14,
           "palletti_ii": 0x0C, "espresso": 0x0C, "modula": 0x0C}


def _table_kind(k):
    k = ALIASES.get(str(k).lower(), str(k).lower())
    v = KINDS.get(k)
    return v if v and v["platform"] == "text_sensor" else None

def _validate(cfg):
    if cfg[CONF_MODE] == "raw":
        if CONF_KIND in cfg:
            raise cv.Invalid("kind not allowed when mode: raw")
    else:
        if CONF_KIND not in cfg:
            raise cv.Invalid("kind required when mode: field")
    return cfg

CONFIG_SCHEMA = cv.All(
    text_sensor.text_sensor_schema(SystaReaderText).extend({
        cv.GenerateID(CONF_PARENT_ID): cv.use_id(SystaReader),  # optional with one systa_reader
        cv.Required(CONF_MODE): MODE,
        cv.Optional(CONF_FILTER, default="all"): FILTER,
        cv.Optional(CONF_KIND): FIELD_KIND,
    }),
    _validate
)

async def to_code(config):
    parent = await cg.get_variable(config[CONF_PARENT_ID])
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await text_sensor.register_text_sensor(var, config)

    if config[CONF_MODE] == "raw":
        f = config[CONF_FILTER]
        if f in _SOURCE:
            cg.add(parent.add_sink_source(_SOURCE[f], var))
        elif f == "all":
            cg.add(parent.add_sink_all(var))
        else:
            # Fallback, sollte nie erreicht werden
            cg.add(parent.add_sink_all(var))
    else:
        # field mode → konkrete Text-Slots
        k = config[CONF_KIND]
        if k in DISPLAY_TEXT_KINDS:
            cg.add(parent.add_display_text_sensor(DISPLAY_TEXT_KINDS[k], var))
            return
        if k in KEY_TEXT_KINDS:
            cg.add(parent.add_key_text_sensor(KEY_TEXT_KINDS[k], var))
            return
        v = _table_kind(k)
        if v and "group_num" in v:
            cg.add(parent.add_group_text_sensor(v["group_num"], var))
        elif v and "field_num" in v:
            cg.add(parent.add_field_text_sensor(v["field_num"], var))
        elif v and v.get("special") == "version":
            cg.add(parent.add_version_text_sensor(v["address"], var))
        elif v and v.get("special") in _DISPLAY_CHANNELS:
            for channel in _DISPLAY_CHANNELS[v["special"]]:
                cg.add(parent.add_display_text_sensor(channel, var))



