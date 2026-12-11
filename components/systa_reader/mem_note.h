#pragma once
// Plain-text values of memory fields (MEM_FIELDS in systa_fields.h) for the
// notes of memory read/write frames. Called through mem_note() in decoder.cpp.

#include <cstdio>
#include <cstring>

#include "systa_fields.h"

namespace esphome {
namespace systa_reader {

// Writes ": name=value, ..." for the fields fully inside [address,
// address + count) of device, names only when data is nullptr (read request).
// Writes "" when no field or more than 6 fields are covered.
inline void mem_note_impl(uint8_t device, uint16_t address, uint8_t count, const uint8_t *data, char *out,
                          size_t out_size) {
  using namespace fields;
  if (out_size == 0)
    return;
  out[0] = '\0';
  MemField hit[6];
  size_t n = 0;
  for (size_t i = 0; i < MEM_FIELD_COUNT; i++) {
    MemField m;
    memcpy_P(&m, &MEM_FIELDS[i], sizeof(MemField));
    if (m.device != device || m.address < address || m.address + m.size > address + count)
      continue;
    if (n == 6)
      return;  // too many fields: the region name is enough
    hit[n++] = m;
  }
  size_t pos = 0;
  for (size_t i = 0; i < n && pos < out_size; i++) {
    const MemField &m = hit[i];
    char label[24];
    strncpy_P(label, m.label, sizeof(label) - 1);
    label[sizeof(label) - 1] = '\0';
    char value[32] = "";
    if (data != nullptr && m.type != STR) {
      Field f{};
      f.offset = 0;
      f.type = m.type;
      const int32_t raw = read_raw(data + (m.address - address), f);
      if ((m.flags & F_ENUM) && enum_text(ENUMS, m.enum_id, (uint16_t) raw, value, sizeof(value))) {
        // text from the enum table
      } else if (m.flags & F_DAYS) {
        int y = 2000;
        int32_t d = raw;
        auto leap = [](int yy) { return yy % 4 == 0 && (yy % 100 != 0 || yy % 400 == 0); };
        while (d >= (leap(y) ? 366 : 365))
          d -= leap(y++) ? 366 : 365;
        int md[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (leap(y))
          md[1] = 29;
        int mo = 0;
        while (mo < 11 && d >= md[mo])
          d -= md[mo++];
        snprintf(value, sizeof(value), "%02d.%02d.%04d", (int) d + 1, mo + 1, y);
      } else if (m.scale < 0.99f) {
        snprintf(value, sizeof(value), "%.1f", raw * m.scale);
      } else {
        snprintf(value, sizeof(value), "%ld", (long) raw);
      }
    }
    const int w = snprintf(out + pos, out_size - pos, "%s%s%s%s", i == 0 ? ": " : ", ", label,
                           value[0] ? "=" : "", value);
    if (w < 0)
      break;
    pos += (size_t) w;
  }
}

}  // namespace systa_reader
}  // namespace esphome
