#pragma once
#include "systa_reader.h"
#include <vector>
#include <string>

namespace esphome {
namespace systa_reader {

class ComfortDecoder {
 public:
  explicit ComfortDecoder(SystaReader &owner) : r_(owner) {}

  void on_fc_frame(const std::vector<uint8_t>& frame,
                   const std::vector<uint8_t>& payload,
                   const std::string &hex);

  // Firmware-version announce: FD 05 AA 0C <major> <minor> <patch> <chk>
  void on_fd_version_frame(uint8_t major, uint8_t minor, uint8_t patch);

  // Display text: 11 22 04 00 <32 chars> <chk> (sent several times per second)
  void on_display_frame(const std::vector<uint8_t>& frame,
                        const std::vector<uint8_t>& payload,
                        const std::string &hex);

 private:
  static inline uint16_t read_u16_be(const std::vector<uint8_t> &b, int i) { return uint16_t((b[i]<<8)|b[i+1]); }
  static inline int16_t  read_s16_be(const std::vector<uint8_t> &b, int i) { return int16_t((b[i]<<8)|b[i+1]); }
  static inline uint32_t read_u32_be(const std::vector<uint8_t> &b, int i) { return (uint32_t(b[i])<<24)|(uint32_t(b[i+1])<<16)|(uint32_t(b[i+2])<<8)|uint32_t(b[i+3]); }
  static inline uint8_t  read_u8(const std::vector<uint8_t> &b, int i) { return b[i]; }

  // Display-Dedupe/Throttle (wie Aqua): höchstens alle 5 min ein neuer Wert,
  // ein zurückgehaltener Text wird nach Ablauf veröffentlicht
  std::string last_display_;
  std::string pending_display_;
  uint32_t    last_display_ms_{0};
  static constexpr uint32_t DISPLAY_MIN_INTERVAL_MS = 5 * 60 * 1000;

  SystaReader &r_;
};

} // namespace systa_reader
} // namespace esphome
