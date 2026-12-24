#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <ESP_I2S.h>

constexpr int SD_SCK  = 12;
constexpr int SD_MISO = 13;
constexpr int SD_MOSI = 11;
constexpr int SD_CS   = 10;

constexpr int I2S_BCLK = 18;
constexpr int I2S_LRCK = 8;
constexpr int I2S_DOUT = 17;

constexpr const char* TEST_WAV = "/audio/test.wav";
constexpr uint8_t VOLUME_PERCENT = 70;

I2SClass i2s;

uint16_t le16(const uint8_t* p) {
  return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}
uint32_t le32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
         (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

struct WavInfo {
  uint16_t format = 0;
  uint16_t channels = 0;
  uint32_t sampleRate = 0;
  uint16_t bits = 0;
  uint32_t dataOffset = 0;
  uint32_t dataSize = 0;
};

bool parseWav(File& f, WavInfo& w) {
  uint8_t h[12];
  if (f.read(h, 12) != 12 || memcmp(h, "RIFF", 4) || memcmp(h+8, "WAVE", 4)) return false;

  while (f.available()) {
    uint8_t ch[8];
    if (f.read(ch, 8) != 8) return false;
    uint32_t size = le32(ch + 4);
    uint32_t payload = f.position();

    if (!memcmp(ch, "fmt ", 4)) {
      uint8_t fmt[16];
      if (size < 16 || f.read(fmt, 16) != 16) return false;
      w.format = le16(fmt + 0);
      w.channels = le16(fmt + 2);
      w.sampleRate = le32(fmt + 4);
      w.bits = le16(fmt + 14);
    } else if (!memcmp(ch, "data", 4)) {
      w.dataOffset = payload;
      w.dataSize = size;
      return w.format != 0;
    }

    uint32_t next = payload + size + (size & 1U);
    if (!f.seek(next)) return false;
  }
  return false;
}

void applyVolume(uint8_t* buf, size_t bytes) {
  if (VOLUME_PERCENT >= 100) return;
  int16_t* s = reinterpret_cast<int16_t*>(buf);
  size_t count = bytes / 2;
  for (size_t i = 0; i < count; ++i) {
    s[i] = int16_t((int32_t(s[i]) * VOLUME_PERCENT) / 100);
  }
}

bool playWav(const char* path) {
  File f = SD.open(path, FILE_READ);
  if (!f) {
    Serial.printf("Missing: %s\n", path);
    return false;
  }

  WavInfo w;
  if (!parseWav(f, w) || w.format != 1 || w.bits != 16 ||
      (w.channels != 1 && w.channels != 2)) {
    Serial.println("Only PCM WAV 16-bit mono/stereo is supported");
    f.close();
    return false;
  }

  Serial.printf("WAV: %lu Hz, %u ch, %u bit, %lu bytes\n",
                (unsigned long)w.sampleRate, w.channels, w.bits,
                (unsigned long)w.dataSize);

  i2s_slot_mode_t mode = (w.channels == 1) ? I2S_SLOT_MODE_MONO : I2S_SLOT_MODE_STEREO;
  if (!i2s.configureTX(w.sampleRate, I2S_DATA_BIT_WIDTH_16BIT, mode,
                       I2S_STD_SLOT_BOTH)) {
    Serial.println("I2S configureTX FAILED");
    f.close();
    return false;
  }

  f.seek(w.dataOffset);
  uint32_t remaining = w.dataSize;
  uint8_t buffer[2048];
  const size_t frameBytes = size_t(w.channels) * 2U;

  while (remaining) {
    size_t want = (remaining < sizeof(buffer) ? remaining : sizeof(buffer));
    want -= want % frameBytes;
    if (want == 0) break;
    size_t got = f.read(buffer, want);
    if (got == 0) break;
    got -= got % frameBytes;
    applyVolume(buffer, got);
    if (i2s.write(buffer, got) != got) {
      Serial.println("I2S write FAILED");
      f.close();
      return false;
    }
    remaining -= got;
  }
  f.close();
  return remaining == 0;
}

void setup() {
  Serial.begin(115200);
  delay(700);

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, SPI, 20000000)) {
    Serial.println("SD init FAILED");
    while (true) delay(1000);
  }
  Serial.println("SD init OK");

  i2s.setPins(I2S_BCLK, I2S_LRCK, I2S_DOUT);
  if (!i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_MONO, I2S_STD_SLOT_BOTH)) {
    Serial.println("I2S init FAILED");
    while (true) delay(1000);
  }
  Serial.println("I2S init OK");
  Serial.printf("Playing %s\n", TEST_WAV);
  Serial.println(playWav(TEST_WAV) ? "PLAY OK" : "PLAY FAILED");
}

void loop() {}
