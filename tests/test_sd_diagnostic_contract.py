import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SKETCH = ROOT / "hardware/diagnostics/IntegrationDiagnosticsR95USB/IntegrationDiagnosticsR95USB.ino"


class SdDiagnosticContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SKETCH.read_text(encoding="utf-8")

    def test_setup_starts_no_peripheral(self):
        body = re.search(r"void setup\(\)\s*\{(.*?)\n\}", self.source, re.S).group(1)
        for forbidden in ("Wire.begin", "SPI.begin", "SD.begin", "pinMode("):
            self.assertNotIn(forbidden, body)

    def test_card_is_never_modified(self):
        for forbidden in ("FILE_WRITE", "FILE_APPEND", "SD.remove", "SD.rmdir", "SD.mkdir",
                          "SD.rename", "SD.format", "writeRAW", "sdFile.write"):
            self.assertNotIn(forbidden, self.source)
        self.assertIn('bb::pins::sd_clock_hz,"/sd",5,false)', self.source)

    def test_sd_uses_central_pins_and_confirmation(self):
        self.assertIn("SPI.begin(bb::pins::sd_sck,bb::pins::sd_miso,bb::pins::sd_mosi,bb::pins::sd_cs)", self.source)
        self.assertIn('!strcmp(line,"confirm sd")', self.source)
        self.assertIn("pendingEnable==3", self.source)

    def test_verify_runs_from_loop_and_cleanup_releases(self):
        loop = self.source[self.source.index("void loop()"):]
        self.assertIn("updateSdVerify();", loop)
        self.assertIn("updateButtons(now);", loop)
        self.assertIn("disableSd(); disableOled(); disableButtons();", self.source)

    def test_excluded_subsystems_absent(self):
        for forbidden in ("ESP_I2S.h", "WiFi.begin", "Preferences"):
            self.assertNotIn(forbidden, self.source)


if __name__ == "__main__":
    unittest.main()
