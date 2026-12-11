#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome {
namespace systa_reader {

// Short plain-text interpretation of a raw frame for the VERBOSE hex line,
// e.g. "FW 2.15.0" or "set clock 11.12.2026, 16:11". Writes "" when nothing
// is known. Long frames (block writes, memory data) get only their header,
// never the content. Layouts follow the .ksy.
// The text never contains three hex-looking byte pairs in a row, so log
// scrapers that collect hex runs do not pick it up as a frame.
void frame_note(const uint8_t *f, size_t n, char *out, size_t out_size);

// Field names and values of a memory range of device (": operating_mode=Heat"),
// "" if no field or more than 6 fields are covered; data nullptr = names only.
// Defined in decoder.cpp, which holds the generated tables.
void mem_note(uint8_t device, uint16_t address, uint8_t count, const uint8_t *data, char *out,
              size_t out_size);

}  // namespace systa_reader
}  // namespace esphome
