import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from .. import systa_ns, SystaReader
from ..kinds import KINDS, ALIASES

CONF_PARENT_ID = "systa_reader_id"
CONF_KIND = "kind"

# Counted by the reader itself (not sent by any controller): restarts of a
# controller seen on the bus since the ESP started.
RESTARTS_KIND = "restarts_detected"

KIND = cv.one_of(
    RESTARTS_KIND,
    # table-driven kinds (generated from the .ksy) and their old names
    *[k for k, v in KINDS.items() if v["platform"] == "sensor"],
    *[a for a, k in ALIASES.items() if KINDS[k]["platform"] == "sensor"],
    lower=True
)


def _table_kind(k):
    k = ALIASES.get(str(k).lower(), str(k).lower())
    v = KINDS.get(k)
    return v if v and v["platform"] == "sensor" else None


def _defaults(config):
    """unit, accuracy, device and state class from kinds.py unless set in the YAML."""
    if str(config.get(CONF_KIND, "")).lower() == RESTARTS_KIND:
        config = config.copy()
        config.setdefault("accuracy_decimals", 0)
        config.setdefault("state_class", "total_increasing")
        config.setdefault("icon", "mdi:restart")
        return config
    v = _table_kind(config.get(CONF_KIND, ""))
    if v and v["defaults"]:
        config = config.copy()
        for key, val in v["defaults"].items():
            config.setdefault(key, val)
    return config


CONFIG_SCHEMA = cv.All(_defaults, sensor.sensor_schema().extend({
    cv.GenerateID(CONF_PARENT_ID): cv.use_id(SystaReader),  # optional with one systa_reader
    cv.Required(CONF_KIND): KIND,
}))

async def to_code(config):
    parent = await cg.get_variable(config[CONF_PARENT_ID])
    s = await sensor.new_sensor(config)
    k = config[CONF_KIND]
    if k == RESTARTS_KIND:
        cg.add(parent.set_restarts_sensor(s))
        return
    v = _table_kind(k)
    if v:
        cg.add(parent.add_field_sensor(v["field_num"], s))
        return
