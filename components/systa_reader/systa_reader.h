#pragma once
#include "esphome/core/defines.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#ifdef USE_EVENT
#include "esphome/components/event/event.h"
#endif
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "decoder.h"
#include <string>
#include <vector>

namespace esphome {
namespace systa_reader {


class SystaReader : public uart::UARTDevice, public Component {
public:
  // 32-bit space for future devices (up to 32 flags)
  static constexpr uint32_t DEV_AQUA = (1u << 0);
  static constexpr uint32_t DEV_AQUA_II = (1u << 1);
  static constexpr uint32_t DEV_MODULA = (1u << 2);
  static constexpr uint32_t DEV_ESPRESSO = (1u << 3);
  static constexpr uint32_t DEV_SOLAR = (1u << 4);
  static constexpr uint32_t DEV_COMPACT = (1u << 5);
  static constexpr uint32_t DEV_PALLETTI_II = (1u << 6);
  static constexpr uint32_t DEV_COMFORT = (1u << 7);
  static constexpr uint32_t DEV_EXPRESSO_II = (1u << 8);
  // reserve more bits for future devices:
  // static constexpr uint32_t DEV_FOO   = (1u << 4);
  // static constexpr uint32_t DEV_BAR   = (1u << 5);
  // ...

  // TEST-Daten aus YAML
  void set_test_data_frames(const std::vector<std::string> &v) {
    test_data_hex_ = v;
  }

  // config
  void set_log_invalid(bool v) { log_invalid_ = v; }
  void set_sensor_fault_as_nan(bool v) { sensor_fault_as_nan_ = v; }
  void set_german(bool v) { table_.set_german(v); }
  // controller restarts seen on the bus since the ESP started (counted here)
  void set_restarts_sensor(sensor::Sensor *s) { restarts_sensor_ = s; }

  // table-driven fields (kinds.py: field_num / group_num)
  void add_field_sensor(uint8_t field, sensor::Sensor *s) { table_.add_sensor(field, s); }
  void add_field_text_sensor(uint8_t field, text_sensor::TextSensor *s) { table_.add_text_sensor(field, s); }
  void add_field_binary_sensor(uint8_t field, uint8_t bit, binary_sensor::BinarySensor *s) {
    table_.add_binary_sensor(field, bit, s);
  }
  void add_group_text_sensor(uint8_t group, text_sensor::TextSensor *s) { table_.add_group_sensor(group, s); }
  void add_version_text_sensor(uint8_t address, text_sensor::TextSensor *s) { table_.add_version_sensor(address, s); }
  void add_display_text_sensor(uint8_t channel, text_sensor::TextSensor *s) { table_.add_display_sensor(channel, s); }
  void add_room_temp_sensor(uint8_t channel, sensor::Sensor *s) { table_.add_room_temp_sensor(channel, s); }
  // last key pressed on the operating unit of that display channel as text ("enter", "back+minus"),
  // empty again after KEY_TEXT_CLEAR_MS, so the same key twice also arrives twice
  void add_key_text_sensor(uint8_t channel, text_sensor::TextSensor *s) { key_texts_.push_back({channel, s, 0}); }
#ifdef USE_EVENT
  // key presses on the operating unit of that display channel
  void add_key_event(uint8_t channel, event::Event *e) { key_events_.push_back({channel, e}); }
#endif

  // lifecycle
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void set_enabled_mask(uint32_t m) { enabled_mask_ = m; }

  // raw sinks
  class HexSink {
  public:
    virtual void publish_frame_hex(const std::string &hex) = 0;
    virtual ~HexSink() = default;
  };
  void add_sink_all(HexSink *s) { sinks_all_.push_back(s); }
  // FC frames with this source address (0B Aqua, ...), after the checksum check
  void add_sink_source(uint8_t address, HexSink *s) { sinks_source_.push_back({address, s}); }

  // General setters
  bool log_invalid() const { return log_invalid_; }

  void publish_hex_all(const std::string &hex) {
    for (auto *s : sinks_all_)
      s->publish_frame_hex(hex);
  }
private:
  uint32_t enabled_mask_{0};
  enum class RxState { SEEK, COLLECT };
  RxState rx_state_{RxState::SEEK};

  // current in-progress frame buffer and target size when known
  std::vector<uint8_t> cur_;
  size_t need_total_{0}; // 0 => unknown yet

  // bytes consumed in SEEK that didn't match a known sync — flushed via
  // ESP_LOGV when we either sync up, hit the cap, or get a hard desync from a
  // rejected partial frame. Lets unknown sender frames show up in the log.
  std::vector<uint8_t> skipped_;
  // 128 bytes = 256 hex chars: stays below the logger line limit
  // (tx_buffer_size 512 incl. prefix), longer lines get truncated.
  static constexpr size_t kSkippedFlushCap = 128;
  void flush_skipped_(const char *reason);
  // Controller restart: the bus is silent while the controller is off (the
  // Aqua does not send without its controller either), so traffic after at
  // least kBusSilenceMs without a byte counts as a restart. "0F/10/11 02 05 FF"
  // is not a restart marker: it switches the backlight of the operating unit
  // on and repeats every few seconds while a fault flashes. The first status
  // frame per source after a restart carries start-up values (TI = setpoint,
  // setpoints 0) and is not decoded. Returns true if the frame is to be skipped.
  bool restart_filter_(const std::vector<uint8_t> &frame);
  void count_restart_(const char *how);
  void check_bus_silence_();

  // Emit a labeled ESP_LOGV line ("FC HEX:", "Cmd HEX:", "Display HEX:", …)
  // for any frame >= 4 bytes. Used both for live bus traffic and for
  // injected test_data, so test frames are visible even when their target
  // decoder isn't enabled in the YAML.
  void log_frame_hex_(const std::vector<uint8_t> &frame,
                      const std::string &hex);

  // how many frames we’ll cut per loop() call (keeps latency low)
  static constexpr uint8_t kMaxFramesPerLoop = 3;

  // compute expected total size from partial header; SIZE_MAX => hard desync
  size_t expect_total_if_known_(const std::vector<uint8_t> &v) const;

  // Test-Injector
  std::vector<std::string> test_data_hex_{};
  uint32_t last_inject_ms_{0};
  static constexpr uint32_t RESTART_WINDOW_MS = 30 * 1000;
  bool restart_active_{false};
  uint32_t restart_ms_{0};
  std::vector<uint8_t> restart_seen_;  // sources whose first frame was skipped
  sensor::Sensor *restarts_sensor_{nullptr};
  uint32_t restarts_{0};
  static constexpr uint32_t kBusSilenceMs = 5000;  // normal traffic never pauses this long
  uint32_t last_rx_ms_{0};          // last loop() that saw UART data (0 = none since boot)
  uint32_t last_loop_ms_{0};        // guards against a stalled loop looking like silence
  uint32_t errlog_read_ms_{0};      // last "0B 02 12 <n>" (error log read by a client)
  bool errlog_read_seen_{false};
  static std::vector<uint8_t> hex_to_bytes_(const std::string &hex);
  void inject_test_frames_();

  // kleiner Router für FC-Frames (ruft nur das gewählte Gerät auf)
  void route_fc_frame_to_device_(const std::vector<uint8_t> &frame,
                                 const std::vector<uint8_t> &payload,
                                 const std::string &hex);
  // kleiner Router für 0F-Frames (ruft nur das gewählte Gerät auf)
  void route_version_frame_(const std::vector<uint8_t> &frame);
  std::vector<uint8_t> display_last_[3];  // last plausible text, channel 0F / 10 / 11
  int16_t room_last_[3]{0, 0, 0};          // last room temperature per channel
  bool room_seen_[3]{false, false, false};
  uint8_t keys_last_[3]{0, 0, 0};          // last key bits per channel
  struct KeyText {
    uint8_t channel;
    text_sensor::TextSensor *sensor;
    uint32_t clear_ms;  // millis() of the last key, 0 = already empty
  };
  std::vector<KeyText> key_texts_;
  static constexpr uint32_t KEY_TEXT_CLEAR_MS = 500;
  void clear_key_texts_();
#ifdef USE_EVENT
  struct KeyEvent {
    uint8_t channel;
    event::Event *event;
  };
  std::vector<KeyEvent> key_events_;
#endif
  // "<ch> 04 01 <keys> <room s2>": answer of the operating unit on that channel
  void route_display_aux_(const std::vector<uint8_t> &frame);
  void route_display_frame_to_device_(const std::vector<uint8_t> &frame,
                                      const std::vector<uint8_t> &payload,
                                      const std::string &hex);

  // utils
  static uint8_t
  checksum_twos_complement_(const std::vector<uint8_t> &data_wo_last);
  static std::string to_hex_(const std::vector<uint8_t> &buf);

  // state
  std::vector<HexSink *> sinks_all_;
  struct SourceSink {
    uint8_t address;
    HexSink *sink;
  };
  std::vector<SourceSink> sinks_source_;
  bool log_invalid_{true};
  bool sensor_fault_as_nan_{false};
  TableDecoder table_;


};

// concrete text sensor sink
class SystaReaderTextSensor : public text_sensor::TextSensor,
                              public Component,
                              public SystaReader::HexSink {
public:
  void publish_frame_hex(const std::string &hex) override {
    this->publish_state(hex);
  }
};

} // namespace systa_reader
} // namespace esphome
