#pragma once

#include <Arduino.h>

#include "BrailleConfig.h"

// Audio is played by the Python CLI on the laptop. The ESP32 sends a request
// and waits for AUDIO_DONE/AUDIO_ERROR so the original lesson timing remains
// blocking until the laptop finishes playback.
class AudioPlayer {
 public:
  bool begin() {
    pcReady_ = false;
    busy_ = false;
    practiceRawPressed_ = false;
    practicePressReported_ = false;
    practicePressLatched_ = false;
    sessionStartRequested_ = false;
    return true;
  }

  bool waitForPc(uint32_t timeoutMs) {
    Serial.println(F("PC_AUDIO_WAIT"));
    const uint32_t startedAt = millis();
    while (millis() - startedAt < timeoutMs) {
      const Response response = readResponse();
      if (response == Response::PC_READY ||
          response == Response::PC_SESSION_START) {
        pcReady_ = true;
        if (response == Response::PC_SESSION_START) {
          sessionStartRequested_ = true;
        }
        Serial.println(F("PC_AUDIO_READY"));
        return true;
      }
      delay(1);
    }
    Serial.println(F("PC_AUDIO_OFFLINE"));
    return false;
  }

  void setPcReady(bool ready) { pcReady_ = ready; }
  bool ready() const { return pcReady_; }
  bool busy() const { return busy_; }

  bool consumePracticePress() {
    const bool pressed = practicePressLatched_;
    practicePressLatched_ = false;
    return pressed;
  }

  bool consumeSessionStartRequest() {
    const bool requested = sessionStartRequested_;
    sessionStartRequested_ = false;
    return requested;
  }

  bool sessionStartPending() const { return sessionStartRequested_; }

  bool play(const char* path) {
    // A new PC session explicitly aborts any request left over from the
    // previous CLI process. Do not start more audio until BrailleApp has
    // returned the interaction state to HOME.
    if (sessionStartRequested_) {
      return false;
    }

    // A mode/lesson button may be pressed immediately after the CLI has
    // re-opened. Ask for a short handshake here so that this first press is
    // not consumed without playing its audio.
    if (!pcReady_ &&
        !waitForPc(AudioConfig::PC_RECONNECT_WAIT_MS)) {
      Serial.print(F("PC_AUDIO_NOT_READY|"));
      Serial.println(path);
      return false;
    }

    // Retry once when the CLI reconnects while the ESP32 is waiting for a
    // request that the PC opened too late to receive. This prevents the
    // firmware from appearing frozen for the full audio timeout.
    for (uint8_t attempt = 0; attempt < 2U; ++attempt) {
      Serial.print(F("AUDIO|"));
      Serial.println(path);

      const PlaybackResult result = waitForPlaybackResult();
      if (result == PlaybackResult::SUCCESS) {
        return true;
      }
      if (result == PlaybackResult::SESSION_RESET) {
        return false;
      }
      if (result != PlaybackResult::RECONNECT) {
        return false;
      }
      Serial.println(F("PC_AUDIO_RETRY"));
    }
    pcReady_ = false;
    return false;
  }

  void playCorrectFallback() {
    requestTone(AudioConfig::CORRECT_TONE_HZ,
                AudioConfig::FALLBACK_TONE_MS);
  }

  void playWrongFallback() {
    requestTone(AudioConfig::WRONG_TONE_HZ,
                AudioConfig::FALLBACK_TONE_MS);
  }

 private:
  enum class Response : uint8_t {
    NONE,
    AUDIO_STARTED,
    AUDIO_DONE,
    AUDIO_ERROR,
    PC_READY,
    PC_OFFLINE,
    PC_SESSION_START,
  };

  enum class PlaybackResult : uint8_t {
    SUCCESS,
    FAILURE,
    RECONNECT,
    SESSION_RESET,
  };

  void requestTone(uint16_t frequencyHz, uint16_t durationMs) {
    if (!pcReady_ &&
        !waitForPc(AudioConfig::PC_RECONNECT_WAIT_MS)) {
      Serial.println(F("PC_AUDIO_NOT_READY|tone"));
      return;
    }

    if (sessionStartRequested_) {
      return;
    }

    for (uint8_t attempt = 0; attempt < 2U; ++attempt) {
      Serial.print(F("TONE|"));
      Serial.print(frequencyHz);
      Serial.print('|');
      Serial.println(durationMs);

      const PlaybackResult result = waitForPlaybackResult();
      if (result == PlaybackResult::SESSION_RESET) {
        return;
      }
      if (result != PlaybackResult::RECONNECT) {
        return;
      }
      Serial.println(F("PC_AUDIO_RETRY"));
    }
    pcReady_ = false;
  }

  PlaybackResult waitForPlaybackResult() {
    busy_ = true;
    const uint32_t requestedAt = millis();
    bool requestAcknowledged = false;

    while (millis() - requestedAt < AudioConfig::PC_AUDIO_TIMEOUT_MS) {
      samplePracticeButton();
      const Response response = readResponse();
      if (response == Response::AUDIO_STARTED) {
        requestAcknowledged = true;
      } else if (response == Response::AUDIO_DONE) {
        busy_ = false;
        return PlaybackResult::SUCCESS;
      } else if (response == Response::AUDIO_ERROR) {
        Serial.println(F("PCで音声を再生できませんでした。"));
        busy_ = false;
        return PlaybackResult::FAILURE;
      } else if (response == Response::PC_READY) {
        // READY may be duplicated by the CLI startup handshake. The explicit
        // AUDIO_STARTED acknowledgement below is the only signal used to
        // decide whether the current AUDIO/TONE request was actually received.
        pcReady_ = true;
      } else if (response == Response::PC_OFFLINE) {
        pcReady_ = false;
        busy_ = false;
        return PlaybackResult::FAILURE;
      } else if (response == Response::PC_SESSION_START) {
        // The previous CLI may have been closed while this WAV was pending.
        // Treat a newly opened CLI as a hard interaction boundary: abort this
        // old playback immediately. BrailleApp will reset only volatile UI
        // state; learned progress in Preferences is preserved.
        pcReady_ = true;
        sessionStartRequested_ = true;
        busy_ = false;
        return PlaybackResult::SESSION_RESET;
      }

      // The Python reader sends AUDIO_STARTED immediately, before playing the
      // WAV. If that acknowledgement never arrives, the request was missed;
      // retry quickly instead of looking frozen for up to four minutes.
      if (!requestAcknowledged &&
          (millis() - requestedAt) >=
              AudioConfig::PC_REQUEST_ACK_TIMEOUT_MS) {
        busy_ = false;
        return PlaybackResult::RECONNECT;
      }
      delay(1);
    }

    Serial.println(F("PC音声の応答がタイムアウトしました。"));
    pcReady_ = false;
    busy_ = false;
    return PlaybackResult::FAILURE;
  }

  void samplePracticeButton() {
    const bool pressed = digitalRead(Pins::PRACTICE) == LOW;
    const uint32_t now = millis();

    if (!pressed) {
      practiceRawPressed_ = false;
      practicePressReported_ = false;
      return;
    }

    if (!practiceRawPressed_) {
      practiceRawPressed_ = true;
      practicePressedAt_ = now;
      return;
    }

    if (!practicePressReported_ &&
        (now - practicePressedAt_) >= Timing::DEBOUNCE_MS) {
      practicePressReported_ = true;
      practicePressLatched_ = true;
    }
  }

  Response readResponse() {
    while (Serial.available() > 0) {
      const char input = static_cast<char>(Serial.read());
      if (input == '\r') {
        continue;
      }
      if (input != '\n') {
        if (responseLine_.length() < 40U) {
          responseLine_ += input;
        } else {
          responseLine_ = "";
        }
        continue;
      }

      responseLine_.trim();
      responseLine_.toLowerCase();
      Response result = Response::NONE;
      if (responseLine_ == "audio_started") {
        result = Response::AUDIO_STARTED;
      } else if (responseLine_ == "audio_done") {
        result = Response::AUDIO_DONE;
      } else if (responseLine_ == "audio_error") {
        result = Response::AUDIO_ERROR;
      } else if (responseLine_ == "pc_audio_ready") {
        result = Response::PC_READY;
      } else if (responseLine_ == "pc_audio_offline") {
        result = Response::PC_OFFLINE;
      } else if (responseLine_ == "pc_session_start") {
        result = Response::PC_SESSION_START;
      }
      responseLine_ = "";
      if (result != Response::NONE) {
        return result;
      }
    }
    return Response::NONE;
  }

  String responseLine_;
  bool pcReady_ = false;
  bool busy_ = false;
  bool practiceRawPressed_ = false;
  bool practicePressReported_ = false;
  bool practicePressLatched_ = false;
  bool sessionStartRequested_ = false;
  uint32_t practicePressedAt_ = 0;
};
