#pragma once
#include <stdint.h>

#if defined(BB_PROFILE_FULL_WITH_MIC)
#error GPIO Revision 9.2 removes the INMP441 hardware profile
#endif
#ifndef BB_PROFILE_STANDALONE_NO_MIC
#define BB_PROFILE_STANDALONE_NO_MIC 1
#endif

namespace bb {
struct HardwareCapabilities {
  bool spiSd, audioOut, oled, led, pin, study, practice, wifi, messaging;
  bool microphone, wakeWord, stt, voiceCommands, aiSpelling, dynamicTts;
};

// Flags reflect compiled and integrated behavior, not planned services.
constexpr HardwareCapabilities capabilities() {
  return {true,true,true,true,true,true,true,true,false,
          false,false,false,false,false,false};
}
constexpr const char *hardwareProfileName() {
  return "PROFILE_STANDALONE_NO_MIC";
}
constexpr const char *contentProfileName() {
#if defined(BB_ALLOW_SOURCE_VERIFIED_CONTENT)
  return "SOURCE_VERIFIED_DEV";
#else
  return "PRODUCTION_APPROVAL_ONLY";
#endif
}
}
