import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from .. import systa_ns, SystaReader
from ..kinds import KINDS, ALIASES

CONF_PARENT_ID = "systa_reader_id"
CONF_KIND = "kind"

# EXPRESSO-II: registers that are not identified yet, named after their frame
# offset. Deliberately unit-less. Offset 32 is read as s16, the rest as u16;
# all scaled by 1/10.
EXPRESSO_II_RAW_OFFSETS = [18, 28, 30, 32, 35, 36, 37, 38, 42, 44, 46, 48]
_EXPRESSO_II_RAW_KINDS = [f"expresso_ii_raw_{o}" for o in EXPRESSO_II_RAW_OFFSETS]

KIND = cv.one_of(
    # EXPRESSO-II
    "expresso_ii_ta","expresso_ii_two","expresso_ii_tkw","expresso_ii_tsp",
    "expresso_ii_two_s","expresso_ii_tsp_s","expresso_ii_dfl_tw",
    "expresso_ii_dfl_hz1","expresso_ii_dfl_hz2",
    "expresso_ii_pk","expresso_ii_p_sp",
    *_EXPRESSO_II_RAW_KINDS,
    # COMPACT
    "compact_ta","compact_two","compact_fa_tv","compact_fa_tr","compact_ti","compact_ti_s",
    "compact_tv_s","compact_two_s","compact_status_code",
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
    v = _table_kind(k)
    if v:
        cg.add(parent.add_field_sensor(v["field_num"], s))
        return
    if k == "expresso_ii_ta":       cg.add(parent.set_expresso_ii_ta_sensor(s))
    elif k == "expresso_ii_two":    cg.add(parent.set_expresso_ii_two_sensor(s))
    elif k == "expresso_ii_pk":     cg.add(parent.set_expresso_ii_pk_sensor(s))
    elif k == "expresso_ii_tkw":    cg.add(parent.set_expresso_ii_tkw_sensor(s))
    elif k == "expresso_ii_tsp":    cg.add(parent.set_expresso_ii_tsp_sensor(s))
    elif k == "expresso_ii_two_s":  cg.add(parent.set_expresso_ii_two_s_sensor(s))
    elif k == "expresso_ii_tsp_s":  cg.add(parent.set_expresso_ii_tsp_s_sensor(s))
    elif k == "expresso_ii_dfl_tw": cg.add(parent.set_expresso_ii_dfl_tw_sensor(s))
    elif k == "expresso_ii_dfl_hz1":cg.add(parent.set_expresso_ii_dfl_hz1_sensor(s))
    elif k == "expresso_ii_dfl_hz2":cg.add(parent.set_expresso_ii_dfl_hz2_sensor(s))
    elif k == "expresso_ii_p_sp":   cg.add(parent.set_expresso_ii_p_sp_sensor(s))
    elif k.startswith("expresso_ii_raw_"):
        cg.add(parent.set_expresso_ii_raw_sensor(int(k.rsplit("_", 1)[1]), s))
    elif k == "compact_ta":        cg.add(parent.set_compact_ta_sensor(s))
    elif k == "compact_two":       cg.add(parent.set_compact_two_sensor(s))
    elif k == "compact_fa_tv":     cg.add(parent.set_compact_fa_tv_sensor(s))
    elif k == "compact_fa_tr":     cg.add(parent.set_compact_fa_tr_sensor(s))
    elif k == "compact_ti":        cg.add(parent.set_compact_ti_sensor(s))
    elif k == "compact_ti_s":      cg.add(parent.set_compact_ti_s_sensor(s))
    elif k == "compact_tv_s":      cg.add(parent.set_compact_tv_s_sensor(s))
    elif k == "compact_two_s":     cg.add(parent.set_compact_two_s_sensor(s))
    elif k == "compact_status_code":cg.add(parent.set_compact_status_code_sensor(s))