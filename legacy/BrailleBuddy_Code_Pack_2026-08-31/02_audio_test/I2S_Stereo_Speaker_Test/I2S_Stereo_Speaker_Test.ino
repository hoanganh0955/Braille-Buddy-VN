#include <Arduino.h>
#include <ESP_I2S.h>
#include <math.h>

// MAX98357 / I2S pins
constexpr int I2S_BCLK = 18;
constexpr int I2S_LRCK = 8;
constexpr int I2S_DOUT = 17;
constexpr uint32_t SAMPLE_RATE = 16000;
constexpr float PI_F = 3.14159265358979323846f;

I2SClass i2s;

enum class Channel { LEFT, RIGHT, BOTH };

void playTone(float hz, uint32_t durationMs, Channel channel) {
  constexpr size_t FRAMES = 256;
  int16_t stereo[FRAMES * 2];
  const uint32_t totalFrames = (SAMPLE_RATE * durationMs) / 1000UL;
  uint32_t done = 0;
  float phase = 0.0f;
  const float step = 2.0f * PI_F * hz / SAMPLE_RATE;

  while (done < totalFrames) {
    const size_t count = ((totalFrames - done) < FRAMES ? (totalFrames - done) : FRAMES);
    for (size_t n = 0; n < count; ++n) {
      const int16_t s = static_cast<int16_t>(sinf(phase) * 9000.0f);
      phase += step;
      if (phase >= 2.0f * PI_F) phase -= 2.0f * PI_F;

      stereo[2*n]     = (channel == Channel::RIGHT) ? 0 : s;  // left
      stereo[2*n + 1] = (channel == Channel::LEFT)  ? 0 : s;  // right
    }
    i2s.write(stereo, count * 2 * sizeof(int16_t));
    done += count;
  }
}

void printMenu() {
  Serial.println("\n=== MAX98357 I2S SPEAKER TEST ===");
  Serial.println("l = Left only");
  Serial.println("r = Right only");
  Serial.println("b = Both channels");
  Serial.println("s = Sweep 440 -> 880 -> 1320 Hz on both");
}

void setup() {
  Serial.begin(115200);
  delay(700);

  i2s.setPins(I2S_BCLK, I2S_LRCK, I2S_DOUT);
  if (!i2s.begin(I2S_MODE_STD, SAMPLE_RATE,
                 I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("I2S init FAILED");
    while (true) delay(1000);
  }

  Serial.println("I2S init OK: BCLK=18 LRCK=8 DOUT=17");
  printMenu();
}

void loop() {
  if (!Serial.available()) return;
  char c = tolower(Serial.read());
  while (Serial.available()) Serial.read();

  if (c == 'l') {
    Serial.println("TEST LEFT 880Hz");
    playTone(880, 800, Channel::LEFT);
  } else if (c == 'r') {
    Serial.println("TEST RIGHT 880Hz");
    playTone(880, 800, Channel::RIGHT);
  } else if (c == 'b') {
    Serial.println("TEST BOTH 880Hz");
    playTone(880, 800, Channel::BOTH);
  } else if (c == 's') {
    playTone(440, 500, Channel::BOTH);
    delay(100);
    playTone(880, 500, Channel::BOTH);
    delay(100);
    playTone(1320, 500, Channel::BOTH);
  }
  printMenu();
}
