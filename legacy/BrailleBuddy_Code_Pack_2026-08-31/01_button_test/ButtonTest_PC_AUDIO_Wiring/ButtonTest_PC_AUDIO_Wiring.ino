  #include <Arduino.h>

  // PC_AUDIO
  // Wiring: one side of each button -> GPIO, the other side -> GND.
  // INPUT_PULLUP means RELEASED=HIGH, PRESSED=LOW.

  struct ButtonState {
    const char* name;
    uint8_t pin;
    bool raw;
    bool stable;
    uint32_t changedAt;
  };

  constexpr uint32_t DEBOUNCE_MS = 35;

  ButtonState buttons[] = {
    {"BRAILLE_D1", 4, HIGH, HIGH, 0},
{"BRAILLE_D2", 5, HIGH, HIGH, 0},
{"BRAILLE_D3", 6, HIGH, HIGH, 0},
{"BRAILLE_D4", 7, HIGH, HIGH, 0},
{"BRAILLE_D5", 15, HIGH, HIGH, 0},
{"BRAILLE_D6", 16, HIGH, HIGH, 0},
{"STUDY", 18, HIGH, HIGH, 0},
{"PRACTICE", 8, HIGH, HIGH, 0},
{"SUBMIT", 17, HIGH, HIGH, 0}
  };

  void setup() {
    Serial.begin(115200);
    delay(800);
    Serial.println();
    Serial.println("=== BrailleBuddy BUTTON TEST ===");
    Serial.println("PC_AUDIO");
    Serial.println("Nhan tung nut. Serial se in PRESS/RELEASE + ten nut + GPIO.");

    for (auto &b : buttons) {
      pinMode(b.pin, INPUT_PULLUP);
      b.raw = digitalRead(b.pin);
      b.stable = b.raw;
      b.changedAt = millis();
      Serial.printf("%-12s GPIO %u : %s\n", b.name, b.pin,
                    b.stable == LOW ? "LOW (dang bi nhan!)" : "HIGH (OK)");
    }
  }

  void loop() {
    const uint32_t now = millis();
    for (auto &b : buttons) {
      const bool current = digitalRead(b.pin);
      if (current != b.raw) {
        b.raw = current;
        b.changedAt = now;
      }
      if (b.stable != b.raw && (now - b.changedAt) >= DEBOUNCE_MS) {
        b.stable = b.raw;
        Serial.printf("%-12s GPIO %u -> %s\n",
                      b.name, b.pin,
                      b.stable == LOW ? "PRESSED" : "RELEASED");
      }
    }
    delay(1);
  }
