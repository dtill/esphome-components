#include "decoder.h"

#include <cmath>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "systa_fields.h"  // the tables; included in this file only
#include "mem_note.h"
#include "frame_note.h"

namespace esphome {
namespace systa_reader {

using namespace fields;

static const char *const TAG = "systa_reader.table";

static bool find_field(uint8_t id, uint8_t *frame, uint8_t *index) {
  for (size_t t = 0; t < FRAME_COUNT; t++) {
    FrameDef d;
    memcpy_P(&d, &FRAMES[t], sizeof(FrameDef));
    for (uint8_t i = 0; i < d.count; i++) {
      if (load_field(d.fields, i).id == id) {
        *frame = t;
        *index = i;
        return true;
      }
    }
  }
  return false;
}

// Sensor fault values (open or shorted input):
//   signed:   raw <= -257 (FExx and below, e.g. FED4 = -30.0, FED8 = -29.6)
//             or >= 0x7F00 (3251.2 °C)
//   unsigned: raw >= 0xFE00
static bool temp_fault(const Field &f, int32_t raw) {
  if (f.type == S16)
    return raw <= -257 || raw >= 0x7F00;
  return raw >= 0xFE00;
}

static bool due(uint32_t now, uint32_t last_ms) { return now - last_ms >= TableDecoder::REPUBLISH_MS; }

void TableDecoder::add_(uint8_t field, uint8_t kind, void *target, uint8_t bit) {
  Binding b{target, 0, 0, 0, 0, kind, false, bit};
  if (!find_field(field, &b.frame, &b.index)) {
    ESP_LOGE(TAG, "field %u not in any table", field);
    return;
  }
  bindings_.push_back(b);
}

void TableDecoder::add_group_sensor(uint8_t group, text_sensor::TextSensor *s) {
  if (group >= GROUP_COUNT)
    return;
  ClockGroup g;
  memcpy_P(&g, &GROUPS[group], sizeof(ClockGroup));
  Binding b{s, 0, 0, 0, group, GROUP, false, 0};
  uint8_t index;
  if (!find_field(g.members[0], &b.frame, &index)) {
    ESP_LOGE(TAG, "group %u not in any table", group);
    return;
  }
  bindings_.push_back(b);
}

static int32_t read_field(const std::vector<uint8_t> &frame, const Field &f, bool binary_clock) {
  if (f.type == BCD8 && binary_clock)
    return frame[f.offset];
  return read_raw(frame.data(), f);
}

// Clock group as text, false if a member is missing in this frame.
static bool format_group(const std::vector<uint8_t> &frame, const FrameDef &d, const ClockGroup &g,
                         bool binary_clock, char *text, size_t len) {
  unsigned v[6] = {0, 0, 0, 0, 0, 0};
  for (uint8_t m = 0; m < g.count; m++) {
    bool ok = false;
    for (uint8_t i = 0; i < d.count; i++) {
      Field f = load_field(d.fields, i);
      if (f.id == g.members[m] && frame.size() >= f.min_total) {
        v[m] = (unsigned) read_field(frame, f, binary_clock);
        ok = true;
        break;
      }
    }
    if (!ok)
      return false;
  }
  if (g.style == 1) {  // v[0] = days since 2000-01-01, v[1] = minutes since midnight
    unsigned d = v[0];
    int y = 2000;
    auto leap = [](int yy) { return yy % 4 == 0 && (yy % 100 != 0 || yy % 400 == 0); };
    while (d >= (unsigned) (leap(y) ? 366 : 365))
      d -= leap(y++) ? 366 : 365;
    int md[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (leap(y))
      md[1] = 29;
    int mo = 0;
    while (mo < 11 && d >= (unsigned) md[mo])
      d -= md[mo++];
    snprintf(text, len, "%02u.%02u %02u:%02u", d + 1, (unsigned) mo + 1, v[1] / 60 % 100, v[1] % 60);
    return true;
  }
  char fmt[32];
  strncpy_P(fmt, g.format, sizeof(fmt) - 1);
  fmt[sizeof(fmt) - 1] = '\0';
  snprintf(text, len, fmt, v[0], v[1], v[2], v[3], v[4], v[5]);
  return true;
}

#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_INFO
// One INFO line per frame with every field of the table, e.g.
// "AQUA block01: tsa=46.2 tse=47.5 ... clock=06.12 22:47"
static void log_frame(const std::vector<uint8_t> &frame, const FrameDef &d, bool binary_clock) {
  char line[512];
  size_t n = 0;
  auto room = [&]() { return n < sizeof(line) ? sizeof(line) - n : 0; };
  auto advance = [&](int r) { n = r > 0 ? std::min(n + (size_t) r, sizeof(line) - 1) : n; };
  char label[24];
  for (uint8_t i = 0; i < d.count; i++) {
    Field f = load_field(d.fields, i);
    if ((f.flags & F_CLOCK) || frame.size() < f.min_total)
      continue;
    strncpy_P(label, f.label, sizeof(label) - 1);
    label[sizeof(label) - 1] = '\0';
    const int32_t raw = read_field(frame, f, binary_clock);
    if (f.flags & F_HEX)
      advance(snprintf(line + n, room(), " %s=%0*lX", label, (int) field_size(f.type) * 2, (unsigned long) raw));
    else if (f.scale == 1.0f)
      advance(snprintf(line + n, room(), " %s=%ld", label, (long) raw));
    else
      advance(snprintf(line + n, room(), " %s=%.1f", label, raw * f.scale));
  }
  for (size_t gi = 0; gi < GROUP_COUNT; gi++) {
    ClockGroup g;
    memcpy_P(&g, &GROUPS[gi], sizeof(ClockGroup));
    char text[40];
    if (!format_group(frame, d, g, binary_clock, text, sizeof(text)))
      continue;
    strncpy_P(label, g.label, sizeof(label) - 1);
    label[sizeof(label) - 1] = '\0';
    advance(snprintf(line + n, room(), " %s=%s", label, text));
  }
  line[n] = '\0';
  char title[24];
  strncpy_P(title, d.title, sizeof(title) - 1);
  title[sizeof(title) - 1] = '\0';
  ESP_LOGI(TAG, "%s:%s", title, line);
}
#endif

void TableDecoder::on_frame(const std::vector<uint8_t> &frame, bool fault_as_nan) {
  if (frame.size() < 5)
    return;
  if (frame[2] == 0x24)
    aqua_ii_seen_ = true;
  int frame_idx = -1;
  FrameDef d;
  for (size_t t = 0; t < FRAME_COUNT; t++) {
    memcpy_P(&d, &FRAMES[t], sizeof(FrameDef));
    if (frame[0] == d.sync && frame[2] == d.source && frame[3] == d.block) {
      frame_idx = (int) t;
      break;
    }
  }
  if (frame_idx < 0)
    return;
  const bool binary_clock = aqua_ii_seen_ && frame[2] == 0x0B;
  auto read = [&](const Field &f) -> int32_t { return read_field(frame, f, binary_clock); };
  const uint32_t now = millis();
  bool published = false;

  for (auto &b : bindings_) {
    if (b.kind > GROUP || b.frame != frame_idx)
      continue;

    if (b.kind == GROUP) {
      ClockGroup g;
      memcpy_P(&g, &GROUPS[b.index], sizeof(ClockGroup));
      char text[40];
      if (!format_group(frame, d, g, binary_clock, text, sizeof(text)))
        continue;
      auto *ts = static_cast<text_sensor::TextSensor *>(b.target);
      if (ts->has_state() && ts->state == text && !due(now, b.last_ms))
        continue;
      b.last_ms = now;
      ts->publish_state(text);
      published = true;
      continue;
    }

    Field f = load_field(d.fields, b.index);
    if (frame.size() < f.min_total)
      continue;
    int32_t raw = read(f);
    if (b.kind == BIT)
      raw = (raw >> b.bit) & 1;
    if (b.has_last && raw == b.last && !due(now, b.last_ms))
      continue;
    b.last = raw;
    b.has_last = true;
    b.last_ms = now;
    published = true;

    if (b.kind == BIT) {
      static_cast<binary_sensor::BinarySensor *>(b.target)->publish_state(raw != 0);
      continue;
    }

    if (b.kind == TEXT) {
      char text[64];
      if (enum_text(ENUMS, f.enum_id, (uint16_t) raw, text, sizeof(text), german_)) {
      } else if (f.flags & F_HEX) {
        snprintf(text, sizeof(text), "0x%0*lX", (int) field_size(f.type) * 2, (unsigned long) raw);
      } else {
        snprintf(text, sizeof(text), german_ ? "Unbekannt (%d)" : "Unknown (%d)", (int) raw);
      }
      static_cast<text_sensor::TextSensor *>(b.target)->publish_state(text);
      continue;
    }

    auto *s = static_cast<sensor::Sensor *>(b.target);
    float value = raw * f.scale;
    if ((f.flags & F_TEMP) && temp_fault(f, raw)) {
#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_VERBOSE
      ESP_LOGW(TAG, "%s = %.1f °C (raw %04X): sensor missing or defective?", LOG_STR_ARG(s->get_log_name()), value,
               (unsigned) (raw & 0xFFFF));
#endif
      if (fault_as_nan)
        value = NAN;
    }
    s->publish_state(value);
  }

#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_INFO
  // INFO line together with the sensor updates of this frame, and at least
  // every REPUBLISH_MS (also for frames without any sensor declared)
  static uint32_t last_log_ms[FRAME_COUNT];
  static bool logged[FRAME_COUNT];
  if (published || !logged[frame_idx] || due(now, last_log_ms[frame_idx])) {
    log_frame(frame, d, binary_clock);
    last_log_ms[frame_idx] = now;
    logged[frame_idx] = true;
  }
#endif
}

void TableDecoder::on_version(uint8_t address, uint8_t major, uint8_t minor, uint8_t patch) {
  if (address == 0x24)
    aqua_ii_seen_ = true;
  char text[16];
  snprintf(text, sizeof(text), "%u.%u.%u", major, minor, patch);
  const uint32_t now = millis();
  for (auto &b : bindings_) {
    if (b.kind != FW_VERSION || b.frame != address)
      continue;
    auto *ts = static_cast<text_sensor::TextSensor *>(b.target);
    const bool changed = !ts->has_state() || ts->state != text;
    if (!changed && !due(now, b.last_ms))
      continue;
    if (changed)
      ESP_LOGI(TAG, "Firmware %02X: %s", address, text);
    b.last_ms = now;
    ts->publish_state(text);
  }
}

// Display text is ISO-8859-1; converted to UTF-8, control characters
// (custom LCD glyphs) become '.'. 0xA7 (Latin-1 section sign) is the menu
// arrow at the end of entries with a submenu and becomes U+21CA (double arrow
// down, like the Enter key). The sensor gets both lines as one string
// (as before); a change is logged at INFO as two lines like on the display.
// The Comfort blinks the colon of its clock ("23:05" / "23 05"); line 1 is
// normalized to the colon so the blinking is not a change.
static void latin1_to_utf8(const uint8_t *data, size_t len, std::string &out) {
  for (size_t i = 0; i < len; i++) {
    const uint8_t c = data[i];
    if (c >= 0x20 && c < 0x7F) {
      out += char(c);
    } else if (c == 0xA7) {
      out += "\xE2\x87\x8A";
    } else if (c >= 0xA0) {
      out += char(0xC0 | (c >> 6));
      out += char(0x80 | (c & 0x3F));
    } else {
      out += '.';
    }
  }
}

void TableDecoder::on_room_temp(uint8_t channel, int16_t raw) {
  const uint32_t now = millis();
  for (auto &b : bindings_) {
    if (b.kind != ROOM_TEMP || b.frame != channel)
      continue;
    const bool changed = !b.has_last || raw != b.last;
    if (!(changed && (!b.has_last || now - b.last_ms >= ROOM_TEMP_MIN_INTERVAL_MS)) && !due(now, b.last_ms))
      continue;
    b.last = raw;
    b.has_last = true;
    b.last_ms = now;
    static_cast<sensor::Sensor *>(b.target)->publish_state(raw * 0.1f);
  }
}

void TableDecoder::on_display(uint8_t channel, const uint8_t *data, size_t len) {
  const size_t half = len / 2;
  std::string line1, line2;
  latin1_to_utf8(data, half, line1);
  latin1_to_utf8(data + half, len - half, line2);
  for (size_t i = 2; i + 2 < line1.size(); i++) {
    if (line1[i] == ' ' && isdigit((unsigned char) line1[i - 2]) && isdigit((unsigned char) line1[i - 1]) &&
        isdigit((unsigned char) line1[i + 1]) && isdigit((unsigned char) line1[i + 2])) {
      line1[i] = ':';
      break;
    }
  }
  const std::string text = line1 + line2;

  const uint32_t now = millis();
  const int ch = display_index(channel);
  std::string &logged = display_logged_[ch];
  std::string &pending = display_pending_[ch];
  if (text != pending) {
    pending = text;
    display_pending_ms_[ch] = now;
  }
  if (text != logged && now - display_pending_ms_[ch] >= DISPLAY_LOG_STABLE_MS) {
    logged = text;
    auto trimmed = [](std::string l) {
      while (!l.empty() && l.back() == ' ')
        l.pop_back();
      return l;
    };
    ESP_LOGI(TAG, "Display %02X: %s", channel, trimmed(line1).c_str());
    ESP_LOGI(TAG, "Display %02X: %s", channel, trimmed(line2).c_str());
  }

  for (auto &b : bindings_) {
    if (b.kind != DISPLAY_TEXT || b.frame != channel)
      continue;
    auto *ts = static_cast<text_sensor::TextSensor *>(b.target);
    if (ts->has_state() && ts->state == text) {
      if (due(now, b.last_ms)) {
        b.last_ms = now;
        ts->publish_state(text);
      }
      continue;
    }
    // A throttled change is not stored, so the then current text is published
    // once the interval has passed.
    if (b.has_last && now - (uint32_t) b.last < DISPLAY_MIN_INTERVAL_MS) {
      ESP_LOGV(TAG, "Display change suppressed (interval): \"%s\"", text.c_str());
      if (ts->has_state() && due(now, b.last_ms)) {
        b.last_ms = now;
        ts->publish_state(ts->state);
      }
      continue;
    }
    b.last = (int32_t) now;
    b.has_last = true;
    b.last_ms = now;
    ts->publish_state(text);
  }
}

// Declared in frame_note.h; here because only this file includes the tables.
void mem_note(uint8_t device, uint16_t address, uint8_t count, const uint8_t *data, char *out, size_t out_size) {
  mem_note_impl(device, address, count, data, out, out_size);
}

}  // namespace systa_reader
}  // namespace esphome
