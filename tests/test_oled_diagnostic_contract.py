import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SKETCH = ROOT / "hardware/diagnostics/IntegrationDiagnosticsR94USB/IntegrationDiagnosticsR94USB.ino"

class OledDiagnosticContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SKETCH.read_text(encoding="utf-8")

    def test_board_only_setup_has_no_peripheral_initialization(self):
        match = re.search(r"void setup\(\)\s*\{(?P<body>.*?)\n\}", self.source, re.S)
        self.assertIsNotNone(match)
        body = match.group("body")
        self.assertIn("Serial.begin", body)
        self.assertIn("STATE BOARD_ONLY", body)
        for forbidden in ("Wire.begin", "pinMode(", "i2s.begin", "SD.begin", "WiFi.begin"):
            self.assertNotIn(forbidden, body)

    def test_i2c_scan_is_explicit_and_checks_common_oled_addresses(self):
        self.assertIn('!strcmp(line,"scan i2c")', self.source)
        self.assertIn("Wire.beginTransmission(address)", self.source)
        self.assertIn("address==0x3c", self.source)
        self.assertIn("address==0x3d", self.source)
        self.assertIn("Wire.setClock(100000)", self.source)
        self.assertIn("Adafruit_SH1106G(128,64,&Wire,-1,100000,100000)", self.source)
        self.assertNotIn("scanI2c();", self.source[self.source.index("void setup()") :])

    def test_controller_must_be_selected_and_both_drivers_are_supported(self):
        self.assertIn("Adafruit_SSD1306", self.source)
        self.assertIn("Adafruit_SH1106G", self.source)
        self.assertIn('oled type ssd1306|sh1106', self.source)
        self.assertIn("oledController==OledController::Unknown", self.source)
        self.assertIn("OLED_INIT BLOCKED; identify module controller", self.source)

    def test_confirmation_and_cleanup_lifecycle(self):
        for command in ('enable oled', 'confirm oled', 'disable oled', 'stop all'):
            self.assertIn(command, self.source)
        self.assertIn("delete ssd1306", self.source)
        self.assertIn("delete sh1106", self.source)
        self.assertIn("Wire.end()", self.source)
        self.assertIn("SDA/SCL INPUT", self.source)

    def test_live_buttons_and_oled_share_debounced_state(self):
        self.assertIn("constexpr uint32_t kDebounceMs = 35", self.source)
        self.assertIn("if (changed && oledEnabled && oledLive) drawLive();", self.source)
        self.assertIn("braille_mask=", self.source)
        self.assertIn("modeIndex==0?\"STUDY\":\"PRACTICE\"", self.source)
        self.assertNotIn("#include <ESP_I2S.h>", self.source)
        self.assertNotIn("SD.begin", self.source)
        self.assertNotIn("WiFi.begin", self.source)

if __name__ == "__main__":
    unittest.main()

