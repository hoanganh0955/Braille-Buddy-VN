#pragma once
#include <stdint.h>

namespace bb {
namespace pins {
constexpr uint8_t revision_major = 9, revision_minor = 2;
// GPIO Revision 9.2: latest user-confirmed physical wiring.
constexpr uint8_t dots[6] = {39, 40, 41, 42, 2, 1};
constexpr uint8_t study = 15, practice = 16, submit = 17;
constexpr uint8_t sd_cs = 9, sd_sck = 10, sd_mosi = 11, sd_miso = 12;
constexpr uint32_t sd_clock_hz = 4000000;
constexpr uint8_t speaker_bclk = 8, speaker_ws = 6, speaker_data = 18;
constexpr uint8_t oled_sda = 4, oled_scl = 5, led = 7;
constexpr uint8_t all[] = {39,40,41,42,2,1,15,16,17,9,10,11,12,8,6,18,4,5,7};
constexpr bool unique() {
  for (unsigned i=0; i<sizeof(all); ++i)
    for (unsigned j=i+1; j<sizeof(all); ++j)
      if (all[i] == all[j]) return false;
  return true;
}
static_assert(unique(), "GPIO conflict");
constexpr bool permitted(uint8_t pin) {
  return pin==1 || pin==2 || (pin>=4 && pin<=18) ||
         (pin>=39 && pin<=42);
}
constexpr bool valid() {
  for (uint8_t pin: all) if (!permitted(pin)) return false;
  return true;
}
static_assert(valid(), "GPIO reserved or unavailable on ESP32-S3");
constexpr bool excludesRestrictedPins() {
  for (uint8_t pin: all)
    if (pin==3 || (pin>=35 && pin<=38) || pin==45 || pin==48) return false;
  return true;
}
static_assert(excludesRestrictedPins(), "R9.2 uses a prohibited GPIO");
}
namespace timing {
constexpr uint32_t debounce_ms = 35, double_ms = 350, long_ms = 2000;
constexpr uint32_t idle_ms = 60000, lock_ms = 120000;
}
}
