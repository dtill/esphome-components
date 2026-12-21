#pragma once
// Generic decoder for the frame types in systa_fields.h (generated from the
// .ksy specs), plus firmware version (FD 05 AA) and display text (0F). Only
// fields with a registered sensor are read. A value is published when it
// changes and at least every REPUBLISH_MS. Field and group numbers come from
// kinds.py (Python codegen), so main.cpp never includes the tables.

#include <cstdint>
#include <string>
#include <vector>

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"

namespace esphome {
namespace systa_reader {

class TableDecoder {
 public:
  static constexpr uint32_t REPUBLISH_MS = 60 * 1000;
  // display text changes are published at most this often
  static constexpr uint32_t DISPLAY_MIN_INTERVAL_MS = 5 * 60 * 1000;
  // display text is logged at INFO only after it stayed the same this long
  // (the Comfort room temperature flickers between two values every second)
  static constexpr uint32_t DISPLAY_LOG_STABLE_MS = 10 * 1000;

  void add_sensor(uint8_t field, sensor::Sensor *s) { add_(field, NUMBER, s); }
  void add_text_sensor(uint8_t field, text_sensor::TextSensor *s) { add_(field, TEXT, s); }
  void add_binary_sensor(uint8_t field, uint8_t bit, binary_sensor::BinarySensor *s) { add_(field, BIT, s, bit); }
  void add_group_sensor(uint8_t group, text_sensor::TextSensor *s);
  // address = source address of the FD 05 AA frame (0B Aqua, 0C Comfort, ...)
  void add_version_sensor(uint8_t address, text_sensor::TextSensor *s) {
    bindings_.push_back(Binding{s, 0, 0, address, 0, FW_VERSION, false, 0});
  }
  // channel = display sync byte (0F, 10, 11)
  void add_display_sensor(uint8_t channel, text_sensor::TextSensor *s) {
    bindings_.push_back(Binding{s, 0, 0, channel, 0, DISPLAY_TEXT, false, 0});
  }
  // room temperature measured by the operating unit on that display channel
  void add_room_temp_sensor(uint8_t channel, sensor::Sensor *s) {
    bindings_.push_back(Binding{s, 0, 0, channel, 0, ROOM_TEMP, false, 0});
  }
  // the room temperature flickers by 0.1 several times a second: a change is
  // published at most this often (and the value at least every REPUBLISH_MS)
  static constexpr uint32_t ROOM_TEMP_MIN_INTERVAL_MS = 10 * 1000;
  // display channel 0F / 10 / 11 -> 0 / 1 / 2
  static int display_index(uint8_t channel) { return channel == 0x11 ? 2 : channel == 0x10 ? 1 : 0; }

  // German texts for enum text sensors (language: de)
  void set_german(bool v) { german_ = v; }

  void on_frame(const std::vector<uint8_t> &frame, bool fault_as_nan);
  void on_version(uint8_t address, uint8_t major, uint8_t minor, uint8_t patch);
  void on_display(uint8_t channel, const uint8_t *text, size_t len);
  void on_room_temp(uint8_t channel, int16_t raw);
  size_t size() const { return bindings_.size(); }

 protected:
  enum Kind : uint8_t { NUMBER, TEXT, BIT, GROUP, FW_VERSION, DISPLAY_TEXT, ROOM_TEMP };
  struct Binding {
    void *target;
    int32_t last;      // last raw value; DISPLAY_TEXT: millis() of the last text change
    uint32_t last_ms;  // millis() of the last publish
    uint8_t frame;     // index into FRAMES; FW_VERSION: address, DISPLAY_TEXT/ROOM_TEMP: channel
    uint8_t index;     // field index in that frame's table, group number for GROUP
    uint8_t kind;
    bool has_last;
    uint8_t bit;  // BIT: bit number in the field
  };
  void add_(uint8_t field, uint8_t kind, void *target, uint8_t bit = 0);
  std::vector<Binding> bindings_;
  // The Aqua II (24) also sends an Aqua status frame (FC 1F 0B 01) with a
  // binary instead of BCD clock. Set once any frame from 24 was seen.
  bool aqua_ii_seen_{false};
  bool german_{false};
  std::string display_logged_[3];  // last text logged at INFO, channel 0F / 10 / 11
  std::string display_pending_[3];  // current text, waiting to be stable
  uint32_t display_pending_ms_[3]{0, 0, 0};
};

}  // namespace systa_reader
}  // namespace esphome
