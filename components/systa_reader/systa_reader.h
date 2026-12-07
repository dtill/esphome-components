#pragma once
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "decoder.h"
#include <string>
#include <vector>

namespace esphome {
namespace systa_reader {

class CompactDecoder;
class Expresso2Decoder;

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

  // table-driven fields (kinds.py: field_num / group_num)
  void add_field_sensor(uint8_t field, sensor::Sensor *s) { table_.add_sensor(field, s); }
  void add_field_text_sensor(uint8_t field, text_sensor::TextSensor *s) { table_.add_text_sensor(field, s); }
  void add_field_binary_sensor(uint8_t field, uint8_t bit, binary_sensor::BinarySensor *s) {
    table_.add_binary_sensor(field, bit, s);
  }
  void add_group_text_sensor(uint8_t group, text_sensor::TextSensor *s) { table_.add_group_sensor(group, s); }
  void add_version_text_sensor(uint8_t address, text_sensor::TextSensor *s) { table_.add_version_sensor(address, s); }
  void add_display_text_sensor(uint8_t channel, text_sensor::TextSensor *s) { table_.add_display_sensor(channel, s); }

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
  void add_sink_expresso_ii(HexSink *s) { sinks_expresso_ii_.push_back(s); }

  friend class CompactDecoder;
  friend class Expresso2Decoder;

  // setters (werden von Subplatforms aufgerufen)

  // EXPRESSO-II: frame offsets of the registers that are not identified yet.
  // Explicit table rather than a stride, because the widths differ: most are
  // u16, [32] is signed and [35] is a single byte. The decoder owns the
  // per-offset width; this is only the addressing.
  static constexpr int kExpresso2RawOffsets[] = {18, 28, 30, 32, 35, 36,
                                                 37, 38, 42, 44, 46, 48};
  static constexpr int kExpresso2RawCount =
      sizeof(kExpresso2RawOffsets) / sizeof(kExpresso2RawOffsets[0]);
  static int expresso_ii_raw_index(int off) {
    for (int i = 0; i < kExpresso2RawCount; i++)
      if (kExpresso2RawOffsets[i] == off)
        return i;
    return -1;
  }

  // EXPRESSO-II numeric
  void set_expresso_ii_ta_sensor(sensor::Sensor *s) { expresso_ii_ta_ = s; }
  void set_expresso_ii_tkw_sensor(sensor::Sensor *s) { expresso_ii_tkw_ = s; }
  void set_expresso_ii_tsp_sensor(sensor::Sensor *s) { expresso_ii_tsp_ = s; }
  void set_expresso_ii_tsp_s_sensor(sensor::Sensor *s) { expresso_ii_tsp_s_ = s; }
  void set_expresso_ii_two_s_sensor(sensor::Sensor *s) { expresso_ii_two_s_ = s; }
  void set_expresso_ii_dfl_tw_sensor(sensor::Sensor *s) { expresso_ii_dfl_tw_ = s; }
  void set_expresso_ii_dfl_hz1_sensor(sensor::Sensor *s) { expresso_ii_dfl_hz1_ = s; }
  void set_expresso_ii_dfl_hz2_sensor(sensor::Sensor *s) { expresso_ii_dfl_hz2_ = s; }
  void set_expresso_ii_p_sp_sensor(sensor::Sensor *s) { expresso_ii_p_sp_ = s; }
  void set_expresso_ii_two_sensor(sensor::Sensor *s) { expresso_ii_two_ = s; }
  void set_expresso_ii_pk_sensor(sensor::Sensor *s) { expresso_ii_pk_ = s; }
  void set_expresso_ii_raw_sensor(int off, sensor::Sensor *s) {
    const int i = expresso_ii_raw_index(off);
    if (i >= 0)
      expresso_ii_raw_[i] = s;
  }
  // EXPRESSO-II text
  void set_expresso_ii_timestamp_text_sensor(text_sensor::TextSensor *t) { expresso_ii_timestamp_ = t; }
  void set_expresso_ii_fw_version_text_sensor(text_sensor::TextSensor *t) { expresso_ii_fw_version_ = t; }

  inline void pub_expresso_ii_ta(float v) { if (expresso_ii_ta_) expresso_ii_ta_->publish_state(v);}
  inline void pub_expresso_ii_tkw(float v) { if (expresso_ii_tkw_) expresso_ii_tkw_->publish_state(v);}
  inline void pub_expresso_ii_tsp(float v) { if (expresso_ii_tsp_) expresso_ii_tsp_->publish_state(v);}
  inline void pub_expresso_ii_tsp_s(float v) { if (expresso_ii_tsp_s_) expresso_ii_tsp_s_->publish_state(v);}
  inline void pub_expresso_ii_two_s(float v) { if (expresso_ii_two_s_) expresso_ii_two_s_->publish_state(v);}
  inline void pub_expresso_ii_dfl_tw(float v) { if (expresso_ii_dfl_tw_) expresso_ii_dfl_tw_->publish_state(v);}
  inline void pub_expresso_ii_dfl_hz1(float v) { if (expresso_ii_dfl_hz1_) expresso_ii_dfl_hz1_->publish_state(v);}
  inline void pub_expresso_ii_dfl_hz2(float v) { if (expresso_ii_dfl_hz2_) expresso_ii_dfl_hz2_->publish_state(v);}
  inline void pub_expresso_ii_p_sp(float v) { if (expresso_ii_p_sp_) expresso_ii_p_sp_->publish_state(v);}
  inline void pub_expresso_ii_two(float v) { if (expresso_ii_two_) expresso_ii_two_->publish_state(v);}
  inline void pub_expresso_ii_pk(float v) { if (expresso_ii_pk_) expresso_ii_pk_->publish_state(v);}
  inline void pub_expresso_ii_raw(int off, float v) {
    const int i = expresso_ii_raw_index(off);
    if (i >= 0 && expresso_ii_raw_[i])
      expresso_ii_raw_[i]->publish_state(v);
  }
  inline void pub_expresso_ii_timestamp(const std::string &s) { if (expresso_ii_timestamp_) expresso_ii_timestamp_->publish_state(s);}
  inline void pub_expresso_ii_fw_version(const std::string &s) { if (expresso_ii_fw_version_) expresso_ii_fw_version_->publish_state(s);}

  // COMPACT Setter
  void set_compact_ta_sensor(sensor::Sensor *s) { compact_ta_ = s; }
  void set_compact_two_sensor(sensor::Sensor *s) { compact_two_ = s; }
  void set_compact_fa_tv_sensor(sensor::Sensor *s) { compact_fa_tv_ = s; }
  void set_compact_fa_tr_sensor(sensor::Sensor *s) { compact_fa_tr_ = s; }
  void set_compact_ti_sensor(sensor::Sensor *s) { compact_ti_ = s; }
  void set_compact_ti_s_sensor(sensor::Sensor *s) { compact_ti_s_ = s; }
  void set_compact_tv_s_sensor(sensor::Sensor *s) { compact_tv_s_ = s; }
  void set_compact_two_s_sensor(sensor::Sensor *s) { compact_two_s_ = s; }
  void set_compact_status_code_sensor(sensor::Sensor *s) { compact_status_code_ = s;}
  void set_compact_timestamp_text_sensor(text_sensor::TextSensor *t) { compact_timestamp_ = t;}

  // COMPACT: private Publisher
  inline void pub_compact_ta(float v) {
    if (compact_ta_)
      compact_ta_->publish_state(v);
  }
  inline void pub_compact_two(float v) {
    if (compact_two_)
      compact_two_->publish_state(v);
  }
  inline void pub_compact_fa_tv(float v) {
    if (compact_fa_tv_)
      compact_fa_tv_->publish_state(v);
  }
  inline void pub_compact_fa_tr(float v) {
    if (compact_fa_tr_)
      compact_fa_tr_->publish_state(v);
  }
  inline void pub_compact_ti(float v) {
    if (compact_ti_)
      compact_ti_->publish_state(v);
  }
  inline void pub_compact_ti_s(float v) {
    if (compact_ti_s_)
      compact_ti_s_->publish_state(v);
  }
  inline void pub_compact_tv_s(float v) {
    if (compact_tv_s_)
      compact_tv_s_->publish_state(v);
  }
  inline void pub_compact_two_s(float v) {
    if (compact_two_s_)
      compact_two_s_->publish_state(v);
  }
  inline void pub_compact_status_code(float v) {
    if (compact_status_code_)
      compact_status_code_->publish_state(v);
  }
  inline void pub_compact_timestamp(const std::string &s) {
    if (compact_timestamp_)
      compact_timestamp_->publish_state(s);
  }

  // General setters
  bool log_invalid() const { return log_invalid_; }

  // Temperatur (raw / 10) für die Decoder. Fühler-Fehlerwerte (fehlender oder
  // defekter Fühler) werden bei jedem Frame als ESP_LOGW gemeldet (nur bei
  // VERBOSE) und mit sensor_fault_as_nan als NaN zurückgegeben.
  //   unsigned: raw >= 0xFE00            (>= 6502.4 °C, z.B. FED8 = 6524.0)
  //   signed:   raw <= -300 / >= 0x7F00  (<= -30.0 °C, z.B. FED4; >= 3251.2 °C)
  float temp_u16(const char *tag, const char *name, uint16_t raw) const;
  float temp_s16(const char *tag, const char *name, int16_t raw) const;
  void publish_hex_all(const std::string &hex) {
    for (auto *s : sinks_all_)
      s->publish_frame_hex(hex);
  }
  void publish_hex_expresso_ii(const std::string &hex) {
    for (auto *s : sinks_expresso_ii_)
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
  static std::vector<uint8_t> hex_to_bytes_(const std::string &hex);
  void inject_test_frames_();

  // kleiner Router für FC-Frames (ruft nur das gewählte Gerät auf)
  void route_fc_frame_to_device_(const std::vector<uint8_t> &frame,
                                 const std::vector<uint8_t> &payload,
                                 const std::string &hex);
  // kleiner Router für 0F-Frames (ruft nur das gewählte Gerät auf)
  void route_version_frame_(const std::vector<uint8_t> &frame);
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
  std::vector<HexSink *> sinks_expresso_ii_;
  bool log_invalid_{true};
  bool sensor_fault_as_nan_{false};
  TableDecoder table_;
  float temp_fault_(const char *tag, const char *name, float value,
                    uint16_t raw) const;


  // decoder instance
  Expresso2Decoder *expresso_ii_{nullptr};
  // EXPRESSO-II sensors
  sensor::Sensor *expresso_ii_ta_{nullptr};
  sensor::Sensor *expresso_ii_tkw_{nullptr};
  sensor::Sensor *expresso_ii_tsp_{nullptr};
  sensor::Sensor *expresso_ii_tsp_s_{nullptr};
  sensor::Sensor *expresso_ii_two_s_{nullptr};
  sensor::Sensor *expresso_ii_dfl_tw_{nullptr};
  sensor::Sensor *expresso_ii_dfl_hz1_{nullptr};
  sensor::Sensor *expresso_ii_dfl_hz2_{nullptr};
  sensor::Sensor *expresso_ii_p_sp_{nullptr};
  sensor::Sensor *expresso_ii_two_{nullptr};
  sensor::Sensor *expresso_ii_pk_{nullptr};
  sensor::Sensor *expresso_ii_raw_[kExpresso2RawCount]{nullptr};
  text_sensor::TextSensor *expresso_ii_timestamp_{nullptr};
  text_sensor::TextSensor *expresso_ii_fw_version_{nullptr};

  // decoder instances
  CompactDecoder *compact_{nullptr};
  // COMPACT sensor pointers
  sensor::Sensor *compact_ta_{nullptr};
  sensor::Sensor *compact_two_{nullptr};
  sensor::Sensor *compact_fa_tv_{nullptr};
  sensor::Sensor *compact_fa_tr_{nullptr};
  sensor::Sensor *compact_ti_{nullptr};
  sensor::Sensor *compact_ti_s_{nullptr};
  sensor::Sensor *compact_tv_s_{nullptr};
  sensor::Sensor *compact_two_s_{nullptr};
  sensor::Sensor *compact_status_code_{nullptr};
  text_sensor::TextSensor *compact_timestamp_{nullptr};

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
