#pragma once
#include <stdint.h>
#include <stddef.h>
inline void esp_fill_random(void *out,size_t size) {
  static uint8_t seed=1;
  for (size_t i=0;i<size;++i) static_cast<uint8_t*>(out)[i]=seed++;
}
