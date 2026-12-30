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

Example YAML in English: [example_systa_reader_EN.yaml](../../example_systa_reader_EN.yaml) (shown below).
German version with German entity names and `language: de`: [example_systa_reader_DE.yaml](../../example_systa_reader_DE.yaml).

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
  #   kind: aqua_ctr                # %, pump rate during frost protection
  #   name: "Aqua frost protection pump rate"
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
  # - platform: systa_reader
  #   kind: aqua_error_count        # number of errors stored in the error log
  #   name: "Aqua error count"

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
  # - platform: systa_reader
  #   kind: compact_tzr             # °C, circulation return (input TZR)
  #   name: "Compact TZR (circulation return)"

  # ---------- Expresso II (SystaExpresso II fresh water station) ----------
  - platform: systa_reader
    kind: expresso_ii_tww         # °C
    name: "Expresso II hot water"
  - platform: systa_reader
    kind: expresso_ii_tkw         # °C
    name: "Expresso II cold water"
  - platform: systa_reader
    kind: expresso_ii_tkw_avg     # °C, averaged cold water (old name expresso_ii_ta)
    name: "Expresso II cold water average"
  - platform: systa_reader
    kind: expresso_ii_tsp         # °C
    name: "Expresso II tank"
  - platform: systa_reader
    kind: expresso_ii_vkw         # l/min
    name: "Expresso II draw flow"
  - platform: systa_reader
    kind: expresso_ii_vsp         # l/min
    name: "Expresso II tank side flow"
  - platform: systa_reader
    kind: expresso_ii_draw_flow_max  # l/min
    name: "Expresso II max draw flow"
  - platform: systa_reader
    kind: expresso_ii_dhw_setpoint   # °C
    name: "Expresso II hot water setpoint"
  - platform: systa_reader
    kind: expresso_ii_tank_setpoint  # °C
    name: "Expresso II tank setpoint"
  - platform: systa_reader
    kind: expresso_ii_flow_hw1    # l/min
    name: "Expresso II heating water flow 1"
  - platform: systa_reader
    kind: expresso_ii_flow_hw2    # l/min
    name: "Expresso II heating water flow 2"
  - platform: systa_reader
    kind: expresso_ii_boiler_pump # %
    name: "Expresso II boiler pump"
  - platform: systa_reader
    kind: expresso_ii_tank_pump_act  # percent = act x 100 / ref
    name: "Expresso II tank pump"
  - platform: systa_reader
    kind: expresso_ii_tank_pump_ref
    name: "Expresso II tank pump reference"
  - platform: systa_reader
    kind: expresso_ii_circulation_pump  # 0 = off
    name: "Expresso II circulation pump"
  - platform: systa_reader
    kind: expresso_ii_error_code
    name: "Expresso II error code"
  # Expresso II optional, meaning unknown (no unit):
  # - platform: systa_reader
  #   kind: expresso_ii_raw_28
  #   name: "Expresso II raw 28"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_30
  #   name: "Expresso II raw 30"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_32      # signed
  #   name: "Expresso II raw 32"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_35      # single byte
  #   name: "Expresso II raw 35"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_36      # single byte
  #   name: "Expresso II raw 36"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_37      # single byte
  #   name: "Expresso II raw 37"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_38
  #   name: "Expresso II raw 38"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_42
  #   name: "Expresso II raw 42"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_44
  #   name: "Expresso II raw 44"
  # - platform: systa_reader
  #   kind: expresso_ii_raw_46
  #   name: "Expresso II raw 46"

  # ---------- Operating units (by display channel, the same with every controller) ----------
  - platform: systa_reader
    kind: display_0f_room_temp    # °C, unit without jumper
    name: "Operating unit 0F room temperature"
  # - platform: systa_reader
  #   kind: display_10_room_temp    # °C, unit with jumper "Bedienteil HK 2"
  #   name: "Operating unit 10 room temperature"
  # - platform: systa_reader
  #   kind: display_11_room_temp    # °C, unit with jumper "Bedienteil Service"
  #   name: "Operating unit 11 room temperature"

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

  # ---------- Operating units (by display channel, the same with every controller) ----------
  - platform: systa_reader
    mode: field
    kind: display_0f_text         # both lines, at most one update per 5 min; also the Aqua's own text
    name: "Operating unit 0F display"
  # - platform: systa_reader
  #   mode: field
  #   kind: display_10_text         # unit with jumper "Bedienteil HK 2"
  #   name: "Operating unit 10 display"
  # - platform: systa_reader
  #   mode: field
  #   kind: display_11_text         # unit with jumper "Bedienteil Service"
  #   name: "Operating unit 11 display"
  - platform: systa_reader
    mode: field
    kind: display_0f_key          # last key as text (back, minus, down, up, plus, enter), empty after 0.5 s; for ioBroker, MQTT etc. without event support
    name: "Operating unit 0F key"
  # - platform: systa_reader
  #   mode: field
  #   kind: display_10_key
  #   name: "Operating unit 10 key"
  # - platform: systa_reader
  #   mode: field
  #   kind: display_11_key
  #   name: "Operating unit 11 key"

  # ---------- Expresso II ----------
  - platform: systa_reader
    mode: field
    kind: expresso_ii_timestamp   # DD.MM hh:mm
    name: "Expresso II clock"
  - platform: systa_reader
    mode: field
    kind: expresso_ii_fw_version
    name: "Expresso II firmware"
    entity_category: diagnostic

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

event:
  - platform: systa_reader
    channel: 0f                   # 0f, 10 or 11
    name: "Operating unit 0F keys"   # back, minus, down, up, plus, enter

button:
  - platform: restart
    id: urgrow_firmware_restart
    name:  "Restart"
```

## Configuration

`systa_reader:` options:

| Option | Default | Description |
|---|---|---|
| `uart_id` | required | UART bus the reader listens on (one reader per UART) |
| `systa_device` | — | No longer needed: all devices are detected by their bus address. Old values (`aqua`, `aqua_ii`, `comfort`, `compact`, `expresso_ii`, `modula`, `espresso`, `palletti_ii`) are still accepted and have no effect. |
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
| `VERBOSE` | Raw frames (`Aqua Status        HEX:` (FC), `Aqua FW            HEX:` (FD 05 AA), `Aqua Reply` (FD), `Cmd to Aqua`, `Unit 0F Text`, `Unit 0F Keys+Temp`, `Unit 0F Light`, `Unit 0F Glyphs` (custom LCD characters), `Unit 0F Setting` / `Extra` for the operating units on channels 0F, 10, 11, …; device name by address, labels padded so the hex lines up). Memory reads and writes of the Comfort and Compact (service software) list the field values, e.g. `(write memory 0x030E, 9 bytes: ww1_normal=45.0, ...)`. Short known frames end with their meaning in brackets, e.g. `Aqua FW            HEX: FD05AA0B020F0038 (FW 2.15.0)` or `Cmd to Aqua        HEX: 0B0909554852161111122684 (set clock 11.12.2026, 16:11)`. Also skipped bytes (`SKIP pre-sync 36   HEX: ...`) and rejected partial frames (`REJECT             HEX: ...`), aligned like the frames, and sensor fault warnings |
| `INFO` | Decoded values per frame (Aqua, Aqua II, Comfort, Compact: every field by its protocol name, e.g. `AQUA block01: tsa=46.2 ...`, whenever a sensor of that frame is published, at least every 60 s), firmware version changes, display content changes (`Display 0F:` / `Display 10:` / `Display 11:`, two lines, once the text held 10 s) |
| `ERROR` | `Checksum invalid (got .., expected ..)` if `log_invalid` is on |

## Frame validation

Every frame is logged raw first. Frames with a bad checksum are then dropped:
they never reach a decoder, so sensors keep their last valid value and broken
text does not end up in a display text sensor.

The checksum is a single byte, so about one broken frame in 256 still passes.
Display texts are therefore checked as well: a text with control bytes
(`08`-`1F`, `7F`-`9F`) is dropped, and a text is only shown once it arrived
twice in a row (the controller repeats it several times a second).

After a controller restart the first status frame carries start-up values
(room temperature = setpoint, setpoints 0). The bus is silent while the
controller is off (an Aqua does not send without its controller either), so
the reader treats traffic after at least 5 s without a single byte as a
restart: it logs `Controller restart detected (bus silent for N s)` at INFO and
does not decode the first status frame per device in the following 30 s.

An Aqua restart while the rest of the bus keeps running is recognized by the
empty error log entry (`FD 57 11 12 47 FF ...`) it sends without being asked
about 1 s after power-on; its first status frame already carries real values,
so nothing is skipped.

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
ISO-8859-1, so umlauts and `°` show correctly; the menu arrow at the end of
entries with a submenu (byte `A7`) is shown as `⇊`. The blinking colon of the Comfort
clock (`23:05` / `23 05`) is shown as `:` and does not count as a change. Each
change of the display content is also logged at `INFO` as two lines, like on the
display:

```
[I][systa_reader.table]: Display 0F: Störung Solar
[I][systa_reader.table]: Display 0F: Auto   TSA ---°C
```

## Publishing

All values, display texts and firmware versions are published when they change
and at least every 60 seconds.

An Aqua II also sends an Aqua-compatible status frame (`FC 1F 0B 01`) with a
binary clock. Once a frame from the Aqua II has been seen, `aqua_timestamp`
reads that clock as binary.

## Operating units (per display channel)

These kinds do not belong to a controller: they follow a display channel,
whichever controller drives it. The display frames are the same on every controller,
so the example uses these kinds. The device-named `aqua_display_text`,
`compact_display_text` and `comfort_display_text` still work, but they only pick
channel `0F` (and `11`) and show the text of whichever controller drives it. An
Aqua without a heating controller sends its own text on `0F` even when no
operating unit is connected. Each operating unit answers every display text
with its key state and the room temperature it measures itself.

| Channel | Operating unit | Room temperature | Display text | Last key |
|---|---|---|---|---|
| `0F` | no jumper | `display_0f_room_temp` | `display_0f_text` | `display_0f_key` |
| `11` | jumper "Bedienteil Service" | `display_11_room_temp` | `display_11_text` | `display_11_key` |
| `10` | jumper "Bedienteil HK 2" | `display_10_room_temp` | `display_10_text` | `display_10_key` |

```yaml
sensor:
  - platform: systa_reader
    kind: display_0f_room_temp
    name: "Operating unit room temperature"
text_sensor:
  - platform: systa_reader
    mode: field
    kind: display_11_text
    name: "Display service unit"
```

The room temperature is published on change, at most every 10 seconds (it
flickers by 0.1), and at least every 60 seconds. The unit reports 20.5 °C right
after it starts, before its first measurement, and warms up a little while
its backlight is on. A Compact takes `compact_ti` from the unit on `0F`; the
unit on `11` only shows up here. A SystaComfort (2.2.1) takes `comfort_ti` from
the unit on `0F` plus its "Raumtemperatur Abgleich" (installer menu
"Anlagendaten HK1", code 12); it follows the unit in steps, sometimes minutes
later. On this Comfort the unit on `10` shows no heating circuit settings. Display texts follow the same rules as
`<device>_display_text`.

Key presses on a unit are an `event` entity per channel with the event types
`back`, `minus`, `down`, `up`, `plus` and `enter` (one event per press):

```yaml
event:
  - platform: systa_reader
    channel: 0f        # 0f (default), 10 or 11
    name: "Operating unit keys"
```

Not every API client handles `event` entities (the ioBroker ESPHome adapter
drops them, for example). For those, the text sensor `display_<ch>_key` shows
the last key as text (`back`, `minus`, `down`, `up`, `plus`, `enter`, two keys
in one answer as `back+minus`) and goes back to empty 0.5 s later, so the same
key pressed twice also arrives twice:

```yaml
text_sensor:
  - platform: systa_reader
    mode: field
    kind: display_0f_key
    name: "Operating unit 0F key"
```

## Missing or broken temperature sensors

An unconnected or broken sensor shows up as an implausible value, for example
6524.0 °C or -29.6 °C (raw `FED8`) or -30.0 °C (raw `FED4`). These values count
as a sensor fault:

| Register type | Fault value |
|---|---|
| unsigned | raw >= `FE00` (>= 6502.4 °C) |
| signed | raw `FExx` and below (<= -25.7 °C) or >= 3251.2 °C (raw >= `7F00`) |

- At logger level `VERBOSE` every affected sensor logs a warning each time it
  is published:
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
form `FD 0A AA 0C`). Display texts and room temperatures of its operating
units: see "Operating units" (`comfort_display_text` still works). See the
example above for the kinds; old names stay valid:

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
display text and room temperature of its operating units: see "Operating units". Besides the kinds
in the example above: `compact_operating_mode` / `compact_operating_mode_text`
(Auto1, Auto2, Auto3, Heat, Comfort, Reduced, Summer, Off, Party, External
reduced, Screed drying, Holiday, Manual, Test, Chimney sweep, External manual),
`compact_level` / `compact_level_text` (heating level the circuit runs on: Off,
Normal, Comfort, Reduced), `compact_tzr` (circulation return temperature, input
TZR),
`compact_boiler_error` and `compact_display_text`.
Old names stay valid:

| Old kind | New kind |
|---|---|
| `compact_fa_tv`, `compact_fa_tr` | `compact_fatv`, `compact_fatr` |
| `compact_ti_s`, `compact_tv_s`, `compact_two_s` | `compact_ti_set`, `compact_tv_set`, `compact_two_set` |
| `compact_status_code` | `compact_boiler_error` (meaning not confirmed) |

`systa_device: compact` is no longer needed.

## Aqua together with a Comfort or Compact

When a heating controller (SystaComfort, SystaCompact) is on the same bus, it
takes over and the Aqua only answers its queries:

- The controller asks the Aqua for its status every 10 seconds, so the Aqua
  values update every 10 seconds instead of about every 1.5 seconds.
- The Aqua uses the controller's clock: `aqua_timestamp` shows the controller
  time.
- The Aqua uses the controller's hot water setpoint while the controller sends.
  `aqua_dhw_setpoint` then shows the controller's value; the Aqua's own setting
  stays stored and applies again after a restart without a controller.
- The Aqua sends no display text and no firmware announcement in this mode,
  so `aqua_fw_version` is not updated. The operating units show the
  controller's menus; an Aqua fault appears there as "Störung Solar".
- A starting SystaComfort restarts a running Aqua (command `0B 03 RST`) and
  takes it over.
- If the controller stops sending, the Aqua stays silent on the bus until it is
  restarted.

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

SystaExpresso II fresh water controller, address `0x14`. Status frame
`FC 37 14 01` (58 bytes), firmware from `FD 05 AA 14`. Decoded from the same
tables as the other devices (verified against firmware 2.1.6), so
`systa_device: [expresso_ii]` is no longer needed.

| Kind | Content | Old kind (still valid) |
|---|---|---|
| `expresso_ii_tkw_avg` | Averaged cold water temperature, °C | `expresso_ii_ta` |
| `expresso_ii_tww` | Hot water temperature, °C | `expresso_ii_two` |
| `expresso_ii_tkw` | Cold water temperature, °C | |
| `expresso_ii_vkw` | Hot water draw flow, l/min | `expresso_ii_dfl_tw` |
| `expresso_ii_tsp` | Tank temperature, °C | |
| `expresso_ii_vsp` | Tank side flow, l/min | `expresso_ii_raw_18` |
| `expresso_ii_dhw_setpoint` | Hot water setpoint, °C (assumed) | `expresso_ii_two_s` |
| `expresso_ii_flow_hw1`, `_flow_hw2` | Heating water flow, two measuring points, l/min (assumed) | `expresso_ii_dfl_hz1`, `_dfl_hz2` |
| `expresso_ii_tank_setpoint` | Tank setpoint, °C (assumed) | `expresso_ii_tsp_s` |
| `expresso_ii_boiler_pump` | Boiler pump, % (assumed) | `expresso_ii_pk` |
| `expresso_ii_tank_pump_act`, `_tank_pump_ref` | Tank pump actual and reference value (percent = act x 100 / ref) | `expresso_ii_p_sp` (act) |
| `expresso_ii_draw_flow_max` | Maximum draw flow, l/min | `expresso_ii_raw_48` |
| `expresso_ii_error_code` | Error code | |
| `expresso_ii_circulation_pump` | Circulation pump, 0 = off | |
| `expresso_ii_timestamp` | Controller clock `DD.MM hh:mm` (text) | |
| `expresso_ii_fw_version` | Firmware (text) | |

`expresso_ii_ta` was named after the outside temperature, but the value is the
averaged cold water temperature; the old name keeps working. The bytes without
a known meaning are still available under their old names
`expresso_ii_raw_28`, `_30`, `_32` (signed), `_35`, `_36`, `_37` (single
bytes), `_38`, `_42`, `_44`, `_46`, without a unit.

### Not available on the bus

Some values shown on the controller display are computed inside the device and
never transmitted. Heat meter readings (domestic hot water, circulation) fall
into this category — no register in the frame moves when hot water is drawn,
so they cannot be recovered by listening. The same applies to the Aqua's
maximum collector temperature.

Note that the Aqua `sol` register (instantaneous solar power) reads 0 on all
known installations.
