import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class GpioRevisionDiagramTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.diagram = json.loads((ROOT / "hardware" / "diagram.json").read_text(encoding="utf-8"))
        cls.connections = {wire[0]: wire[1] for wire in cls.diagram["connections"]}

    def test_revision_9_2_button_wiring(self):
        expected = {
            "btnD1:1.l": "esp:39", "btnD2:1.l": "esp:40", "btnD3:1.l": "esp:41",
            "btnD4:1.l": "esp:42", "btnD5:1.l": "esp:2", "btnD6:1.l": "esp:1",
            "btnHOC:1.l": "esp:15", "btnLUYEN:1.l": "esp:16", "btnGUI:1.l": "esp:17",
        }
        for signal, pin in expected.items():
            with self.subTest(signal=signal):
                self.assertEqual(self.connections[signal], pin)
                self.assertEqual(self.connections[signal.replace(":1.l", ":2.l")], "esp:GND.1")

    def test_revision_9_2_peripheral_wiring(self):
        expected = {
            "sd:CS": "esp:9", "sd:SCK": "esp:10", "sd:MOSI": "esp:11", "sd:MISO": "esp:12",
            "oled:SDA": "esp:4", "oled:SCL": "esp:5",
            "logic:D0": "esp:8", "logic:D1": "esp:6", "logic:D2": "esp:18",
            "esp:7": "ledResistor:1",
        }
        for signal, pin in expected.items():
            with self.subTest(signal=signal):
                self.assertEqual(self.connections[signal], pin)
        self.assertNotIn("logic:D3", self.connections)
        self.assertNotIn("logic:D4", self.connections)
        self.assertNotIn("logic:D5", self.connections)
        texts = [part.get("attrs", {}).get("text", "") for part in self.diagram["parts"]]
        self.assertTrue(any("MAX98357A: DIN GPIO18 / BCLK GPIO8 / LRC GPIO6" in text for text in texts))


if __name__ == "__main__":
    unittest.main()
