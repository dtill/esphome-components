#include "systa_reader.h"
#include "esphome/core/log.h"
#include "frame_note.h"
#include <cmath>
#include <cstdlib>

namespace esphome {
namespace systa_reader {

static const char *const TAG = "systa_reader";

void SystaReader::setup() {
  if (restarts_sensor_ != nullptr)
    restarts_sensor_->publish_state(0);
  for (auto &k : key_texts_)
    k.sensor->publish_state("");  // no key yet
}

void SystaReader::loop() {
  // 1) Testframes alle 10s injizieren (ohne den UART-Empfang zu blockieren)
  if (!test_data_hex_.empty()) {
    const uint32_t now = millis();
    if ((now - last_inject_ms_ >= 10000U) || (now < last_inject_ms_)) {
      inject_test_frames_();
      last_inject_ms_ = now;
    }
  }

  check_bus_silence_();
  clear_key_texts_();

  uint8_t frames_done = 0;
  // read/parse while data available AND we haven't exceeded our per-loop budget
  while ((this->available() || (need_total_ && cur_.size() >= need_total_)) &&
         frames_done < kMaxFramesPerLoop) {
    // 1) ensure we’re synced to a start byte
    if (rx_state_ == RxState::SEEK) {
      uint8_t b;
      bool synced = false;
      while (this->available()) {
        if (!this->read_byte(&b))
          break;
        if (b == 0xFC || b == 0xFD || b == 0x0F || b == 0x10 || b == 0x11 || b == 0x0A ||
            b == 0x0B || b == 0x0C || b == 0x0D) {
          flush_skipped_("pre-sync");
          cur_.clear();
          cur_.push_back(b);
          need_total_ = 0;
          rx_state_ = RxState::COLLECT;
          synced = true;
          break;
        }
        skipped_.push_back(b);
        if (skipped_.size() >= kSkippedFlushCap)
          flush_skipped_("cap");
      }
      if (!synced)
        break; // no sync yet → wait for more UART data
    }
    // 2) COLLECT: pull just enough to decide/complete the frame
    if (rx_state_ == RxState::COLLECT) {
      // if we don't know total yet, read a few header bytes to decide
      while (this->available() &&
             (need_total_ == 0 || cur_.size() < need_total_)) {
        uint8_t b;
        if (!this->read_byte(&b))
          break;
        cur_.push_back(b);

        if (need_total_ == 0) {
          const size_t expect = expect_total_if_known_(cur_);
          if (expect == SIZE_MAX) {
            // hard desync: log the rejected partial, then resync
            ESP_LOGV(TAG, "%-18s HEX: %s", "REJECT", to_hex_(cur_).c_str());
            // push the bytes back into skipped_ minus the first (sync byte
            // that didn't pan out) so a fresh sync inside them can still
            // surface in the log
            for (size_t i = 1; i < cur_.size(); i++)
              skipped_.push_back(cur_[i]);
            cur_.clear();
            rx_state_ = RxState::SEEK;
            need_total_ = 0;
            break;
          } else if (expect != 0) {
            need_total_ = expect; // we now know the total size
          }
        }
      }
      // if we still don't have a full frame, give UART time to refill
      if (need_total_ == 0 || cur_.size() < need_total_)
        break;
      // 3) we have a whole frame in cur_ → dump raw, verify & route
      const std::string hex = to_hex_(cur_);
      log_frame_hex_(cur_, hex);
#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_VERBOSE
      if (cur_.size() >= 4)
        publish_hex_all(hex);
#endif
      const uint8_t calc = checksum_twos_complement_(
          std::vector<uint8_t>(cur_.begin(), cur_.end() - 1));
      const uint8_t got = cur_.back();
      const bool checksum_ok = (calc == got);
      if (!checksum_ok && this->log_invalid_) {
        ESP_LOGE(TAG, "Checksum invalid (got %02X, expected %02X)", got, calc);
      }
      // broken frame: raw dump above is all we do — never route it to the
      // decoders, otherwise garbage ends up in sensors / display text
      if (!checksum_ok) {
        cur_.clear();
        need_total_ = 0;
        rx_state_ = RxState::SEEK;
        frames_done++;
        continue;
      }
      const bool skip = restart_filter_(cur_);
      if ((cur_[0] == 0xFC || cur_[0] == 0xFD) && !skip)
        table_.on_frame(cur_, sensor_fault_as_nan_);
      if (cur_[0] == 0xFC && !skip) {
        // payload for device decoders
        std::vector<uint8_t> payload(cur_.begin() + 4, cur_.end() - 1);
        route_fc_frame_to_device_(cur_, payload, hex);
      } else if (cur_[0] >= 0x0F && cur_[0] <= 0x11 && cur_.size() == 37) {
        // display text: <ch> 22 04 00 <32 chars> <chk>, channel 0F, 10 or 11
        std::vector<uint8_t> payload(cur_.begin() + 4, cur_.end() - 1);
        route_display_frame_to_device_(cur_, payload, hex);
      } else if (cur_[0] >= 0x0F && cur_[0] <= 0x11 && cur_.size() == 7) {
        route_display_aux_(cur_);
      } else if (cur_[0] == 0xFD && cur_[2] == 0xAA &&
                 ((cur_.size() == 8 && cur_[1] == 0x05) || (cur_.size() == 13 && cur_[1] == 0x0A))) {
        route_version_frame_(cur_);
      }
      // 4) reset for next frame (there may already be more bytes pending)
      cur_.clear();
      need_total_ = 0;
      rx_state_ = RxState::SEEK;
      frames_done++;
    }
  }
}

void SystaReader::route_fc_frame_to_device_(const std::vector<uint8_t> &frame,
                                            const std::vector<uint8_t> &payload,
                                            const std::string &hex) {
  if (frame.size() < 4 || frame[0] != 0xFC)
    return;
  const uint8_t f2 = frame[2];
  // raw hex per source address (text_sensor mode: raw, filter: aqua)
  for (auto &e : sinks_source_)
    if (e.address == f2)
      e.sink->publish_frame_hex(hex);
}

// Firmware-version announce: FD 05 AA <addr> <major> <minor> <patch> <chk>
// or the long form of Comfort II / Compact II:
// FD 0A AA <addr> 09 <type> <major> <minor> <patch> 00 00 00 <chk>
// <addr> is the source address of that device's FC frames (0B Aqua, 0C
// Comfort, 0D Compact, 14 Expresso II, 24 Aqua II).
void SystaReader::route_version_frame_(const std::vector<uint8_t> &frame) {
  const uint8_t addr = frame[3];
  const size_t v = frame[1] == 0x0A ? 6 : 4;
  table_.on_version(addr, frame[v], frame[v + 1], frame[v + 2]);
}

// Display text frames: 0F 22 04 00 (Aqua, Compact, Comfort up to 1.32.1) or
// 11 22 04 00 (Comfort 2.6.1), 32 characters + checksum
void SystaReader::route_display_frame_to_device_(
    const std::vector<uint8_t> &frame, const std::vector<uint8_t> &payload,
    const std::string & /*hex*/) {
  if (frame.size() < 4 || frame[0] < 0x0F || frame[0] > 0x11 ||
      frame[1] != 0x22 || frame[2] != 0x04 || frame[3] != 0x00)
    return;
  // A broken frame passes the 8-bit checksum about once in 256. Real texts
  // never hold control bytes 08-1F or 7F-9F (00-07 are the custom LCD glyphs,
  // e.g. Polish letters), and the controller repeats every text several times
  // a second: a text only counts once it arrived twice in a row.
  for (uint8_t b : payload) {
    if ((b >= 0x08 && b < 0x20) || (b >= 0x7F && b < 0xA0)) {
      ESP_LOGV(TAG, "Display %02X text dropped (implausible byte %02X)", frame[0], b);
      return;
    }
  }
  std::vector<uint8_t> &last = display_last_[TableDecoder::display_index(frame[0])];
  const bool repeated = (last == payload);
  last = payload;
  if (repeated)
    table_.on_display(frame[0], payload.data(), payload.size());
}

// Key text sensors go back to "" KEY_TEXT_CLEAR_MS after the last key.
void SystaReader::clear_key_texts_() {
  if (key_texts_.empty())
    return;
  const uint32_t now = millis();
  for (auto &k : key_texts_) {
    if (k.clear_ms != 0 && now - k.clear_ms >= KEY_TEXT_CLEAR_MS) {
      k.clear_ms = 0;
      k.sensor->publish_state("");
    }
  }
}

void SystaReader::route_display_aux_(const std::vector<uint8_t> &frame) {
  if (frame.size() != 7 || frame[1] != 0x04 || frame[2] != 0x01)
    return;
  // same as display text: a value only counts once it arrived twice in a
  // row (the unit answers every text, several times a second)
  const int ch = TableDecoder::display_index(frame[0]);
  const int16_t raw = (int16_t) ((frame[4] << 8) | frame[5]);
  // keys: a press lasts only 1-3 answers, so one frame counts. Against random
  // checksum hits only the six key bits are accepted, and only while the room
  // temperature is within 2.0 K of the last one.
  const uint8_t keys = frame[3];
  const bool plausible = (keys & 0xC0) == 0 && room_seen_[ch] && abs(raw - room_last_[ch]) <= 20;
  if (plausible) {
    const uint8_t pressed = keys & ~keys_last_[ch];
    keys_last_[ch] = keys;
    static const char *const NAMES[6] = {"back", "minus", "down", "up", "plus", "enter"};
    std::string text;  // all keys of this frame, "back+minus"
    for (uint8_t bit = 0; bit < 6; bit++) {
      if (!(pressed & (1 << bit)))
        continue;
      ESP_LOGD(TAG, "Display %02X key %s", frame[0], NAMES[bit]);
#ifdef USE_EVENT
      for (auto &k : key_events_)
        if (k.channel == frame[0])
          k.event->trigger(NAMES[bit]);
#endif
      if (!text.empty())
        text += '+';
      text += NAMES[bit];
    }
    if (!text.empty()) {
      const uint32_t now = millis();
      for (auto &k : key_texts_) {
        if (k.channel != frame[0])
          continue;
        if (k.clear_ms != 0)
          k.sensor->publish_state("");  // previous key still shown: empty first, so a repeat is a change
        k.sensor->publish_state(text);
        k.clear_ms = now | 1;  // never 0 while a key is shown
      }
    }
  }
  const bool repeated = room_seen_[ch] && room_last_[ch] == raw;
  room_last_[ch] = raw;
  room_seen_[ch] = true;
  if (repeated)
    table_.on_room_temp(frame[0], raw);
}

void SystaReader::log_frame_hex_(const std::vector<uint8_t> &frame,
                                 const std::string &hex) {
  if (frame.size() < 4)
    return;
  const char *label = "?";
  char unit[20];
  // device frames: "<device> <what>", device by address (FC/FD source,
  // FD 05 AA <addr> version announce, command destination)
  const char *what = nullptr;
  bool cmd = false;
  int addr = -1;
  switch (frame[0]) {
    case 0xFC: what = "Status"; addr = frame[2]; break;
    case 0xFD:
      if (frame[2] == 0xAA) {
        what = "FW";
        addr = frame[3];
      } else {
        what = "Reply";
        addr = frame[2];
      }
      break;
    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x0D:
    case 0x14:
    case 0x24:
      cmd = true;
      addr = frame[0];
      break;
    case 0x0F:
    case 0x10:
    case 0x11: {
      // operating unit by display channel (address), the same frames on every
      // controller: "Unit <ch> <kind>"
      const char *kind;
      if (frame[1] == 0x22 && frame[2] == 0x04 && frame[3] == 0x00)
        kind = "Text";
      else if (frame[2] == 0x01 && frame[1] == 0x04)
        kind = "Keys+Temp";
      else if (frame[2] == 0x05 && frame[1] == 0x02)
        kind = "Light";
      else if (frame[2] == 0x81)
        kind = "Glyphs";  // custom LCD characters (5 x 8 pixel bitmaps)
      else
        kind = frame.size() < 8 ? "Setting" : "Extra";
      snprintf(unit, sizeof(unit), "Unit %02X %s", frame[0], kind);
      label = unit;
      break;
    }
  }
  char full[24];
  if (addr >= 0) {
    const char *dev = nullptr;
    switch (addr) {
      case 0x0A: dev = "Service box"; break;
      case 0x0B: dev = "Aqua"; break;
      case 0x0C: dev = "Comfort"; break;
      case 0x0D: dev = "Compact"; break;
      case 0x14: dev = "Expresso II"; break;
      case 0x24: dev = "Aqua II"; break;
    }
    char unknown[8];
    if (dev == nullptr) {
      snprintf(unknown, sizeof(unknown), "Dev %02X", addr);
      dev = unknown;
    }
    if (cmd)
      snprintf(full, sizeof(full), "Cmd to %s", dev);
    else
      snprintf(full, sizeof(full), "%s %s", dev, what);
    label = full;
  }
  // label padded to the longest one ("Expresso II Status", "Cmd to Expresso II"),
  // so the hex lines up; short known frames get their meaning in brackets
#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_VERBOSE
  char note[208];
  frame_note(frame.data(), frame.size(), note, sizeof(note));
  ESP_LOGV(TAG, "%-18s HEX: %s%s", label, hex.c_str(), note);
#endif
}

void SystaReader::count_restart_(const char *how) {
  ESP_LOGI(TAG, "Controller restart detected (%s)", how);
  restarts_++;
  if (restarts_sensor_ != nullptr)
    restarts_sensor_->publish_state(restarts_);
}

void SystaReader::check_bus_silence_() {
  const uint32_t now = millis();
  const bool loop_ok = last_loop_ms_ != 0 && now - last_loop_ms_ < 1000;
  last_loop_ms_ = now;
  if (!this->available())
    return;
  if (last_rx_ms_ != 0 && loop_ok && now - last_rx_ms_ >= kBusSilenceMs) {
    char how[40];
    snprintf(how, sizeof(how), "bus silent for %u s", (unsigned) ((now - last_rx_ms_) / 1000));
    count_restart_(how);
    restart_seen_.clear();
    restart_active_ = true;
    restart_ms_ = now;
  }
  last_rx_ms_ = now;
}

bool SystaReader::restart_filter_(const std::vector<uint8_t> &frame) {
  const uint32_t now = millis();
  // Aqua start: about 1 s after power-on it sends an empty error log entry
  // "FD 57 11 12 47 FF x 84" without being asked (seen at all 8 starts, FW
  // 2.1.5). A service box reading an empty log gets the same answer, so it
  // only counts without a "0B 02 12 <n>" read in the second before. The
  // first Aqua status frame after a start carries real values: nothing is
  // skipped.
  if (frame.size() == 5 && frame[0] == 0x0B && frame[1] == 0x02 && frame[2] == 0x12) {
    errlog_read_ms_ = now;
    errlog_read_seen_ = true;
    return false;
  }
  if (frame.size() == 90 && frame[0] == 0xFD && frame[1] == 0x57 && frame[2] == 0x11 && frame[3] == 0x12 &&
      frame[4] == 0x47) {
    bool empty = true;
    for (size_t i = 5; i + 1 < frame.size() && empty; i++)
      empty = frame[i] == 0xFF;
    // after a silent bus the restart is already counted (Aqua alone on the bus)
    const bool after_silence = restart_active_ && now - restart_ms_ < 5000;
    if (empty && !after_silence && !(errlog_read_seen_ && now - errlog_read_ms_ < 1000))
      count_restart_("Aqua, empty error log announce");
    return false;
  }
  if (!restart_active_ || frame[0] != 0xFC || frame.size() < 4)
    return false;
  if (now - restart_ms_ > RESTART_WINDOW_MS) {
    restart_active_ = false;
    return false;
  }
  for (uint8_t s : restart_seen_)
    if (s == frame[2])
      return false;
  restart_seen_.push_back(frame[2]);
  ESP_LOGI(TAG, "First status frame of %02X after restart not decoded (start-up values)", frame[2]);
  return true;
}

void SystaReader::flush_skipped_(const char *reason) {
  if (skipped_.empty())
    return;
  // same column layout as the frame lines: "SKIP pre-sync 36   HEX: ..."
  char label[20];
  snprintf(label, sizeof(label), "SKIP %s %u", reason, (unsigned) skipped_.size());
  ESP_LOGV(TAG, "%-18s HEX: %s", label, to_hex_(skipped_).c_str());
  skipped_.clear();
}

uint8_t SystaReader::checksum_twos_complement_(const std::vector<uint8_t> &v) {
  uint32_t sum = 0;
  for (auto b : v)
    sum += b;
  return static_cast<uint8_t>(0 - static_cast<int>(sum & 0xFF));
}

std::string SystaReader::to_hex_(const std::vector<uint8_t> &buf) {
  static const char *digits = "0123456789ABCDEF";
  std::string out;
  out.reserve(buf.size() * 2);
  for (auto b : buf) {
    out.push_back(digits[(b >> 4) & 0x0F]);
    out.push_back(digits[b & 0x0F]);
  }
  return out;
}

std::vector<uint8_t> SystaReader::hex_to_bytes_(const std::string &hex) {
  std::vector<uint8_t> out;
  out.reserve(hex.size() / 2);
  auto hexval = [](char c) -> int {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F')
      return 10 + (c - 'A');
    return -1;
  };
  for (size_t i = 0; i + 1 < hex.size(); i += 2) {
    int hi = hexval(hex[i]);
    int lo = hexval(hex[i + 1]);
    if (hi < 0 || lo < 0) {
      out.clear();
      return out;
    }
    out.push_back(static_cast<uint8_t>((hi << 4) | lo));
  }
  return out;
}

// --- Test-Injector: routet JEDE hinterlegte Frame korrekt weiter ---
void SystaReader::inject_test_frames_() {
  ESP_LOGW(TAG, "##############  Test-Data injected. #############)");
  for (const auto &hex_str : test_data_hex_) {
    // 1) Hex -> Bytes
    std::vector<uint8_t> frame;
    frame.reserve(hex_str.size() / 2);
    for (size_t i = 0; i + 1 < hex_str.size(); i += 2) {
      uint8_t byte =
          (uint8_t)strtoul(hex_str.substr(i, 2).c_str(), nullptr, 16);
      frame.push_back(byte);
    }
    if (frame.size() < 3)
      continue;

    // 2) HEX form + ESP_LOGV dump — fire BEFORE checksum check so test
    //    frames are always visible in the console, even when their target
    //    decoder isn't enabled in the YAML.
    const std::string hex = to_hex_(frame);
    log_frame_hex_(frame, hex);

    // 3) Checksumme prüfen (gleich wie bei echten Frames)
    const uint8_t calc = checksum_twos_complement_(
        std::vector<uint8_t>(frame.begin(), frame.end() - 1));
    const uint8_t got = frame.back();
    if (calc != got) {
      if (log_invalid_)
        ESP_LOGE(TAG, "Test frame checksum invalid (got %02X, expected %02X)",
                 got, calc);
      continue;
    }

    // 4) Testdaten auch an alle Text-Sinks pushen
    publish_hex_all(hex);

    // 5) Gerätespezifisch routen (wie echte Frames)
    const bool skip = restart_filter_(frame);
    if ((frame[0] == 0xFC || frame[0] == 0xFD) && !skip)
      table_.on_frame(frame, sensor_fault_as_nan_);
    std::vector<uint8_t> payload;
    if (frame[0] == 0xFC && !skip) {
      if (frame.size() >= 5)
        payload.assign(frame.begin() + 4, frame.end() - 1);
      route_fc_frame_to_device_(frame, payload, hex);
    } else if (frame.size() == 37 && (frame[0] == 0x0F || frame[0] == 0x11) &&
               frame[1] == 0x22 && frame[2] == 0x04 && frame[3] == 0x00) {
      payload.assign(frame.begin() + 4, frame.end() - 1);
      route_display_frame_to_device_(frame, payload, hex);
    } else if (frame[0] == 0xFD && frame[2] == 0xAA &&
               ((frame.size() == 8 && frame[1] == 0x05) || (frame.size() == 13 && frame[1] == 0x0A))) {
      route_version_frame_(frame);
    }
  }
}

size_t
SystaReader::expect_total_if_known_(const std::vector<uint8_t> &v) const {
  if (v.empty())
    return 0;

  if (v[0] == 0xFC) {
    // need at least 2 bytes to know length
    if (v.size() < 2)
      return 0;
    const uint8_t len = v[1];

    // sanity cap to avoid nonsense blocking
    static constexpr size_t kMaxLen = 64; // tune for your bus
    if (len < 2 || len > kMaxLen) {
      return SIZE_MAX; // force resync
    }
    return size_t(2) + len + 1; // FC, len, payload[len], checksum
  }

  if (v[0] == 0xFD) {
    // FD <len> <data[len]> <checksum>. Longest seen: Aqua block 02 FW 2.15
    // (FD 47, 71 bytes) and Aqua error log (FD 57, 87 bytes); same cap as
    // command frames.
    if (v.size() < 2)
      return 0;
    const uint8_t len = v[1];
    static constexpr size_t kFdMaxLen = 0x80;
    if (len < 1 || len > kFdMaxLen) {
      return SIZE_MAX;
    }
    return size_t(2) + len + 1;
  }

  if (v[0] == 0x0D) {
    // Command to the Compact (from the service box). 0D is a common data
    // byte, so only the known commands with their exact length are accepted
    // (03 read memory, 09 set clock, 14 read / 15 write switch byte,
    // 11 write memory up to a 112-byte time program).
    if (v.size() < 3)
      return 0;
    const uint8_t len = v[1];
    bool ok;
    switch (v[2]) {
      case 0x03: ok = len == 0x04; break;
      case 0x09: ok = len == 0x08; break;
      case 0x14: ok = len == 0x01; break;
      case 0x15: ok = len == 0x06; break;
      case 0x11: ok = len >= 0x08 && len <= 0x77; break;
      default: ok = false; break;
    }
    return ok ? size_t(2) + len + 1 : SIZE_MAX;
  }

  if (v[0] == 0x0A || v[0] == 0x0B || v[0] == 0x0C) {
    // Command frames, the sync byte is the destination address:
    //  0x0A = service box, 0x0B = Aqua, 0x0C = Comfort.
    // All share: <sync> <len> <data[len]> <chk>.
    // 0x0A: on this bus only the 4-byte len=0x01 form is legitimate
    //       (any longer "0A" sequence has historically been mid-stream
    //       noise). Reject anything else to keep the log clean.
    if (v.size() < 2)
      return 0;
    const uint8_t len = v[1];
    if (v[0] == 0x0A && len != 0x01)
      return SIZE_MAX;
    static constexpr size_t kCmdMaxLen = 0x80;
    if (len < 1 || len > kCmdMaxLen)
      return SIZE_MAX;
    return size_t(2) + len + 1;
  }

  if (v[0] == 0x10) {
    // display channel 10 (unit with jumper "HK 2", Comfort 2.2.1): 10 is a common
    // data byte, so only the known display frames are accepted
    // (22 text, 04 operating unit answer, 02 backlight)
    if (v.size() < 2)
      return 0;
    const uint8_t len = v[1];
    if (len != 0x22 && len != 0x04 && len != 0x02)
      return SIZE_MAX;
    return size_t(2) + len + 1;
  }

  if (v[0] == 0x0F || v[0] == 0x11) {
    // 0x11 is the SystaComfort display (11 22 04 00 <32 ASCII> <chk>) plus
    // short 0x11 frames (e.g. 11 04 01 00 ..); same generic shape as 0x0F.
    // Two flavours share the 0x0F sync:
    //   * Standard 32-char display: 0F 22 04 00 <32 ASCII> <chk>  (37 bytes)
    //   * Legacy variants (e.g. 0F 1A 81 28 …): treat as generic
    //     <sync><len><data><chk> and collect the full length. Their
    //     checksum byte is read but ignored downstream.
    if (v.size() < 2)
      return 0;
    const uint8_t len = v[1];
    static constexpr size_t kDispMaxLen = 0x40;
    if (len < 1 || len > kDispMaxLen)
      return SIZE_MAX;
    return size_t(2) + len + 1;
  }

  // not a sync byte
  return SIZE_MAX;
}

} // namespace systa_reader
} // namespace esphome
