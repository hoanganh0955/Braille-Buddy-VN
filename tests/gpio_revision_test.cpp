#include <assert.h>
#include "../firmware/BrailleConfig.h"

int main() {
  using namespace bb::pins;
  static_assert(revision_major == 9 && revision_minor == 2,
                "GPIO revision must match physical R9.2 wiring");
  static_assert(dots[0] == 39 && dots[1] == 40 && dots[2] == 41 &&
                dots[3] == 42 && dots[4] == 2 && dots[5] == 1,
                "Braille dot mapping mismatch");
  static_assert(study == 15 && practice == 16 && submit == 17,
                "Function button mapping mismatch");
  static_assert(oled_scl == 5 && oled_sda == 4,
                "OLED mapping mismatch");
  static_assert(sd_cs == 9 && sd_sck == 10 && sd_mosi == 11 && sd_miso == 12,
                "SPI microSD mapping mismatch");
  static_assert(speaker_data == 18 && speaker_bclk == 8 && speaker_ws == 6,
                "MAX98357A mapping mismatch");
  static_assert(led == 7, "Status LED mapping mismatch");
  static_assert(sizeof(all) == 19, "R9.2 must contain exactly 19 unique assigned GPIOs");
  static_assert(unique(), "GPIO assignments must not overlap");
  static_assert(valid(), "All assigned GPIOs must be permitted");
  static_assert(excludesRestrictedPins(), "R9.2 uses a prohibited GPIO");
  static_assert(!permitted(3) && !permitted(35) && !permitted(36) &&
                !permitted(37) && !permitted(38) && !permitted(45) &&
                !permitted(48), "Restricted GPIO unexpectedly permitted");
  assert(sd_clock_hz == 4000000);
  return 0;
}
