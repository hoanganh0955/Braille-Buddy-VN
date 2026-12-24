# Thiết lập phần cứng BrailleBuddy VN — GPIO Revision 9.2

Revision 9.2 thay thế cấu hình 9/9.1 theo wiring mới nhất người dùng cung cấp. Master Firmware và HardwareDiagnostics dùng centralized config `firmware/BrailleConfig.h`. Đây là thay đổi source/build; firmware chưa nạp và board tests R9.2 chưa chạy.

## Bảng pin

| Khối | GPIO | Thiết lập / kết nối |
|---|---:|---|
| DOT1–DOT6 | 39, 40, 41, 42, 2, 1 | INPUT_PULLUP, active LOW; mỗi nút nối về GND khi nhấn |
| STUDY / PRACTICE / SUBMIT | 15 / 16 / 17 | INPUT_PULLUP, active LOW; tiếp điểm về GND |
| OLED SDA / SCL | 4 / 5 | I2C 100 kHz; scan address trước display init |
| SD CS / SCK / MOSI / MISO | 9 / 10 / 11 / 12 | SPI 4 MHz; kiểm tra mức logic theo HW-125 |
| I2S DOUT / BCLK / LRCK | 18 / 8 / 6 | MAX98357A TX; tone trước, volume thấp |
| LED | 7 | GPIO7 qua 1 kΩ tới anode; cathode GND; chờ xác nhận đã chuyển khỏi GPIO1 |
| INMP441 | — | Đã loại bỏ; không init I2S RX |

GND ESP32 phải chung với GND của nút và module đang kiểm thử. Tất cả nút dùng INPUT_PULLUP, active LOW; không đưa rail dương vào GPIO. R9.2 không dùng GPIO3, GPIO35–38, GPIO45 hoặc GPIO48. Config/test có compile-time kiểm tra unique mapping và loại trừ các pin này.

## Nguồn USB và HW-131

Khi cấp board từ USB máy tính, HW-131 phải ngắt khỏi đường +5V/VIN của ESP32. Không ghép VBUS USB với rail HW-131. Nếu HW-131 cấp board, phải cô lập USB VBUS hoặc dùng cơ chế power-path được xác minh cho board cụ thể. Đo rail đầu ra HW-131 ở DC V trước khi nối; chỉ dùng chân nguồn board phù hợp với điện áp đo được. Không giả định tên HW-131 đảm bảo regulator/OR-ing.

```mermaid
flowchart LR
  USB[Computer USB power] --> ESP[ESP32-S3]
  HW[HW-131 +5V rail] -. disconnected in USB mode .-> ESP
  ESP --- G[Common GND]
  G --- BTN[9 buttons]
  G --- OLED[OLED]
  G --- SD[HW-125 SD]
  G --- AMP[MAX98357A and speaker]
```

Sơ đồ Wokwi `hardware/diagram.json` mô tả GPIO/button/peripheral signals, không kiểm tra rail nguồn, audio hay board thật. BOM chi tiết tại `hardware/BOM.md`.

## Rà soát xung đột

- GPIO3, GPIO35–38, GPIO45, GPIO48 không được gán trong R9.2; do đó loại bỏ rủi ro GPIO3 strapping của wiring R9 và xung đột DOT1/RGB GPIO38 đã ghi ở revision trước.
- DOT1 trở về GPIO39 theo wiring người dùng và theo mapping sáu nút đã được kiểm tra trước đây. Kiểm thử cơ bản cũ không thay thế xác nhận firmware R9.2 đọc đúng cả chín đầu vào.
- LED chuyển từ GPIO1 sang GPIO7 theo yêu cầu; kết quả PASS trước đây ở GPIO15 không chứng minh GPIO7. Không chạy LED test cho đến khi người dùng xác nhận dây đã chuyển.
- GPIO6 hiện là LRCK; xác nhận breakout MAX98357A nối chân LRCK/WS đúng tên board module trước khi cấp nguồn.

## Trạng thái

- D1–D6: mapping giống test cơ bản đã PASS trước đây; xác minh lại tích hợp với diagnostic R9.2.
- OPI PSRAM 8 MiB/64 KiB readback: PASS trước đó, giữ nguyên; không lặp nếu không có dấu hiệu bất thường.
- Soak 600 giây và cold boot 10/10: PASS trên Stability Test cũ, không lặp.
- Function buttons, OLED, SD, I2S, WAV, LED7, Wi-Fi/HTTPS và 64-mask R9.2: chưa test.
- Board còn chạy diagnostic cũ; không dùng firmware cũ để kích hoạt bài test pin R9.2.
- `production_ready=false`.

## OLED — kết nối người dùng báo cáo 2026-12-22

OLED được cấp từ đầu ra HW-131 3V3; GND HW-131, GND ESP32 và GND OLED chung; SDA GPIO4; SCK/SCL GPIO5; ESP32 từ USB máy tính. Người dùng xác nhận không ghép hai đầu ra 3V3. Đây là wiring được báo cáo, chưa xác minh bằng đo VDD tại module. Sau khi nối GND chung, R9.4 scan 100 kHz vẫn không nhận ACK và ghi nhận 112 lỗi I2C non-address-NACK trong một lượt. Trước khi thử lại, ngắt toàn bộ nguồn; kiểm tra nhãn chân, rail, điện áp 3V3 thực tế và continuity dây. Không dùng 5V vào OLED/GPIO, không đổi mapping, không bật driver nếu chưa có ACK.