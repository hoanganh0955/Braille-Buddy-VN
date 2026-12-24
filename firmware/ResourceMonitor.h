#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>
#include "StateMachine.h"
#include "AudioManager.h"

namespace bb {
// Compile with -DBB_ENABLE_DIAGNOSTICS for development only. Never log PIN,
// Braille masks during LOGIN, message bodies, network tokens or passwords.
inline void reportResources(Mode mode,const AudioManager &audio,bool wifiConnected) {
  Serial.print("DIAG state="); Serial.print(modeName(mode));
  Serial.print(" heap_free="); Serial.print(heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  Serial.print(" heap_min="); Serial.print(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
  Serial.print(" heap_largest="); Serial.print(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  Serial.print(" psram_total="); Serial.print(ESP.getPsramSize());
  Serial.print(" psram_free="); Serial.print(ESP.getFreePsram());
  Serial.print(" stack_words="); Serial.print(uxTaskGetStackHighWaterMark(nullptr));
  Serial.print(" sketch_bytes="); Serial.print(ESP.getSketchSize());
  Serial.print(" audio_queue="); Serial.print(audio.queueDepth());
  Serial.print(" audio_busy="); Serial.print(audio.busy());
  Serial.print(" wifi="); Serial.println(wifiConnected?"connected":"offline");
}
}
