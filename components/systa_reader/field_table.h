#pragma once
// Layout of the generated field tables (systa_fields.h) and the functions to
// read them. Hand-written; the tables themselves come from the .ksy specs.
//
// Tables live in flash (PROGMEM) on the ESP8266 and are copied field by field
// with memcpy_P. The same header compiles on a host for the table tests.

#include <cstddef>
#include <cstdint>
#include <cstring>

#ifdef ESP8266  // set by the Arduino core build flags
#include <pgmspace.h>
#else
#ifndef PROGMEM
#define PROGMEM
#endif
#define memcpy_P memcpy
#define strncpy_P strncpy
#endif

namespace esphome {
namespace systa_reader {
namespace fields {

enum FieldType : uint8_t { U8, S8, U16, S16, U32, S32, BCD8, STR };

enum FieldFlag : uint8_t {
  F_LE = 0x01,     // little endian (Aqua II); default big endian
  F_TEMP = 0x02,   // temperature: sensor fault check applies
  F_ENUM = 0x04,   // value has a text table (enum_id)
  F_CLOCK = 0x08,  // member of a clock group
  F_ASSUMED = 0x10,  // meaning or scale not confirmed
  F_HEX = 0x20,      // code shown as hex (log line, text of unknown values)
  F_DAYS = 0x40,     // days since 2000-01-01 (memory fields)
};

static constexpr uint8_t NO_ENUM = 0xFF;

struct Field {
  uint8_t id;         // FieldId
  uint8_t offset;     // byte offset from the sync byte
  uint8_t min_total;  // present if frame size (incl. checksum) >= min_total
  uint8_t type;       // FieldType
  uint8_t flags;      // FieldFlag bits
  uint8_t enum_id;    // index into ENUMS, NO_ENUM = none
  float scale;        // value = raw * scale
  const char *label;  // field name for the INFO log line (PROGMEM)
};

struct FrameDef {
  uint8_t sync;    // FC or FD
  uint8_t source;  // device address (frame byte 2)
  uint8_t block;   // block number (frame byte 3)
  uint8_t count;
  const Field *fields;
  const char *title;  // INFO log line prefix, e.g. "AQUA block01" (PROGMEM)
};

struct EnumText {
  uint16_t value;
  const char *text;     // PROGMEM string, English
  const char *text_de;  // PROGMEM string, German (same pointer if equal)
};

struct EnumDef {
  uint8_t count;
  const EnumText *items;
};

// Field at a fixed memory address of a device (Compact memory map), used for
// the plain-text notes of memory read/write frames in the VERBOSE log.
struct MemField {
  uint8_t device;     // bus address (0D Compact)
  uint16_t address;   // memory address
  uint8_t type;       // FieldType, STR = text (value not shown)
  uint8_t size;       // bytes
  uint8_t flags;      // FieldFlag bits (F_ENUM, F_DAYS)
  uint8_t enum_id;    // index into ENUMS, NO_ENUM = none
  float scale;        // value = raw * scale
  const char *label;  // .ksy field id (PROGMEM)
  const char *unit;   // unit (PROGMEM), nullptr = none
};

struct ClockGroup {
  uint8_t id;          // GroupId
  uint8_t count;       // number of members
  uint8_t members[6];  // FieldIds in output order
  const char *format;  // printf format, one %02u per member (PROGMEM)
  const char *label;   // name for the INFO log line (PROGMEM)
  uint8_t style;       // 0 = printf format, 1 = days since 2000 + minutes -> "DD.MM hh:mm"
};

inline Field load_field(const Field *table, size_t i) {
  Field f;
  memcpy_P(&f, &table[i], sizeof(Field));
  return f;
}

inline size_t field_size(uint8_t type) {
  switch (type) {
    case U16:
    case S16:
      return 2;
    case U32:
    case S32:
      return 4;
    default:
      return 1;
  }
}

// Raw value of a field (before scaling). Caller checks f.min_total first.
inline int32_t read_raw(const uint8_t *frame, const Field &f) {
  const uint8_t *p = frame + f.offset;
  const size_t n = field_size(f.type);
  uint32_t u = 0;
  for (size_t i = 0; i < n; i++) {
    const size_t k = (f.flags & F_LE) ? n - 1 - i : i;
    u = (u << 8) | p[k];
  }
  switch (f.type) {
    case S8:
      return (int8_t) u;
    case S16:
      return (int16_t) u;
    case S32:
      return (int32_t) u;
    case BCD8:
      return (u >> 4) * 10 + (u & 0x0F);
    default:
      return (int32_t) u;
  }
}

// Text for an enum value; false if the table has no entry for it.
inline bool enum_text(const EnumDef *enums, uint8_t enum_id, uint16_t value, char *buf, size_t len,
                      bool german = false) {
  if (enum_id == NO_ENUM || len == 0)
    return false;
  EnumDef d;
  memcpy_P(&d, &enums[enum_id], sizeof(EnumDef));
  for (uint8_t i = 0; i < d.count; i++) {
    EnumText t;
    memcpy_P(&t, &d.items[i], sizeof(EnumText));
    if (t.value == value) {
      strncpy_P(buf, german ? t.text_de : t.text, len - 1);
      buf[len - 1] = '\0';
      return true;
    }
  }
  return false;
}

}  // namespace fields
}  // namespace systa_reader
}  // namespace esphome
