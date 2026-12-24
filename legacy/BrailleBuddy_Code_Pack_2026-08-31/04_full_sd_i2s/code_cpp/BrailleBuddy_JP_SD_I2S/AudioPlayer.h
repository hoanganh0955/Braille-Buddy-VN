#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <ESP_I2S.h>
#include <math.h>

#include "BrailleConfig.h"

// Local audio backend: microSD -> PCM WAV -> ESP32 I2S -> MAX98357.
// Supported WAV: RIFF/WAVE, PCM format 1, 16-bit, mono or stereo.
class AudioPlayer {
 public:
  bool begin() {
    busy_ = false;
    practiceRawPressed_ = false;
    practicePressReported_ = false;
    practicePressLatched_ = false;

    SPI.begin(Pins::SD_SCK, Pins::SD_MISO, Pins::SD_MOSI, Pins::SD_CS);
    pinMode(Pins::SD_CS, OUTPUT);
    digitalWrite(Pins::SD_CS, HIGH);
    sdReady_ = SD.begin(Pins::SD_CS, SPI, AudioConfig::SD_SPI_HZ);
    if (!sdReady_ || SD.cardType() == CARD_NONE) {
      sdReady_ = false;
      Serial.println(F("SD：使用不可"));
    } else {
      Serial.println(F("SD：準備完了"));
    }

    i2s_.setPins(Pins::I2S_BCLK, Pins::I2S_LRCK, Pins::I2S_DOUT);
    i2sReady_ = i2s_.begin(I2S_MODE_STD, 16000,
                           I2S_DATA_BIT_WIDTH_16BIT,
                           I2S_SLOT_MODE_MONO,
                           I2S_STD_SLOT_BOTH);
    Serial.println(i2sReady_ ? F("I2S：準備完了") : F("I2S：使用不可"));
    return ready();
  }

  // Compatibility with the PC-audio BrailleApp interface.
  bool waitForPc(uint32_t) { return ready(); }
  void setPcReady(bool) {}
  bool consumeSessionStartRequest() { return false; }
  bool sessionStartPending() const { return false; }

  bool ready() const { return sdReady_ && i2sReady_; }
  bool busy() const { return busy_; }

  bool consumePracticePress() {
    const bool v = practicePressLatched_;
    practicePressLatched_ = false;
    return v;
  }

  bool play(const char* path) {
    if (!ready()) {
      Serial.print(F("SD/I2S未準備|"));
      Serial.println(path);
      return false;
    }

    File file = SD.open(path, FILE_READ);
    if (!file) {
      Serial.print(F("[SD音声ファイルなし] "));
      Serial.println(path);
      return false;
    }

    WavInfo wav;
    if (!parseWav(file, wav)) {
      Serial.print(F("[WAV形式エラー] "));
      Serial.println(path);
      file.close();
      return false;
    }

    if (wav.audioFormat != 1U || wav.bitsPerSample != 16U ||
        (wav.channels != 1U && wav.channels != 2U)) {
      Serial.print(F("[WAV非対応: PCM16 mono/stereoのみ] "));
      Serial.println(path);
      file.close();
      return false;
    }

    const i2s_slot_mode_t slotMode =
        wav.channels == 1U ? I2S_SLOT_MODE_MONO : I2S_SLOT_MODE_STEREO;
    if (!i2s_.configureTX(wav.sampleRate,
                           I2S_DATA_BIT_WIDTH_16BIT,
                           slotMode,
                           I2S_STD_SLOT_BOTH)) {
      Serial.print(F("[I2S設定エラー] "));
      Serial.println(path);
      file.close();
      return false;
    }

    Serial.print(F("[SD音声再生] "));
    Serial.println(path);
    busy_ = true;
    file.seek(wav.dataOffset);
    uint32_t remaining = wav.dataSize;
    const size_t frameBytes = size_t(wav.channels) * sizeof(int16_t);
    uint8_t buffer[2048];
    bool ok = true;

    while (remaining > 0U) {
      samplePracticeButton();
      size_t wanted = (remaining < sizeof(buffer) ? remaining : sizeof(buffer));
      wanted -= wanted % frameBytes;
      if (wanted == 0U) break;

      size_t got = file.read(buffer, wanted);
      if (got == 0U) {
        ok = false;
        break;
      }
      got -= got % frameBytes;
      applyVolume(buffer, got);
      if (i2s_.write(buffer, got) != got) {
        ok = false;
        break;
      }
      remaining -= got;
      delay(0);
    }

    file.close();
    busy_ = false;
    return ok && remaining == 0U;
  }

  void playCorrectFallback() {
    playTone(AudioConfig::CORRECT_TONE_HZ, AudioConfig::FALLBACK_TONE_MS);
  }

  void playWrongFallback() {
    playTone(AudioConfig::WRONG_TONE_HZ, AudioConfig::FALLBACK_TONE_MS);
  }

 private:
  struct WavInfo {
    uint16_t audioFormat = 0;
    uint16_t channels = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;
    uint32_t dataOffset = 0;
    uint32_t dataSize = 0;
  };

  static uint16_t le16(const uint8_t* p) {
    return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
  }

  static uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) |
           (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) |
           (uint32_t(p[3]) << 24);
  }

  bool parseWav(File& file, WavInfo& out) {
    uint8_t header[12];
    if (file.read(header, sizeof(header)) != sizeof(header)) return false;
    if (memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0) {
      return false;
    }

    while (file.available()) {
      uint8_t chunkHeader[8];
      if (file.read(chunkHeader, sizeof(chunkHeader)) != sizeof(chunkHeader)) {
        return false;
      }
      const uint32_t chunkSize = le32(chunkHeader + 4);
      const uint32_t payloadOffset = file.position();

      if (memcmp(chunkHeader, "fmt ", 4) == 0) {
        if (chunkSize < 16U) return false;
        uint8_t fmt[16];
        if (file.read(fmt, sizeof(fmt)) != sizeof(fmt)) return false;
        out.audioFormat = le16(fmt + 0);
        out.channels = le16(fmt + 2);
        out.sampleRate = le32(fmt + 4);
        out.bitsPerSample = le16(fmt + 14);
      } else if (memcmp(chunkHeader, "data", 4) == 0) {
        out.dataOffset = payloadOffset;
        out.dataSize = chunkSize;
        return out.audioFormat != 0U;
      }

      const uint32_t next = payloadOffset + chunkSize + (chunkSize & 1U);
      if (!file.seek(next)) return false;
    }
    return false;
  }

  void applyVolume(uint8_t* buffer, size_t bytes) {
    if (AudioConfig::VOLUME_PERCENT >= 100U) return;
    int16_t* samples = reinterpret_cast<int16_t*>(buffer);
    const size_t count = bytes / sizeof(int16_t);
    for (size_t i = 0; i < count; ++i) {
      samples[i] = static_cast<int16_t>(
          (static_cast<int32_t>(samples[i]) * AudioConfig::VOLUME_PERCENT) / 100);
    }
  }

  void playTone(uint16_t hz, uint16_t durationMs) {
    if (!i2sReady_) return;
    if (!i2s_.configureTX(16000, I2S_DATA_BIT_WIDTH_16BIT,
                           I2S_SLOT_MODE_MONO, I2S_STD_SLOT_BOTH)) return;

    constexpr uint32_t RATE = 16000;
    constexpr size_t BLOCK = 256;
    int16_t samples[BLOCK];
    uint32_t total = (RATE * durationMs) / 1000UL;
    uint32_t done = 0;
    float phase = 0.0f;
    const float step = 6.2831853071795864769f * float(hz) / float(RATE);
    busy_ = true;

    while (done < total) {
      samplePracticeButton();
      size_t count = ((total - done) < BLOCK ? (total - done) : BLOCK);
      for (size_t i = 0; i < count; ++i) {
        samples[i] = static_cast<int16_t>(sinf(phase) * 7000.0f);
        phase += step;
        if (phase >= 6.2831853071795864769f) phase -= 6.2831853071795864769f;
      }
      i2s_.write(samples, count * sizeof(int16_t));
      done += count;
      delay(0);
    }
    busy_ = false;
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

  I2SClass i2s_;
  bool sdReady_ = false;
  bool i2sReady_ = false;
  bool busy_ = false;
  bool practiceRawPressed_ = false;
  bool practicePressReported_ = false;
  bool practicePressLatched_ = false;
  uint32_t practicePressedAt_ = 0;
};
