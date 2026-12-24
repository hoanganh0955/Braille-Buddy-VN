"""Generate the GPIO Revision 9.2 wiring reference from immutable legacy inputs."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = root / "references" / "braillebuddy_diagram.json"
target = root / "hardware" / "diagram.json"
diagram = json.loads(source.read_text(encoding="utf-8-sig"))
diagram["author"] = "BrailleBuddy VN IoT v2"
diagram["parts"] = [p for p in diagram["parts"] if p["id"] not in {"title", "note"}]
diagram["parts"] += [
    {"type": "wokwi-ssd1306", "id": "oled", "top": -80, "left": 550,
     "attrs": {"i2cAddress": "0x3c"}},
    {"type": "wokwi-led", "id": "statusLed", "top": 220, "left": 570,
     "attrs": {"color": "green"}},
    {"type": "wokwi-resistor", "id": "ledResistor", "top": 270, "left": 560,
     "attrs": {"value": "1000"}},
    {"type": "wokwi-text", "id": "title", "top": 0, "left": 250,
     "attrs": {"text": "BrailleBuddy VN v2 - GPIO Revision 9.2 wiring reference only"}},
    {"type": "wokwi-text", "id": "i2sMap", "top": 390, "left": 520,
     "attrs": {"text": "MAX98357A: DIN GPIO18 / BCLK GPIO8 / LRC GPIO6 (logic analyzer reference)"}},
    {"type": "wokwi-text", "id": "note", "top": 490, "left": 400,
     "attrs": {"text": "USB computer power: HW-131 disconnected from ESP32 5V. Common GND, active LOW buttons. INMP441 removed. Wokwi does not validate power, audio or hardware."}},
]

pin_map = {
    "btnD1": 39, "btnD2": 40, "btnD3": 41, "btnD4": 42, "btnD5": 2,
    "btnD6": 1, "btnHOC": 15, "btnLUYEN": 16, "btnGUI": 17,
}
connections = []
for conn in diagram["connections"]:
    source_pin, target_pin, color, route = conn
    part = source_pin.split(":", 1)[0]
    if part in pin_map and source_pin.endswith(":1.l"):
        target_pin = f"esp:{pin_map[part]}"
        connections.append([source_pin, target_pin, color, route])
    elif part in pin_map:
        # The button's other contact stays on common GND.
        connections.append(conn)
    elif part == "sd":
        sd_pins = {"sd:SCK": 10, "sd:MISO": 12, "sd:MOSI": 11, "sd:CS": 9}
        if source_pin in sd_pins:
            target_pin = f"esp:{sd_pins[source_pin]}"
        connections.append([source_pin, target_pin, color, route])
    elif part == "logic" and source_pin in {"logic:D0", "logic:D1", "logic:D2"}:
        logic_pins = {"logic:D0": 8, "logic:D1": 6, "logic:D2": 18}
        target_pin = f"esp:{logic_pins[source_pin]}"
        connections.append([source_pin, target_pin, color, route])
    # Old D3-D5 microphone analyzer wiring is intentionally omitted.
    elif part not in {"logic"}:
        connections.append(conn)
diagram["connections"] = connections
diagram["connections"] += [
    ["oled:SDA", "esp:4", "blue", []],
    ["oled:SCL", "esp:5", "blue", []],
    ["oled:VCC", "esp:3V3", "red", []],
    ["oled:GND", "esp:GND.1", "black", []],
    ["esp:7", "ledResistor:1", "green", []],
    ["ledResistor:2", "statusLed:A", "green", []],
    ["statusLed:C", "esp:GND.1", "black", []],
]
target.write_text(json.dumps(diagram, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
