#pragma once
#include <Arduino.h>

namespace Pins {
// SD + I2S hardware profile. Change ONLY here if your wiring differs.
// Braille matrix:
//   D1 GPIO39    D4 GPIO42
//   D2 GPIO40    D5 GPIO2
//   D3 GPIO41    D6 GPIO1
constexpr uint8_t BRAILLE[6] = {39, 40, 41, 42, 2, 1};

constexpr uint8_t STUDY = 4;
constexpr uint8_t PRACTICE = 5;
constexpr uint8_t SEND = 48;

// MAX98357
constexpr int8_t I2S_BCLK = 18;
constexpr int8_t I2S_LRCK = 8;
constexpr int8_t I2S_DOUT = 17;

// microSD SPI
constexpr int8_t SD_SCK  = 12;
constexpr int8_t SD_MISO = 13;
constexpr int8_t SD_MOSI = 11;
constexpr int8_t SD_CS   = 10;
}  // namespace Pins

namespace Timing {
constexpr uint32_t DEBOUNCE_MS = 35;
constexpr uint32_t INPUT_ARM_RELEASE_MS = 250;
constexpr uint32_t STUDY_LONG_PRESS_MS = 2000;
constexpr uint32_t LESSON_DECISION_AUTO_CONTINUE_MS = 12000;
constexpr uint8_t DOT_SAMPLE_COUNT = 7;
constexpr uint8_t DOT_SAMPLE_INTERVAL_MS = 2;
}  // namespace Timing

namespace AudioConfig {
// Kept because BrailleApp shares the same interface with the PC build.
constexpr uint32_t PC_AUDIO_TIMEOUT_MS = 0;
constexpr uint32_t PC_REQUEST_ACK_TIMEOUT_MS = 0;
constexpr uint32_t PC_CONNECT_WAIT_MS = 0;
constexpr uint32_t PC_RECONNECT_WAIT_MS = 0;
constexpr uint16_t FALLBACK_TONE_MS = 500;
constexpr uint16_t CORRECT_TONE_HZ = 880;
constexpr uint16_t WRONG_TONE_HZ = 330;
constexpr uint8_t VOLUME_PERCENT = 70;  // 1..100
constexpr uint32_t SD_SPI_HZ = 20000000;
}  // namespace AudioConfig

namespace AudioPath {
constexpr const char* POWER_ON = "/audio/system/power_on_intro.wav";
constexpr const char* WELCOME_BACK = "/audio/system/welcome_back.wav";
constexpr const char* UNKNOWN_PATTERN = "/audio/system/unknown_pattern.wav";
constexpr const char* GOODBYE = "/audio/system/goodbye.wav";
constexpr const char* NO_LEARNED_ITEMS = "/audio/system/no_learned_items.wav";

constexpr const char* STUDY_INTRO = "/audio/study/study_intro.wav";
constexpr const char* SWITCH_STUDY = "/audio/study/switch_study.wav";
constexpr const char* STUDY_NEXT_OR_REPEAT = "/audio/study/study_next_or_repeat.wav";
constexpr const char* CONTINUE_NEXT = "/audio/study/continue_next.wav";
constexpr const char* REPEAT_LESSON = "/audio/study/repeat_lesson.wav";

constexpr const char* PRACTICE_INTRO = "/audio/practice/practice_intro.wav";
constexpr const char* SWITCH_PRACTICE = "/audio/practice/switch_practice.wav";
constexpr const char* PRACTICE_WRONG_3 = "/audio/practice/wrong_03.wav";
}  // namespace AudioPath
