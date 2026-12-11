# Systa-Reader ESPHome Component

An esphome component for the DIY "Systa-BUS-Reader" Bus-Adapter, 
based and inspired by 
    
- [ringwelt.de](https://ringwelt.de/homeautomation/heizungsanlage/einfuehrung.html) (Hardware circuit)

Supported Features: read and interpret Paradigma SystaBus messages

Tested Paradigma Systa-hardware: 
 - Solar
 - Aqua / Aqua II
 - Modula II
 - Expresso
 - Expresso II
 - Pelletti II
 - Compact / Compact II
 - SystaComfort II
 - Bedienteil Display

[Comfort II Example YAML](../../example_systa_reader_comfort.yaml)

[Expresso II Example YAML](../../example_systa_reader_expresso_ii.yaml)

[Example YAML](../../example_systa_reader.yaml) configuration:
```yaml
# for updates and code examples + more systa devices supported please check
# https://github.com/dtill/esphome-components/tree/main/components/systa_reader

external_components:
  - source:
      type: git
      url: https://github.com/dtill/esphome-components
    components: [systa_reader]
    refresh: 0s

# Enable/Disable logging
logger:
  level: VERBOSE
  baud_rate: 0  # disable logging over UART
  logs:
    # quiet the API chatter — protobuf dumps drown the bus frames otherwise
    api: DEBUG
    api.service: DEBUG
    api.connection: DEBUG

uart:
  id: uart_bus
  rx_pin: GPIO13
  rx_buffer_size: 1024
  baud_rate: 9600
  data_bits: 8
  parity: NONE
  stop_bits: 1

systa_reader:                             # can be multiple systa_reader but only one per uart.
  - id: systa_bus_01
    uart_id: uart_bus
    # systa_device: [expresso_ii]  # only needed for expresso_ii
    log_invalid: true                     # logs invalid frames for debugging purpose
    sensor_fault_as_nan: false  # true: publish missing/broken temp sensors as NaN

sensor:
  # ---------- Aqua (SystaSolar Aqua) ----------
  - platform: systa_reader
    kind: aqua_tsa                # °C
    name: "Aqua TSA (collector)"
  - platform: systa_reader
    kind: aqua_tse                # °C
    name: "Aqua TSE (collector inlet)"
  - platform: systa_reader
    kind: aqua_twu                # °C
    name: "Aqua TWU (tank bottom)"
  - platform: systa_reader
    kind: aqua_twu2               # °C
    name: "Aqua TWU2 (tank 2 bottom)"
  - platform: systa_reader
    kind: aqua_pump               # %
    name: "Aqua pump PSO"
  - platform: systa_reader
    kind: aqua_error_code         # number, text: aqua_error_code_text
    name: "Aqua error code"
  - platform: systa_reader
    kind: aqua_yield_total        # kWh
    name: "Aqua yield total"
  # Aqua optional:
  # - platform: systa_reader
  #   kind: aqua_valve              # 0/1
  #   name: "Aqua diverter valve ULV"
  # - platform: systa_reader
  #   kind: aqua_solar_state        # number, text: aqua_solar_state_text
  #   name: "Aqua solar state"
  # - platform: systa_reader
  #   kind: aqua_frost_state        # number, text: aqua_frost_state_text
  #   name: "Aqua frost protection state"
  # - platform: systa_reader
  #   kind: aqua_yield_day          # kWh, not confirmed
  #   name: "Aqua yield day"
  # - platform: systa_reader
  #   kind: aqua_power              # scale not confirmed
  #   name: "Aqua solar power"
  # Aqua diagnostics:
  # - platform: systa_reader
  #   kind: aqua_ctr                # meaning not confirmed
  #   name: "Aqua Ctr"
  # - platform: systa_reader
  #   kind: aqua_diag_flags         # bit field
  #   name: "Aqua diagnostic flags"
  # - platform: systa_reader
  #   kind: aqua_diag_corr          # bit field
  #   name: "Aqua diagnostic correction"
  # Aqua settings and counters (only sent when the service software reads them):
  # - platform: systa_reader
  #   kind: aqua_dhw_setpoint       # °C
  #   name: "Aqua hot water setpoint"
  # - platform: systa_reader
  #   kind: aqua_tank_max           # °C
  #   name: "Aqua tank maximum"
  # - platform: systa_reader
  #   kind: aqua_flow_rate          # L/min
  #   name: "Aqua flow rate setpoint"
  # - platform: systa_reader
  #   kind: aqua_pump_runtime       # h
  #   name: "Aqua pump runtime"
  # - platform: systa_reader
  #   kind: aqua_energy_total       # kWh
  #   name: "Aqua energy total"

  # ---------- Aqua II (SystaSolar Aqua II) ----------
  - platform: systa_reader
    kind: aqua_ii_tsa             # °C
    name: "Aqua II TSA (collector)"
  - platform: systa_reader
    kind: aqua_ii_two             # °C
    name: "Aqua II TWO (tank top)"
  - platform: systa_reader
    kind: aqua_ii_tsv             # °C
    name: "Aqua II TSV (collector flow)"
  - platform: systa_reader
    kind: aqua_ii_tse             # °C
    name: "Aqua II TSE (collector return)"
  - platform: systa_reader
    kind: aqua_ii_tam             # °C
    name: "Aqua II TAM (outside)"
  - platform: systa_reader
    kind: aqua_ii_flow            # L/min
    name: "Aqua II flow rate"
  - platform: systa_reader
    kind: aqua_ii_pump            # %
    name: "Aqua II pump"
  - platform: systa_reader
    kind: aqua_ii_state           # number, text: aqua_ii_state_text
    name: "Aqua II state code"
  - platform: systa_reader
    kind: aqua_ii_yield_total     # kWh
    name: "Aqua II yield total"
  # Aqua II optional (meaning not confirmed):
  # - platform: systa_reader
  #   kind: aqua_ii_tsa1            # °C
  #   name: "Aqua II TSA1 (collector 1)"
  # - platform: systa_reader
  #   kind: aqua_ii_tsa2            # °C
  #   name: "Aqua II TSA2 (collector 2)"
  # - platform: systa_reader
  #   kind: aqua_ii_tam2            # °C
  #   name: "Aqua II TAM2 (outside 2)"
  # - platform: systa_reader
  #   kind: aqua_ii_yield_day       # kWh
  #   name: "Aqua II yield day"
  # - platform: systa_reader
  #   kind: aqua_ii_power           # scale not confirmed
  #   name: "Aqua II collector power"
  # Aqua II error code: only in the Aqua-compatible frame the Aqua II also
  # sends (FC 1F 0B 01); always 0 in all logs so far, so not confirmed. Its
  # other fields are duplicates or empty on an Aqua II, and the Aqua state
  # texts do not match the Aqua II states.
  # - platform: systa_reader
  #   kind: aqua_error_code         # number, text: aqua_error_code_text
  #   name: "Aqua II error code"

  # ---------- Comfort (SystaComfort, SystaComfort II; boiler values incl. Pelletti, Modula) ----------
  - platform: systa_reader
    kind: comfort_ta              # °C
    name: "Comfort TA (outside)"
  - platform: systa_reader
    kind: comfort_two             # °C
    name: "Comfort TWO (hot water)"
  - platform: systa_reader
    kind: comfort_fatv            # °C
    name: "Comfort boiler flow"
  - platform: systa_reader
    kind: comfort_fatr            # °C
    name: "Comfort boiler return"
  - platform: systa_reader
    kind: comfort_ti              # °C
    name: "Comfort TI (room HC1)"
  - platform: systa_reader
    kind: comfort_tv              # °C
    name: "Comfort TV (flow HC1)"
  - platform: systa_reader
    kind: comfort_tr              # °C
    name: "Comfort TR (return HC1)"
  - platform: systa_reader
    kind: comfort_tpo             # °C
    name: "Comfort TPO (buffer top)"
  - platform: systa_reader
    kind: comfort_tpu             # °C
    name: "Comfort TPU (buffer bottom)"
  - platform: systa_reader
    kind: comfort_tzr             # °C
    name: "Comfort TZR (circulation)"
  - platform: systa_reader
    kind: comfort_ti_set          # °C
    name: "Comfort room setpoint HC1"
  - platform: systa_reader
    kind: comfort_tv_set          # °C
    name: "Comfort flow setpoint HC1"
  - platform: systa_reader
    kind: comfort_tw_set          # °C
    name: "Comfort hot water setpoint"
  - platform: systa_reader
    kind: comfort_pump_phk1       # %
    name: "Comfort pump HC1"
  - platform: systa_reader
    kind: comfort_pump_pk         # %
    name: "Comfort boiler pump"
  - platform: systa_reader
    kind: comfort_boiler_hours    # h
    name: "Comfort boiler hours"
  - platform: systa_reader
    kind: comfort_boiler_starts
    name: "Comfort boiler starts"
  # Comfort optional (heating circuit 2, buffer setpoint, codes):
  # - platform: systa_reader
  #   kind: comfort_ti2           # °C
  #   name: "Comfort TI2 (room HC2)"
  # - platform: systa_reader
  #   kind: comfort_tv2           # °C
  #   name: "Comfort TV2 (flow HC2)"
  # - platform: systa_reader
  #   kind: comfort_tr2           # °C
  #   name: "Comfort TR2 (return HC2)"
  # - platform: systa_reader
  #   kind: comfort_ti2_set       # °C
  #   name: "Comfort room setpoint HC2"
  # - platform: systa_reader
  #   kind: comfort_tv2_set       # °C
  #   name: "Comfort flow setpoint HC2"
  # - platform: systa_reader
  #   kind: comfort_tp_set        # °C
  #   name: "Comfort buffer setpoint"
  # - platform: systa_reader
  #   kind: comfort_pump_phk2     # %
  #   name: "Comfort pump HC2"
  # - platform: systa_reader
  #   kind: comfort_mode_hc1      # number, text: comfort_mode_hc1_text
  #   name: "Comfort mode HC1 code"
  # - platform: systa_reader
  #   kind: comfort_level_hc1     # number, text: comfort_level_hc1_text
  #   name: "Comfort level HC1 code"
  # - platform: systa_reader
  #   kind: comfort_boiler_error  # number, text: comfort_boiler_error_text
  #   name: "Comfort boiler error code"
  # - platform: systa_reader
  #   kind: comfort_sensor_error
  #   name: "Comfort sensor error code"
  # - platform: systa_reader
  #   kind: comfort_outputs       # bit field, bits as binary_sensor
  #   name: "Comfort outputs"

  # ---------- Compact (SystaCompact, SystaCompact II) ----------
  - platform: systa_reader
    kind: compact_ta              # °C
    name: "Compact TA (outside)"
  - platform: systa_reader
    kind: compact_two             # °C
    name: "Compact TWO (hot water)"
  - platform: systa_reader
    kind: compact_fatv            # °C
    name: "Compact boiler flow"
  - platform: systa_reader
    kind: compact_fatr            # °C
    name: "Compact boiler return"
  - platform: systa_reader
    kind: compact_ti              # °C
    name: "Compact TI (room)"
  - platform: systa_reader
    kind: compact_ti_set          # °C
    name: "Compact room setpoint"
  - platform: systa_reader
    kind: compact_tv_set          # °C
    name: "Compact flow setpoint"
  - platform: systa_reader
    kind: compact_two_set         # °C
    name: "Compact hot water setpoint"
  # Compact optional:
  # - platform: systa_reader
  #   kind: compact_operating_mode  # number, text: compact_operating_mode_text
  #   name: "Compact mode code"
  # - platform: systa_reader
  #   kind: compact_boiler_error  # meaning not confirmed (FF or 00 = no error)
  #   name: "Compact boiler error code"

  # ---------- Reader (counted by the ESP, not sent by the heating) ----------
  # - platform: systa_reader
  #   kind: restarts_detected       # controller restarts seen on the bus since the ESP started
  #   name: "Systa restarts detected"

text_sensor:
  # ---------- Aqua ----------
  - platform: systa_reader
    mode: field
    kind: aqua_error_code_text
    name: "Aqua error"
  - platform: systa_reader
    mode: field
    kind: aqua_timestamp          # DD.MM hh:mm
    name: "Aqua clock"
  - platform: systa_reader
    mode: field
    kind: aqua_display_text       # both display lines, at most one update per 5 min
    name: "Aqua display"
  - platform: systa_reader
    mode: field
    kind: aqua_fw_version
    name: "Aqua firmware"
    entity_category: diagnostic
  # Aqua optional:
  # - platform: systa_reader
  #   mode: field
  #   kind: aqua_solar_state_text
  #   name: "Aqua solar state"
  # - platform: systa_reader
  #   mode: field
  #   kind: aqua_frost_state_text
  #   name: "Aqua frost protection state"

  # ---------- Aqua II ----------
  - platform: systa_reader
    mode: field
    kind: aqua_ii_state_text
    name: "Aqua II state"
  - platform: systa_reader
    mode: field
    kind: aqua_ii_timestamp       # DD.MM.YY hh:mm
    name: "Aqua II clock"
  - platform: systa_reader
    mode: field
    kind: aqua_ii_fw_version
    name: "Aqua II firmware"
    entity_category: diagnostic
  # Aqua II optional (see aqua_error_code above):
  # - platform: systa_reader
  #   mode: field
  #   kind: aqua_error_code_text
  #   name: "Aqua II error"

  # ---------- Comfort ----------
  - platform: systa_reader
    mode: field
    kind: comfort_timestamp     # DD.MM hh:mm
    name: "Comfort clock"
  - platform: systa_reader
    mode: field
    kind: comfort_display_text  # channel 0F or 11, at most one update per 5 min
    name: "Comfort display"
  - platform: systa_reader
    mode: field
    kind: comfort_boiler_error_text
    name: "Comfort boiler error"
  - platform: systa_reader
    mode: field
    kind: comfort_mode_hc1_text
    name: "Comfort mode HC1"
  - platform: systa_reader
    mode: field
    kind: comfort_fw_version
    name: "Comfort firmware"
    entity_category: diagnostic
  # Comfort optional:
  # - platform: systa_reader
  #   mode: field
  #   kind: comfort_level_hc1_text
  #   name: "Comfort level HC1"
  # - platform: systa_reader
  #   mode: field
  #   kind: comfort_mode_hc2_text
  #   name: "Comfort mode HC2"
  # - platform: systa_reader
  #   mode: field
  #   kind: comfort_level_hc2_text
  #   name: "Comfort level HC2"

  # ---------- Compact ----------
  - platform: systa_reader
    mode: field
    kind: compact_timestamp     # DD.MM hh:mm
    name: "Compact clock"
  - platform: systa_reader
    mode: field
    kind: compact_operating_mode_text
    name: "Compact mode"
  - platform: systa_reader
    mode: field
    kind: compact_fw_version
    name: "Compact firmware"
    entity_category: diagnostic
  # Compact optional:
  # - platform: systa_reader
  #   mode: field
  #   kind: compact_display_text  # channel 0F, needs an operating unit, at most one update per 5 min
  #   name: "Compact display"

binary_sensor:
  # ---------- Comfort outputs (bits of comfort_outputs) ----------
  - platform: systa_reader
    kind: comfort_outputs_phk
    name: "Comfort pump HC1 on"
  - platform: systa_reader
    kind: comfort_outputs_pk
    name: "Comfort boiler pump on"
  - platform: systa_reader
    kind: comfort_outputs_b1
    name: "Comfort burner contact B1"
  # Comfort optional:
  # - platform: systa_reader
  #   kind: comfort_outputs_phk2
  #   name: "Comfort pump HC2 on"
  # - platform: systa_reader
  #   kind: comfort_outputs_m1_open
  #   name: "Comfort mixer 1 opening"
  # - platform: systa_reader
  #   kind: comfort_outputs_m1_close
  #   name: "Comfort mixer 1 closing"
  # - platform: systa_reader
  #   kind: comfort_outputs_m2_open
  #   name: "Comfort mixer 2 opening"
  # - platform: systa_reader
  #   kind: comfort_outputs_m2_close
  #   name: "Comfort mixer 2 closing"
  # - platform: systa_reader
  #   kind: comfort_outputs_ulv
  #   name: "Comfort diverter valve ULV"
  # - platform: systa_reader
  #   kind: comfort_outputs_pzi
  #   name: "Comfort circulation pump PZI"
  # - platform: systa_reader
  #   kind: comfort_outputs_button
  #   name: "Comfort button"
  # - platform: systa_reader
  #   kind: comfort_outputs_lon
  #   name: "Comfort boiler via LON"
  # - platform: systa_reader
  #   kind: comfort_outputs_ot
  #   name: "Comfort boiler via OpenTherm"

button:
  - platform: restart
    id: urgrow_firmware_restart
    name:  "Neustarten"
```

## Configuration

`systa_reader:` options:

| Option | Default | Description |
|---|---|---|
| `uart_id` | required | UART bus the reader listens on (one reader per UART) |
| `systa_device` | — | Only needed for `expresso_ii`. Aqua, Aqua II, Comfort (with Pelletti, Espresso, Modula) and Compact are decoded without it; the old values `aqua`, `aqua_ii`, `modula`, `espresso`, `palletti_ii`, `compact`, `comfort` are still accepted. |
| `log_invalid` | `true` | Log frames with a bad checksum as an error |
| `sensor_fault_as_nan` | `false` | Publish missing/broken temperature sensors as NaN, see [Missing or broken temperature sensors](#missing-or-broken-temperature-sensors) |
| `language` | `en` | Language of the text sensors (operating modes, heating levels, states, error texts): `en` or `de`. German uses the terms of the Paradigma service software, e.g. `Dauernd Absenken`, `Heizen`, `Einschaltverzögerung`. Log lines stay English |
| `test_data` | — | List of hex frames (`FC...`, `FD...`, `0F220400...` or `11220400...`) injected every 10 s, for testing without a bus |

Sensors, binary sensors and text sensors need `systa_reader_id` only if the
YAML has more than one `systa_reader`.

## UART setup on ESP8266

The reader only listens on the bus, so no `tx_pin` is needed:

```yaml
logger:
  baud_rate: 0        # disable logging over UART

uart:
  id: uart_bus
  rx_pin: GPIO13
  rx_buffer_size: 1024
  baud_rate: 9600
```

With `rx_pin: GPIO13` and no `tx_pin`, ESPHome uses the hardware UART0 (swapped
to GPIO13/GPIO15). Check the UART section of the boot log for
`Using hardware serial interface`.

- `tx_pin: GPIO1` together with `rx_pin: GPIO13` is no valid hardware pin pair.
  ESPHome then silently falls back to software serial, which is more sensitive
  to WiFi and CPU load: frames get corrupted, and the board can become unstable
  on a busy bus.
- `logger: baud_rate: 0` is required. A logger using UART0 falls back to
  software serial as well.
- The swap makes GPIO15 the UART0 TX pin. Keep it free; it must also stay low
  at boot.

## Logging

The example YAML uses `level: VERBOSE`, which is meant for debugging. For
long-term use set `level: DEBUG` or lower.

| Level | Output |
|---|---|
| `VERBOSE` | Raw frames (`Aqua Status        HEX:` (FC), `Aqua FW            HEX:` (FD 05 AA), `Aqua Reply` (FD), `Cmd to Aqua`, `Display Content` (text), `Display Glyphs` (custom LCD characters), `Display Setting`, …; device name by address, labels padded so the hex lines up). Short known frames end with their meaning in brackets, e.g. `Aqua FW            HEX: FD05AA0B020F0038 (FW 2.15.0)` or `Cmd to Aqua        HEX: 0B0909554852161111122684 (set clock 11.12.2026, 16:11)`. Also skipped bytes (`SKIP HEX`, `REJECT HEX`), sensor fault warnings |
| `INFO` | Decoded values per frame (Aqua, Aqua II, Comfort, Compact: every field by its protocol name, e.g. `AQUA block01: tsa=46.2 ...`, whenever a sensor of that frame is published, at least every 60 s), firmware version changes, display content changes (`Display 0F:` / `Display 11:`, two lines, once the text held 10 s) |
| `ERROR` | `Checksum invalid (got .., expected ..)` if `log_invalid` is on |

## Frame validation

Every frame is logged raw first. Frames with a bad checksum are then dropped:
they never reach a decoder, so sensors keep their last valid value and broken
text does not end up in a display text sensor.

After a controller restart the first status frame carries start-up values
(room temperature = setpoint, setpoints 0). The reader recognizes the restart
by the display reset `0F 02 05 FF` / `11 02 05 FF` the controller sends for
about 5 s after power-on (seen on the Compact II), logs `Controller restart
detected` at INFO and does not decode the first status frame per device in
the following 30 s.

The optional sensor `kind: restarts_detected` counts these restarts. The value
is not sent by the heating, the reader counts it itself: it starts at 0 when
the ESP starts and goes up by one per detected controller restart (e.g. after
a power failure).

A text sensor with `mode: raw` and `filter: all` is the exception. It shows all
frames, including broken ones, and is only compiled in at logger level
`VERBOSE`:

```yaml
text_sensor:
  - platform: systa_reader
    mode: raw
    filter: all    # all, aqua, aqua_ii, comfort, compact or expresso_ii
    name: "Systa Raw Frames"
```

`filter: aqua`, `aqua_ii`, `comfort`, `compact` and `expresso_ii` only show valid
frames of that device (`palletti_ii`, `espresso` and `modula` = `comfort`).

Display text sensors are limited to one update every 5 minutes. A newer text is
published once that interval has passed. Display text is converted from
ISO-8859-1, so umlauts and `°` show correctly. The blinking colon of the Comfort
clock (`23:05` / `23 05`) is shown as `:` and does not count as a change. Each
change of the display content is also logged at `INFO` as two lines, like on the
display:

```
[I][systa_reader.table]: Display 0F: Störung Solar
[I][systa_reader.table]: Display 0F: Auto   TSA ---°C
```

## Publishing

Aqua, Aqua II, Comfort and Compact values, display texts and all firmware versions
are published when they change and at least every 60 seconds. Expresso II still
publishes on every frame (about every 1.5 seconds).

An Aqua II also sends an Aqua-compatible status frame (`FC 1F 0B 01`) with a
binary clock. Once a frame from the Aqua II has been seen, `aqua_timestamp`
reads that clock as binary.

## Missing or broken temperature sensors

An unconnected or broken sensor shows up as an implausible value, for example
6524.0 °C or -29.6 °C (raw `FED8`) or -30.0 °C (raw `FED4`). These values count
as a sensor fault:

| Register type | Fault value |
|---|---|
| unsigned | raw >= `FE00` (>= 6502.4 °C) |
| signed, Aqua, Aqua II, Comfort, Compact | raw `FExx` and below (<= -25.7 °C) or >= 3251.2 °C (raw >= `7F00`) |
| signed, other devices | <= -30.0 °C or >= 3251.2 °C (raw >= `7F00`) |

Signed registers are all Aqua, Aqua II, Comfort and Compact temperatures and every `ta`.

- At logger level `VERBOSE` every affected sensor logs a warning each time it
  is published (Aqua, Aqua II, Comfort, Compact) or on each frame (Expresso II):
  `AQUA TW2 (oben) = -29.6 °C (raw FED8): sensor missing or defective?`
- By default the value is published unchanged.
- With `sensor_fault_as_nan: true` it is published as NaN instead, which Home
  Assistant shows as unknown. The warning stays the same. A real reading of
  -30.0 °C or colder on a signed register also counts as a fault.

Only measured temperatures are checked, not setpoints, flow rates or raw
registers.

## Comfort (`comfort`)

SystaComfort and SystaComfort II. Boilers (Pelletti, Modula, gas, oil) are no
bus devices; their values come from the Comfort. Block 01 (`FC .. 0C 01`) holds
the measured temperatures and the clock, block 02 (`FC .. 0C 02`) setpoints,
outputs, pumps and boiler counters. Firmware from `FD 05 AA 0C` (Comfort II: long
form `FD 0A AA 0C`), display text from
channel `0F` (up to FW 1.32.1) or `11` (FW 2.6.1). See the example above for the
kinds; old names stay valid:

| Old kind | New kind |
|---|---|
| `comfort_ti_s`, `_ti2_s`, `_tv_s`, `_tv2_s`, `_tw_s`, `_tp_s` | `comfort_ti_set`, `_ti2_set`, `_tv_set`, `_tv2_set`, `_tw_set`, `_tp_set` |
| `comfort_bst`, `comfort_kst` | `comfort_boiler_hours`, `comfort_boiler_starts` |
| `comfort_sens` | `comfort_sensor_error` |
| `comfort_ba1`, `_niv1`, `_ba2`, `_niv2` | `comfort_mode_hc1`, `_level_hc1`, `_mode_hc2`, `_level_hc2` (texts: `<kind>_text`) |
| `comfort_phk1`, `comfort_phk2`, `comfort_pkes` | `comfort_pump_phk1`, `comfort_pump_phk2`, `comfort_pump_pk` |
| `comfort_boiler_err` (text) | `comfort_boiler_error_text`: `No error` for `FFFF`, unknown codes as `0x1234` |
| `comfort_stat_phk` ... `_ot` (binary) | `comfort_outputs_phk`, `_phk2`, `_pk`, `_m1_open`, `_m1_close`, `_m2_open`, `_m2_close`, `_ulv`, `_pzi`, `_b1`, `_button` (was `_taster`), `_lon`, `_ot` |
| `palletti_ii_*`, `espresso_*`, `modula_*` | `comfort_ta`, `_two`, `_fatv` (`fa_tv`, `tbv`), `_fatr` (`fa_tr`, `tbr`), `_ti`/`_ti2` (`hk1_ti`, `hk2_ti2`), `_tv`/`_tv2`, `_tr`/`_tr2`, `_tpo`, `_tpu`, `_tzr`, `comfort_timestamp` |
| `palletti_ii_pk`, `_hk1_phk`, `_hk2_phk2` (also `espresso_`) | `comfort_pump_pk`, `_pump_phk1`, `_pump_phk2` from block 02 (the old decoder read unknown bytes of block 01) |
| `palletti_ii_display_text` | `comfort_display_text` |

`comfort_outputs` is the whole output word (bit 11 = boiler via LON, bit 12 =
boiler via OpenTherm). `systa_device: comfort`, `palletti_ii`, `espresso` and
`modula` are no longer needed.

## Compact (`compact`)

SystaCompact and SystaCompact II (one heating circuit). Status frame `FC 20 0D 01`,
firmware from `FD 05 AA 0D` or the long form `FD 0A AA 0D` of the Compact II,
display text from channel `0F` (only with an operating unit). Besides the kinds
in the example above: `compact_operating_mode` / `compact_operating_mode_text`
(Auto1, Auto2, Auto3, Heat, Comfort, Reduced, Summer, Off, Party, External
reduced, Screed drying, Holiday, Manual, Test, Chimney sweep, External manual),
`compact_level` / `compact_level_text` (heating level the circuit runs on: Off,
Normal, Comfort, Reduced), `compact_boiler_error` and `compact_display_text`.
Old names stay valid:

| Old kind | New kind |
|---|---|
| `compact_fa_tv`, `compact_fa_tr` | `compact_fatv`, `compact_fatr` |
| `compact_ti_s`, `compact_tv_s`, `compact_two_s` | `compact_ti_set`, `compact_tv_set`, `compact_two_set` |
| `compact_status_code` | `compact_boiler_error` (meaning not confirmed) |

`systa_device: compact` is no longer needed.

## Aqua II additions

Besides the kinds in the example above: `aqua_ii_power` (collector power,
old name `aqua_ii_koll_lstg`) and the text sensor `aqua_ii_fw_version` (from
`FD 05 AA 24`). New names, the old ones stay valid: `aqua_ii_flow`
(`aqua_ii_dfl`), `aqua_ii_pump` (`aqua_ii_pwm`), `aqua_ii_state`
(`aqua_ii_status_code`), `aqua_ii_state_text` (`aqua_ii_status_text`, now in
English), `aqua_ii_yield_day` (`aqua_ii_tag`), `aqua_ii_yield_total`
(`aqua_ii_gesamt`). `systa_device: aqua_ii` is no longer needed.

`aqua_ii_two` is the storage tank sensor ("Speicher oben" on the controller);
the Aqua II has no lower storage sensor. The older kind `aqua_ii_twu` publishes
the same value and is kept for existing configs.

## Expresso II (`expresso_ii`)

Status frame `FC 37 14 01 ...` (58 bytes), firmware announce `FD 05 AA 14 ...`,
device address `0x14`.

Expresso II is close enough to Espresso I to be tempting to share a decoder,
but different enough that it has its own. The frame is 58 bytes instead of
~38, the register block past offset 16 is remapped, and the timestamp uses a
different encoding. Espresso I drives two heating circuits and a buffer;
Expresso II drives a fresh water station, so the same byte positions carry
flow rates and setpoints instead of temperatures.

### Timestamp

The timestamp sits at `payload[0..3]` like on Espresso I, but is **not** BCD.
It uses the Comfort keypad's `UHR` encoding: two big-endian u16, minutes since
midnight followed by days since 2000-01-01.

### Identified registers

| Kind | Frame offset | Type | Unit |
|------|--------------|------|------|
| `expresso_ii_ta`      | `[8]`  | s16 / 10 | °C |
| `expresso_ii_two`     | `[10]` | u16 / 10 | °C |
| `expresso_ii_tkw`     | `[12]` | u16 / 10 | °C |
| `expresso_ii_dfl_tw`  | `[14]` | u16 / 10 | l/min |
| `expresso_ii_tsp`     | `[16]` | u16 / 10 | °C |
| `expresso_ii_two_s`   | `[20]` | u16 / 10 | °C |
| `expresso_ii_dfl_hz1` | `[22]` | u16 / 10 | l/min |
| `expresso_ii_dfl_hz2` | `[24]` | u16 / 10 | l/min |
| `expresso_ii_tsp_s`   | `[26]` | u16 / 10 | °C |
| `expresso_ii_pk`      | `[34]` | u8       | % |
| `expresso_ii_p_sp`    | `[41]` | u8       | % |
| `expresso_ii_timestamp`  | `payload[0..3]` | text | — |
| `expresso_ii_fw_version` | `FD 05 AA 14`   | text | — |

Notes on individual registers:

- **`ta`** looks like the damped outside temperature the controller uses for
  its heating curve rather than the raw sensor. It can sit unchanged for
  hours. Name it accordingly in your config so the flat line is not mistaken
  for a broken sensor.
- **`dfl_hz1` / `dfl_hz2`** are two measuring points on the same heating water
  circuit and track each other almost exactly. Which one is flow and which is
  return has not been established, so they are numbered rather than named.
- **`pk`** is the boiler pump, not the boiler's modulation level. Comfort
  names the same group of three bytes `p_hk1` / `p_hk2` / `p_kes` and labels
  status bit 2 `PK`; Espresso and Palletti carry the same triple at
  `[34]`..`[36]`.
- **`pk`, `p_sp`** are plain u8 percentages, **not** scaled by 1/10.
  `p_sp` drives the heat exchanger and closely follows `dfl_hz1`/`dfl_hz2`.

### Raw registers

Everything else is published as `expresso_ii_raw_<offset>`, deliberately
without a unit:

`[18]` `[28]` `[30]` `[32]` `[35]` `[36]` `[37]` `[38]` `[42]` `[44]` `[46]` `[48]`

All are read as u16 / 10 **except `[32]`, which is signed** — read as u16 it
shows values around 6550 instead of small negatives — and `[35]`..`[37]`,
which are single bytes (u8, not scaled).

To map one of these, compare it against the controller display and use the
`expresso_ii_timestamp` text sensor as the time reference: controller clocks
drift, and each device on the bus keeps its own. Once a register is confirmed,
move it in `expresso_ii.cpp` from the raw loop up to the named values and add
a `kind` in `sensor/__init__.py`.

### Not available on the bus

Some values shown on the controller display are computed inside the device and
never transmitted. Heat meter readings (domestic hot water, circulation) fall
into this category — no register in the frame moves when hot water is drawn,
so they cannot be recovered by listening. The same applies to the Aqua's
maximum collector temperature.

Note that the Aqua `sol` register (instantaneous solar power) reads 0 on all
known installations.
