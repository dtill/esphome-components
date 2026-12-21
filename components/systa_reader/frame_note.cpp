#include "frame_note.h"

#include <cstdio>
#include <cstring>

namespace esphome {
namespace systa_reader {

static uint16_t u16(const uint8_t *p) { return (uint16_t(p[0]) << 8) | p[1]; }
static int16_t s16(const uint8_t *p) { return (int16_t) u16(p); }

static bool is_marker(const uint8_t *p, const char *m) { return memcmp(p, m, 3) == 0; }

// "11.12.2026, 16:11" from days since 2000-01-01 and minutes since midnight
static void fmt_days_minutes(char *out, size_t n, uint16_t days, uint16_t mins) {
  int yy = 2000;
  auto leap = [](int y) { return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0); };
  while (days >= (leap(yy) ? 366 : 365)) {
    days -= leap(yy) ? 366 : 365;
    yy++;
  }
  int md[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (leap(yy))
    md[1] = 29;
  int mo = 0;
  while (mo < 11 && days >= md[mo])
    days -= md[mo++];
  snprintf(out, n, "%02u.%02u.%04d, %02u:%02u", unsigned(days + 1), unsigned(mo + 1), yy,
           unsigned(mins / 60), unsigned(mins % 60));
}

static const char *compact_region(uint16_t a) {
  switch (a) {
    case 0x0001: return " heating circuit";
    case 0x001C: return " limits";
    case 0x0024: return " heating program 1";
    case 0x0094: return " heating program 2";
    case 0x0104: return " heating program 3";
    case 0x0180: return " hot water";
    case 0x0185: return " hot water program";
    case 0x01F5: return " maintenance";
    default: return "";
  }
}

// "memory 0x0001, 1 byte: operating_mode=Heat", or with the region name when
// the fields are not listed
static void compact_mem(char *out, size_t o, const char *verb, uint16_t a, uint8_t count, const uint8_t *data) {
  char fields[144];
  mem_note(0x0D, a, count, data, fields, sizeof(fields));
  snprintf(out, o, "%smemory 0x%04X%s, %u byte%s%s", verb, a, fields[0] ? "" : compact_region(a), count,
           count == 1 ? "" : "s", fields);
}

static void compact_switches(char *out, size_t n, uint8_t sw) {
  snprintf(out, n, "0x%02X%s%s%s%s", sw, (sw & 0x01) ? " DHW-like-HC" : "",
           (sw & 0x04) ? " optimisation" : "", (sw & 0x10) ? " summer/winter-auto" : "",
           (sw & 0x40) ? " by-controller" : "");
}

static const char *comfort_region(uint16_t a) {
  switch (a) {
    case 0x0002: return " heating circuit 1";
    case 0x001D: return " heating circuit 1 limits";
    case 0x002C: return " HC1 program 1";
    case 0x009C: return " HC1 program 2";
    case 0x010C: return " HC1 program 3";
    case 0x0188: return " heating circuit 2";
    case 0x01A3: return " heating circuit 2 limits";
    case 0x01B2: return " HC2 program 1";
    case 0x0222: return " HC2 program 2";
    case 0x0292: return " HC2 program 3";
    case 0x030E: return " hot water";
    case 0x0317: return " hot water program 1";
    case 0x0387: return " hot water program 2";
    case 0x03F7: return " boiler/circulation";
    case 0x0406: return " circulation program 1";
    case 0x0476: return " circulation program 2";
    case 0x04E6: return " maintenance";
    case 0x0503: return " short circuit TR";
    case 0x0508: return " storage";
    default: return "";
  }
}

static void comfort_mem(char *out, size_t o, const char *verb, uint16_t a, uint8_t count, const uint8_t *data) {
  char fields[144];
  mem_note(0x0C, a, count, data, fields, sizeof(fields));
  snprintf(out, o, "%smemory 0x%04X%s, %u byte%s%s", verb, a, fields[0] ? "" : comfort_region(a), count,
           count == 1 ? "" : "s", fields);
}

static void comfort_switches(char *out, size_t n, uint8_t s1, uint8_t s2) {
  snprintf(out, n, "0x%02X 0x%02X%s%s%s%s%s%s%s%s%s", s1, s2, (s1 & 0x01) ? " DHW1-like-HC" : "",
           (s1 & 0x02) ? " DHW2-like-HC" : "", (s1 & 0x04) ? " circ1-like-DHW" : "",
           (s1 & 0x08) ? " circ2-like-DHW" : "", (s1 & 0x40) ? " DHW-priority-HC1" : "",
           (s2 & 0x01) ? " DHW-priority-HC2" : "", (s2 & 0x04) ? " optimisation-HC1" : "",
           (s2 & 0x08) ? " optimisation-HC2" : "", (s2 & 0x20) ? " summer/winter-auto" : "");
}

// FD: firmware announcement or response
static void note_fd(const uint8_t *f, size_t n, char *out, size_t o) {
  if (f[2] == 0xAA) {
    if (n == 8 && f[1] == 0x05) {
      snprintf(out, o, "FW %u.%u.%u", f[4], f[5], f[6]);
    } else if (n == 13 && f[1] == 0x0A) {
      const char *t = f[5] == 0x08 ? ", Comfort II" : f[5] == 0x0D ? ", Compact II" : "";
      snprintf(out, o, "FW %u.%u.%u%s", f[6], f[7], f[8], t);
    } else if (n == 5 && f[1] == 0x02) {
      snprintf(out, o, "send slot, no version");
    }
    return;
  }
  if (f[2] == 0x0C && n >= 6) {  // Comfort
    if (f[3] == 0x03 && n >= 9) {
      const bool full = n >= size_t(8) + f[6];
      comfort_mem(out, o, "", u16(f + 4), f[6], full ? f + 7 : nullptr);
    } else if (f[3] == 0x14 && n >= 7) {
      char sw[160];
      comfort_switches(sw, sizeof(sw), f[4], f[5]);
      snprintf(out, o, "switches %s", sw);
    }
    return;
  }
  if (f[2] == 0x0D && n >= 6) {  // Compact
    if (f[3] == 0x03 && n >= 9) {
      const bool full = n >= size_t(8) + f[6];  // FD len 0D 03 addr addr count data chk
      compact_mem(out, o, "", u16(f + 4), f[6], full ? f + 7 : nullptr);
    } else if (f[3] == 0x14) {
      char sw[64];
      compact_switches(sw, sizeof(sw), f[4]);
      snprintf(out, o, "switches %s", sw);
    }
    return;
  }
  if (f[2] == 0x0B && n >= 5 && f[3] == 0x02)
    snprintf(out, o, "Aqua block 02");
  else if (f[2] == 0x11)
    snprintf(out, o, "Aqua error log");
}

// 0B: command to the Aqua
static void note_aqua(const uint8_t *f, size_t n, char *out, size_t o) {
  const uint8_t id = f[2];
  const uint8_t *p = f + 3;
  const size_t pl = n - 4;  // payload after the id, without checksum
  switch (id) {
    case 0x02: snprintf(out, o, "read block 02"); return;
    case 0x12:
      if (pl == 1)
        snprintf(out, o, "read error log %u", p[0]);
      return;
    case 0x09:
      if (pl == 8 && is_marker(p, "UHR"))  // BCD: hh mm DD MM YY
        snprintf(out, o, "set clock %02X.%02X.20%02X, %02X:%02X", p[5], p[6], p[7], p[3], p[4]);
      return;
    case 0x08:
      if (pl == 4 && is_marker(p + 1, "CAL"))
        snprintf(out, o, "set contrast %u", p[0]);
      return;
    case 0x11: snprintf(out, o, "write block 02"); return;
    case 0x52: snprintf(out, o, "reset to bootloader"); return;
    case 0x10:
      if (pl == 10)  // BCD clock, then TWO, TW set, TP set (flow set on Compact II)
        snprintf(out, o, "controller data %02X.%02X., %02X:%02X, TWO %.1f, TW set %.1f, TP/TV set %.1f",
                 p[2], p[3], p[0], p[1], s16(p + 4) / 10.0f, s16(p + 6) / 10.0f, s16(p + 8) / 10.0f);
      else
        snprintf(out, o, "controller data, long form");
      return;
    case 0x13: snprintf(out, o, "controller query"); return;
  }
}

// 0D: command to the Compact
static void note_compact(const uint8_t *f, size_t n, char *out, size_t o) {
  const uint8_t id = f[2];
  const uint8_t *p = f + 3;
  const size_t pl = n - 4;
  switch (id) {
    case 0x03:
      if (pl == 3)
        compact_mem(out, o, "read ", u16(p), p[2], nullptr);
      return;
    case 0x11:
      if (pl >= 6 && is_marker(p, "SET"))
        compact_mem(out, o, "write ", u16(p + 3), p[5], pl >= size_t(6) + p[5] ? p + 6 : nullptr);
      return;
    case 0x14: snprintf(out, o, "read switches"); return;
    case 0x15:
      if (pl == 5 && is_marker(p, "SET")) {
        char sw[64];
        compact_switches(sw, sizeof(sw), p[3]);
        snprintf(out, o, "write switches %s", sw);
      }
      return;
    case 0x09:
      if (pl == 7 && is_marker(p, "UHR")) {
        char t[32];
        fmt_days_minutes(t, sizeof(t), u16(p + 5), u16(p + 3));
        snprintf(out, o, "set clock %s", t);
      }
      return;
  }
}

// 0C: command to the Comfort (same command ids as the Compact)
static void note_comfort(const uint8_t *f, size_t n, char *out, size_t o) {
  const uint8_t id = f[2];
  const uint8_t *p = f + 3;
  const size_t pl = n - 4;
  switch (id) {
    case 0x03:
      if (pl == 3)
        comfort_mem(out, o, "read ", u16(p), p[2], nullptr);
      return;
    case 0x11:
      if (pl >= 6 && is_marker(p, "SET"))
        comfort_mem(out, o, "write ", u16(p + 3), p[5], pl >= size_t(6) + p[5] ? p + 6 : nullptr);
      return;
    case 0x14: snprintf(out, o, "read switches"); return;
    case 0x15:
      if (pl == 5 && is_marker(p, "SET")) {
        char sw[160];
        comfort_switches(sw, sizeof(sw), p[3], p[4]);
        snprintf(out, o, "write switches %s", sw);
      }
      return;
    case 0x09:  // "UHR" + minutes since midnight + days since 2000 (as Compact)
      if (pl == 7 && is_marker(p, "UHR")) {
        char t[32];
        fmt_days_minutes(t, sizeof(t), u16(p + 5), u16(p + 3));
        snprintf(out, o, "set clock %s", t);
      }
      return;
  }
}

// 14: command to the Expresso II
static void note_expresso(const uint8_t *f, size_t n, char *out, size_t o) {
  const uint8_t *p = f + 3;
  const size_t pl = n - 4;
  if (f[2] == 0x02 && pl == 3) {
    snprintf(out, o, "read parameters 0x%04X, %u bytes", u16(p), p[2]);
  } else if (f[2] == 0x10 && pl >= 6) {
    char t[32];
    fmt_days_minutes(t, sizeof(t), u16(p + 2), u16(p));
    snprintf(out, o, "controller data %s, TW set %.1f", t, s16(p + 4) / 10.0f);
  } else if (f[2] == 0x13) {
    snprintf(out, o, "controller query");
  }
}

// 0A: service box command or acknowledgement
static void note_box(const uint8_t *f, size_t n, char *out, size_t o) {
  if (n != 4)  // on the bus only the short form "0A 01 <cmd> <chk>"
    return;
  const char *t = nullptr;
  switch (f[2]) {
    case 0x09: t = "connection test"; break;
    case 0x14: t = "monitoring on"; break;
    case 0x15: t = "monitoring off"; break;
    case 0x16: t = "get version"; break;
    case 0x1C: t = "bus read"; break;
    case 0x1D: t = "bus write"; break;
  }
  if (t != nullptr)
    snprintf(out, o, "%s", t);
}

void frame_note(const uint8_t *f, size_t n, char *out, size_t out_size) {
  if (out_size == 0)
    return;
  out[0] = '\0';
  if (f == nullptr || n < 4)
    return;
  if (f[0] == 0xFC || (f[0] >= 0x0F && f[0] <= 0x11))
    return;  // status and display frames are decoded elsewhere
  char buf[200];
  buf[0] = '\0';
  switch (f[0]) {
    case 0xFD: note_fd(f, n, buf, sizeof(buf)); break;
    case 0x0A: note_box(f, n, buf, sizeof(buf)); break;
    case 0x0B: note_aqua(f, n, buf, sizeof(buf)); break;
    case 0x0C: note_comfort(f, n, buf, sizeof(buf)); break;
    case 0x0D: note_compact(f, n, buf, sizeof(buf)); break;
    case 0x14: note_expresso(f, n, buf, sizeof(buf)); break;
  }
  if (buf[0] == '\0')
    return;
  snprintf(out, out_size, " (%s)", buf);
}

}  // namespace systa_reader
}  // namespace esphome
