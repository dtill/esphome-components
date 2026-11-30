#include "aqua.h"
#include "esphome/core/log.h"

namespace esphome {
namespace systa_reader {

static const char *const TAG_AQUA = "systa_reader.aqua";

const char* AquaDecoder::status_text(uint8_t raw) {
  switch (raw) {
    case 0:  return "Kein Fehler";
    case 1:  return "Durchfluss im Solarkreis blockiert oder Pumpe defekt";
    case 2:  return "Luft in der Anlage";
    case 3:  return "Kein Volumenstrom im Frostschutz";
    case 4:  return "Vorlauf-/Rücklauf Kollektor vertauscht";
    case 5:  return "Rückschlagklappe undicht";
    case 6:  return "Falsche Uhrzeit";
    case 7:  return "Druckabfall in der Anlage";
    case 8:  return "Volumenstrom zu hoch";
    case 9:  return "Hydraulischer Anschluss fehlerhaft";
    case 10: return "Anlage nicht frostsicher";
    case 11: return "Keine permanente Spannungsversorgung";
    case 12: return "Speicherfühler/ULV/Wärmetauscher Problem";
    case 13: return "Volumenstrom zu niedrig";
    case 14: return "Speicher unterkühlt";
    case 22: return "Fühler TSA defekt";
    case 23: return "Fühler TSE defekt";
    case 24: return "Fühler TWU defekt";
    case 26: return "Fühler TW2 defekt";
    case 34: return "Speicher überhitzt";
    case 35: return "Speicher 2 überhitzt";
    case 50: return "Frostgefahr";
    default: return nullptr;
  }
}

void AquaDecoder::on_fc_frame(const std::vector<uint8_t>& frame,
                              const std::vector<uint8_t>& payload,
                              const std::string &hex) {
  // Nur AQUA Frames: FC .. 0B 01 ..
  if (frame.size()<6 || frame[0]!=0xFC || frame[2]!=0x0B || frame[3]!=0x01) return;

  // Aqua sendet je nach Firmware FC 16 (25 Byte), FC 1F (34), FC 23 (38) oder
  // FC 24 (39) mit gleichem Aufbau; kurze Frames enthalten nur die vorderen
  // Register. Das letzte Datenbyte liegt bei frame.size() - 2, danach folgt die
  // Checksumme. Veröffentlicht wird nur, was der Frame enthält:
  //   [4..15]  Temperaturen, Pumpe, Status Solar (VAR1), Störcode   (Pflicht)
  //   [16]     STAT
  //   [18..21] Zeitstempel
  //   [24..31] Erträge (SOL, TAG, GES)
  const int last_data = (int) frame.size() - 2;
  if (last_data < 15) {
    ESP_LOGW(TAG_AQUA, "Frame too short: len=%u, need at least 14", frame[1]);
    return;
  }
  const bool has_stat = last_data >= 16;
  const bool has_time = last_data >= 21;
  const bool has_yield = last_data >= 31;

  // HEX auch in AQUA-only sink
  r_.publish_hex_aqua(hex);
  ESP_LOGV(TAG_AQUA, "AQUA len=%u, frame.size()=%u, payload.size()=%u",
         frame[1], (unsigned)frame.size(), (unsigned)payload.size());

  auto u8 = [&](int i){ return (uint8_t)frame[i]; };
  auto u16 = [&](int i){ return read_u16_be(frame, i); };
  auto s16 = [&](int i){ return (int16_t)read_u16_be(frame, i); };
  auto u32 = [&](int i){ return read_u32_be(frame, i); };

  float tsa    = r_.temp_s16(TAG_AQUA, "AQUA TSA (Kollektor)", s16(4));
  float tse    = r_.temp_u16(TAG_AQUA, "AQUA TSE (Eintritt)", u16(6));
  float twu    = r_.temp_u16(TAG_AQUA, "AQUA TWU (unten)", u16(8));
  float tw2    = r_.temp_u16(TAG_AQUA, "AQUA TW2 (oben)", u16(10));
  int   pwm    = u8(12);
  int   var1   = u8(14);
  int   stat   = has_stat ? u8(16) : 0;
  float sol    = has_yield ? u16(24) : 0.0f;
  float tag    = has_yield ? u16(26) : 0.0f;
  float gesamt = has_yield ? u32(28) : 0.0f;

  uint8_t status_raw  = payload[11];
  uint8_t status_code = status_raw;  // Störcode wie im Handbuch (dezimal)


  r_.pub_aqua_tsa(tsa);
  r_.pub_aqua_tse(tse);
  r_.pub_aqua_twu(twu);
  r_.pub_aqua_tw2(tw2);
  r_.pub_aqua_pwm(pwm);
  r_.pub_aqua_var1(var1);
  if (has_stat)
    r_.pub_aqua_stat(stat);
  if (has_yield) {
    r_.pub_aqua_sol(sol);
    r_.pub_aqua_tag(tag);
    r_.pub_aqua_ges(gesamt);
  }
  r_.pub_aqua_status_code(status_code);

  if (const char* t = status_text(status_raw)) {
    r_.pub_aqua_status_text(t);
  } else {
    char buf[40];
    snprintf(buf, sizeof(buf), "Unbekannter Status (%02u)", status_code);
    r_.pub_aqua_status_text(buf);
  }

  if (has_time) {
    uint8_t hour   = bcd2dec(payload[14]);
    uint8_t minute = bcd2dec(payload[15]);
    uint8_t day    = bcd2dec(payload[16]);
    uint8_t month  = bcd2dec(payload[17]);
    char ts[16];
    snprintf(ts, sizeof(ts), "%02d.%02d %02d:%02d", day, month, hour, minute);
    r_.pub_aqua_timestamp(ts);
  }

  if (has_yield) {
    ESP_LOGI(TAG_AQUA, "AQUA: TSA=%.1f TSE=%.1f TWU=%.1f TW2=%.1f PWM=%u SOL=%.0f TAG=%.0f GES=%.0f code=%02u VAR1=%u STAT=%u",
             tsa, tse, twu, tw2, pwm, sol, tag, gesamt, status_code, var1, stat);
  } else {
    // kurze Variante (z. B. FC 16): keine Erträge im Frame
    ESP_LOGI(TAG_AQUA, "AQUA: TSA=%.1f TSE=%.1f TWU=%.1f TW2=%.1f PWM=%u code=%02u VAR1=%u STAT=%u (len=%u, ohne Ertraege)",
             tsa, tse, twu, tw2, pwm, status_code, var1, stat, frame[1]);
  }
}
void AquaDecoder::on_display_frame(const std::vector<uint8_t>& /*frame*/,
                                   const std::vector<uint8_t>& payload,
                                   const std::string &/*hex*/) {
  // payload ist 32 Byte ASCII (mit evtl. non-printables → '.' ersetzen)
  std::string ascii; ascii.reserve(payload.size());
  for (auto b : payload) ascii += (b >= 32 && b <= 126) ? char(b) : '.';

  if (ascii == last_display_) return;  // unverändert

  const uint32_t now = millis();
  if (last_display_ms_ != 0 && (uint32_t)(now - last_display_ms_) < DISPLAY_MIN_INTERVAL_MS) {
    // innerhalb 5 min: nur leise loggen
    ESP_LOGV(TAG_AQUA, "Display change suppressed (interval): \"%s\"", ascii.c_str());
    // last_display_ bewusst NICHT aktualisieren: nach Ablauf wird der dann
    // aktuelle Text veröffentlicht, sonst bliebe der Sensor auf altem Text
    return;
  }

  ESP_LOGD(TAG_AQUA, "Display-Text geändert: \"%s\"", ascii.c_str());
  r_.pub_aqua_display_text(ascii);
  last_display_   = ascii;
  last_display_ms_= now;
}

void AquaDecoder::on_fd_version_frame(uint8_t major, uint8_t minor,
                                      uint8_t patch) {
  char buf[16];
  snprintf(buf, sizeof(buf), "%u.%u.%u", major, minor, patch);
  ESP_LOGI(TAG_AQUA, "AQUA: Firmware=%s", buf);
  r_.pub_aqua_fw_version(buf);
}

} // namespace systa_reader
} // namespace esphome
