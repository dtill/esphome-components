import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from .. import SystaReader
from ..kinds import KINDS, ALIASES

CONF_PARENT_ID = "systa_reader_id"
CONF_KIND = "kind"

# bits of table fields (generated from the .ksy) and their old names
KIND = cv.one_of(
    *[k for k, v in KINDS.items() if v["platform"] == "binary_sensor"],
    *[a for a, k in ALIASES.items() if KINDS[k]["platform"] == "binary_sensor"],
    lower=True
)

CONFIG_SCHEMA = binary_sensor.binary_sensor_schema().extend({
    cv.GenerateID(CONF_PARENT_ID): cv.use_id(SystaReader),  # optional with one systa_reader
    cv.Required(CONF_KIND): KIND,
})


async def to_code(config):
    parent = await cg.get_variable(config[CONF_PARENT_ID])
    s = await binary_sensor.new_binary_sensor(config)
    k = config[CONF_KIND]
    v = KINDS[ALIASES.get(k, k)]
    cg.add(parent.add_field_binary_sensor(v["field_num"], v["bit"], s))
