#pragma once

#include <Arduino.h>

namespace Pins {
// Braille matrix:
//   D1 GPIO4    D4 GPIO7
//   D2 GPIO5    D5 GPIO15
//   D3 GPIO6    D6 GPIO16
constexpr uint8_t BRAILLE[6] = {4, 5, 6, 7, 15, 16};

constexpr uint8_t PRACTICE = 8;
constexpr uint8_t STUDY = 18;
constexpr uint8_t SEND = 17;

}  // namespace Pins

namespace Timing {
constexpr uint32_t DEBOUNCE_MS = 35;
// After the blocking boot/PC-audio handshake, require all physical control
// buttons to remain released this long before accepting a new press.
constexpr uint32_t INPUT_ARM_RELEASE_MS = 250;
constexpr uint32_t STUDY_LONG_PRESS_MS = 2000;
// At the end of each lesson the learner has this long to start holding Study.
// After the Next/Repeat prompt, wait long enough for the learner to decide.
// If no button is pressed, the next lesson starts automatically.
constexpr uint32_t LESSON_DECISION_AUTO_CONTINUE_MS = 12000;
constexpr uint8_t DOT_SAMPLE_COUNT = 7;
constexpr uint8_t DOT_SAMPLE_INTERVAL_MS = 2;
}  // namespace Timing

namespace AudioConfig {
// Playback may legitimately take a while, but the PC must acknowledge an
// AUDIO/TONE request almost immediately. This separates a lost serial request
// from a genuinely long WAV and prevents 2 x 120 s apparent freezes.
constexpr uint32_t PC_AUDIO_TIMEOUT_MS = 120000;
constexpr uint32_t PC_REQUEST_ACK_TIMEOUT_MS = 1800;
constexpr uint32_t PC_CONNECT_WAIT_MS = 3000;
constexpr uint32_t PC_RECONNECT_WAIT_MS = 2500;
constexpr uint16_t FALLBACK_TONE_MS = 500;
constexpr uint16_t CORRECT_TONE_HZ = 880;
constexpr uint16_t WRONG_TONE_HZ = 330;
}  // namespace AudioConfig

namespace AudioPath {
constexpr const char* POWER_ON = "/audio/system/power_on_intro.wav";
constexpr const char* WELCOME_BACK = "/audio/system/welcome_back.wav";
constexpr const char* UNKNOWN_PATTERN = "/audio/system/unknown_pattern.wav";
constexpr const char* GOODBYE = "/audio/system/goodbye.wav";
constexpr const char* NO_LEARNED_ITEMS = "/audio/system/no_learned_items.wav";

constexpr const char* STUDY_INTRO = "/audio/study/study_intro.wav";
constexpr const char* SWITCH_STUDY = "/audio/study/switch_study.wav";
constexpr const char* STUDY_NEXT_OR_REPEAT =
    "/audio/study/study_next_or_repeat.wav";
constexpr const char* CONTINUE_NEXT = "/audio/study/continue_next.wav";
constexpr const char* REPEAT_LESSON = "/audio/study/repeat_lesson.wav";

constexpr const char* PRACTICE_INTRO = "/audio/practice/practice_intro.wav";
constexpr const char* SWITCH_PRACTICE =
    "/audio/practice/switch_practice.wav";
// The latest script specifies one dedicated response on the third failure.
// Firmware falls back to the legacy wrong_03_xx catalog if this file is absent.
constexpr const char* PRACTICE_WRONG_3 = "/audio/practice/wrong_03.wav";
}  // namespace AudioPath
