import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SKETCH = ROOT / "hardware/diagnostics/IntegrationDiagnosticsR96USB/IntegrationDiagnosticsR96USB.ino"


class AudioDiagnosticContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SKETCH.read_text(encoding="utf-8")

    def test_setup_starts_no_peripheral(self):
        body = re.search(r"void setup\(\)\s*\{(.*?)\n\}", self.source, re.S).group(1)
        for forbidden in ("Wire.begin", "SPI.begin", "SD.begin", "i2s.begin", "pinMode("):
            self.assertNotIn(forbidden, body)

    def test_levels_are_bounded(self):
        self.assertIn("kMaxToneAmplitude = 8000", self.source)
        self.assertIn("amplitude>kMaxToneAmplitude", self.source)
        self.assertIn("volume>100", self.source)

    def test_transmit_only_on_central_pins(self):
        self.assertIn("i2s.setPins(bb::pins::speaker_bclk,bb::pins::speaker_ws,bb::pins::speaker_data);", self.source)
        for forbidden in ("i2s.read", "setPinsPdm", "WiFi.begin", "Preferences"):
            self.assertNotIn(forbidden, self.source)

    def test_card_is_never_modified(self):
        for forbidden in ("FILE_WRITE", "FILE_APPEND", "SD.remove", "SD.mkdir", "SD.rename"):
            self.assertNotIn(forbidden, self.source)
        self.assertIn('bb::pins::sd_clock_hz,"/sd",5,false)', self.source)

    def test_audio_stops_before_card_is_released(self):
        self.assertIn("if (audioBusy && !stopAudio())", self.source)
        self.assertIn("disableI2s(); disableSd(); disableOled(); disableButtons();", self.source)


if __name__ == "__main__":
    unittest.main()
