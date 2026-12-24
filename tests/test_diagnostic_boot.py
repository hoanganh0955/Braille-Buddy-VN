"""Guard the safety-critical diagnostic boot path against eager peripheral init."""
from pathlib import Path
import re
import unittest


SKETCH = Path(__file__).resolve().parents[1] / "hardware/diagnostics/HardwareDiagnostics/HardwareDiagnostics.ino"


class DiagnosticBootTests(unittest.TestCase):
    def test_setup_is_board_only(self):
        source = SKETCH.read_text(encoding="utf-8")
        setup = re.search(r"void setup\(\)\s*\{(.*?)\n\}", source, re.S)
        self.assertIsNotNone(setup)
        body = re.sub(r"//[^\n]*", "", setup.group(1))
        self.assertIn("Serial.begin(115200)", body)
        self.assertIn("reportBoard()", body)
        for forbidden in (
            "pinMode(", "digitalWrite(", "Wire.", "SPI.", "SD.",
            "toneTx.", "sound.", "storage.", "buttons.", "screen.",
            "WiFi.", "Preferences", "startTest(", "readButtons(",
        ):
            with self.subTest(forbidden=forbidden):
                self.assertNotIn(forbidden, body)

    def test_peripherals_require_explicit_confirmation(self):
        source = SKETCH.read_text(encoding="utf-8")
        self.assertIn('strncmp(cmd,"confirm ",8)', source)
        self.assertIn("strcmp(cmd+8,testName(pending))==0", source)
        self.assertIn("if (active==Test::Buttons) pollButtons(now)", source)
        self.assertIn("if (active==Test::Wav)", source)
        self.assertIn("if (active==Test::Tone", source)

    def test_board_report_does_not_repeat_memory_stress_test(self):
        source = SKETCH.read_text(encoding="utf-8")
        command = re.search(r'else if \(!strcmp\(cmd,"test board"\)\) \{(.*?)\n  \}', source, re.S)
        self.assertIsNotNone(command)
        self.assertIn("reportBoard()", command.group(1))
        self.assertNotIn("runPsramTest()", command.group(1))


if __name__ == "__main__":
    unittest.main()
