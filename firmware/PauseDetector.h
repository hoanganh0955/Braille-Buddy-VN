#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace bb {
// Letter files are "name, 9600 zero samples, dot instruction". Practice stops
// inside that pause so the answer is not read out.
class PauseDetector {
 public:
  static constexpr uint32_t pauseSamples=4800; // 300 ms, longer than the I2S DMA queue
  void reset() { zeros_=0; heard_=false; }
  bool feed(const uint8_t *pcm,size_t bytes) {
    for (size_t i=0;i+1<bytes;i+=2) {
      int16_t sample;
      memcpy(&sample,pcm+i,sizeof(sample));
      if (sample) { heard_=true; zeros_=0; }
      else if (heard_ && ++zeros_>=pauseSamples) return true;
    }
    return false;
  }
 private:
  uint32_t zeros_=0;
  bool heard_=false;
};
}
