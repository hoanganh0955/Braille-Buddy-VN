from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
SKETCH = ROOT / "hardware/diagnostics/IntegrationDiagnosticsR93/IntegrationDiagnosticsR93.ino"
USB_SKETCH = ROOT / "hardware/diagnostics/IntegrationDiagnosticsR93USB/IntegrationDiagnosticsR93USB.ino"
USB_BUILD = ROOT / "tools/build_integration_diagnostics_usb.ps1"
CONFIG = ROOT / "firmware/BrailleConfig.h"
COLLECTOR = ROOT / "tools/capture_uart_raw.ps1"


class IntegrationDiagnosticContractTests(unittest.TestCase):
    def test_r93_is_board_only_and_excludes_unrequested_peripherals(self):
        source = SKETCH.read_text(encoding="utf-8")
        setup = source.split("void setup()", 1)[1].split("void loop()", 1)[0]
        self.assertIn("Serial.begin(kBaud)", setup)
        self.assertIn("BOARD_ONLY", setup)
        self.assertNotIn("pinMode(", setup)
        self.assertNotIn("Wire.begin", source)
        self.assertNotIn("SPI.begin", source)
        self.assertNotIn("WiFi.begin", source)
        self.assertIn("INMP441 REMOVED", source)

    def test_r93_has_concurrent_button_poll_and_bounded_tone_loop(self):
        source = SKETCH.read_text(encoding="utf-8")
        loop = source.split("void loop()", 1)[1]
        self.assertIn("updateButtons(now)", loop)
        self.assertNotIn("i2s.write(", loop)
        self.assertIn("void audioWriterTask", source)
        self.assertIn("xTaskCreate(audioWriterTask", source)
        self.assertIn("writerRunning &&", source)
        self.assertIn("i2s.end()", source)
        self.assertIn("kToneFramesPerLoop = 64", source)
        self.assertIn("duration>2000", source)
        self.assertIn("stop audio", source)
        self.assertIn("stop all", source)
        self.assertIn("kDebounceMs = 35", source)
        self.assertIn("confirm buttons", source)
        self.assertIn("CONFIRM EXPIRED", source)
        self.assertIn("writerRun=false", source)
        self.assertIn("I2S_TASK_STOP TIMEOUT", source)

    def test_diagnostic_uses_centralized_r92_gpio_only(self):
        config = CONFIG.read_text(encoding="utf-8")
        source = SKETCH.read_text(encoding="utf-8")
        self.assertIn("dots[6] = {39, 40, 41, 42, 2, 1}", config)
        self.assertIn("study = 15, practice = 16, submit = 17", config)
        self.assertIn("speaker_bclk = 8, speaker_ws = 6, speaker_data = 18", config)
        self.assertIn("bb::pins::dots", source)
        self.assertIn("bb::pins::study", source)
        self.assertIsNone(re.search(r"\b(45|47|48)\b", source))

    def test_uart_collector_records_r93_health_and_reset_signals(self):
        source = COLLECTOR.read_text(encoding="utf-8")
        self.assertIn("integration_r93_health_records", source)
        self.assertIn("integration_r93_brownout_seen", source)
        self.assertIn("integration_r93_watchdog_seen", source)
        self.assertIn("integration_r93_panic_seen", source)
        self.assertIn("usb_enumeration_monitored", source)

    def test_r93_usb_changes_only_transport_and_banner(self):
        uart = SKETCH.read_text(encoding="utf-8")
        usb = USB_SKETCH.read_text(encoding="utf-8")
        self.assertEqual(
            usb.replace("BRAILLEBUDDY IntegrationDiagnostics R9.3-USB",
                        "BRAILLEBUDDY IntegrationDiagnostics R9.3"),
            uart,
        )
        setup = usb.split("void setup()", 1)[1].split("void loop()", 1)[0]
        self.assertIn('Serial.println("BRAILLEBUDDY IntegrationDiagnostics R9.3-USB")', setup)
        self.assertIn("STATE BOARD_ONLY", setup)
        self.assertNotIn("while (!Serial)", usb)
        self.assertNotIn("while(!Serial)", usb)

    def test_usb_build_options_and_artifact_path_are_isolated(self):
        script = USB_BUILD.read_text(encoding="utf-8")
        self.assertIn("USBMode=hwcdc,CDCOnBoot=cdc", script)
        self.assertIn("ARDUINO_USB_MODE=1", script)
        self.assertIn("ARDUINO_USB_CDC_ON_BOOT=1", script)
        self.assertIn(".arduino-build-integration-r93-usb", script)
        self.assertIn(".arduino-build-integration-r93'", script)
        self.assertIn("PARTITION_TABLE_BYTE_MATCH", script)
