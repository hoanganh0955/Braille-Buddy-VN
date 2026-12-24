#include <assert.h>
#include "../firmware/ResourcePolicy.h"
#include "../firmware/HardwareProfile.h"
using namespace bb;
int main() {
  assert(safeResourcePath("/audio/system/login.wav",true));
  assert(safeResourcePath("/datasets/braille_vi.json"));
  assert(!safeResourcePath("/audio/../pin_record",true));
  assert(!safeResourcePath("/audio//login.wav",true));
  assert(!safeResourcePath("/audio/login.mp3",true));
  assert(!safeResourcePath("/audio/a.wav%00",true));
  assert(!safeResourcePath("C:\\secrets",false));
  static_assert(!capabilities().microphone, "mic disabled pending implementation");
  static_assert(capabilities().spiSd, "SPI SD required");
}
