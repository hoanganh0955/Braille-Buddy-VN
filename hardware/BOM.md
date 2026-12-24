# BOM phần cứng — GPIO Revision 9.2

| Hạng mục | Số lượng | Nối tín hiệu | Nguồn / trạng thái |
|---|---:|---|---|
| ESP32-S3-N16R8 board | 1 | Pin theo `docs/HARDWARE_SETUP.md` | Flash 16 MiB; module/board revision cụ thể chưa được xác định. |
| HW-131 nguồn breadboard | 1 | Rail output tới input nguồn board đã xác minh; GND chung | Khi board dùng USB máy tính, HW-131 phải tách khỏi đường 5V/VIN ESP32. |
| Nút Braille D1–D6 | 6 | GPIO 39,40,41,42,2,1; đầu còn lại về GND | INPUT_PULLUP, active LOW, GND chung. Basic test trước đây PASS với đúng mapping này; cần xác minh bằng firmware mới. |
| Nút Study/Practice/Submit | 3 | GPIO 15/16/17, tiếp điểm thường hở về GND | INPUT_PULLUP, active LOW; chưa test trên firmware R9.2. |
| OLED I2C 0,96 inch | 1 | SDA4, SCL5 | Xác minh điện áp module; scan I2C trước init. |
| HW-125 microSD SPI | 1 | CS9, SCK10, MOSI11, MISO12 | Xác minh regulator/logic 3,3 V theo đúng breakout; SPI 4 MHz. |
| microSD card | 1 | Lắp HW-125 | Dùng gói `sdcard_gtts_dev/` cho test; chưa production approved. |
| MAX98357A I2S | 1 | DOUT18, BCLK8, LRCK6 | Xác minh nguồn breakout; đầu tiên thử tone mức thấp. GPIO6 không phải strap pin. |
| Loa | 1 | SPK+ / SPK− | Không nối một đầu loa xuống GND. |
| LED rời | 1 | GPIO7 → điện trở nối tiếp 1 kΩ → anode; cathode → GND | Chưa thử R9.2. Phải có xác nhận người dùng đã chuyển dây từ GPIO1 sang GPIO7 trước khi `test led`. |
| INMP441 | 0 | — | Đã loại bỏ; không khởi tạo microphone/I2S RX. |

## Nguồn kiểm thử

Khi dùng USB máy tính, tháo/ngắt HW-131 khỏi rail +5V/VIN của ESP32. Không nối song song hai nguồn 5V. GND chung chỉ nối theo sơ đồ cần thiết; không để rail dương HW-131 back-feed vào board đang dùng USB. Nếu dùng HW-131 làm nguồn, USB VBUS phải được cô lập theo đúng power-path đã xác minh. Đo output rail bằng DC V trước khi nối; không cấp rail chưa biết vào 3V3 hoặc GPIO.

Các pin GPIO3, GPIO35–38, GPIO45 và GPIO48 không thuộc mapping Revision 9.2.
