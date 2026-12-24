# Hướng dẫn kiểm thử phần cứng — GPIO Revision 9.2

## Gate hiện tại

Board đang chạy HardwareDiagnostics cũ. Không dùng lệnh `test ...` của firmware cũ vì pin map không phải R9.2. Diagnostic R9.2 phải được build, preflight read-only và người dùng phê duyệt upload app-only trước khi kiểm tra ngoại vi. Không nạp Master Firmware ở giai đoạn này.

Khi cấp board bằng USB máy tính, ngắt HW-131 khỏi đường 5V/VIN ESP32. Không ghép hai nguồn 5V. Trước mọi lần thay dây, ngắt USB và HW-131; giữ GND ESP32 chung với các nút/module. Không đưa rail dương vào GPIO.

## Bảng nối R9.2

| Nhóm | Pin ESP32 | Nối | Điều kiện |
|---|---|---|---|
| Braille D1–D6 | 39,40,41,42,2,1 | Mỗi nút thường hở về GND | INPUT_PULLUP, active LOW; common GND |
| Study/Practice/Submit | 15,16,17 | Mỗi nút thường hở về GND | INPUT_PULLUP, active LOW |
| OLED | SDA4, SCL5 | Module SDA/SCL | Xác minh VCC/logic; I2C scan trước init |
| HW-125 SPI | CS9, SCK10, MOSI11, MISO12 | Adapter SPI | Xác minh rail/logic; SPI 4 MHz |
| MAX98357A | DOUT18, BCLK8, LRCK6 | DIN/BCLK/LRC hoặc WS | Xác minh tên chân breakout, nguồn và common GND; loa vào SPK+/SPK− |
| LED | GPIO7 → 1 kΩ → anode; cathode GND | LED rời | Chỉ test sau khi người dùng xác nhận đã chuyển LED khỏi GPIO1 |
| Wi-Fi | Không dùng GPIO ngoài | Router 2.4 GHz | Chỉ credential thử, không log secret |

## Thứ tự thử sau khi diagnostic R9.2 được nạp

Mỗi lần chỉ thêm một nhóm. Diagnostic phải báo đúng R9.2 và đúng pin list trước khi bắt đầu. Dùng `test <name>`, đọc prerequisite trên Serial, nối/kiểm dây khi đã ngắt nguồn, cấp lại USB-only với HW-131 tách khỏi 5V ESP32, rồi gửi `confirm <name>`. Dùng `stop`/`deinit` trước khi chuyển nhóm.

1. **Board-only / PSRAM:** `help`, `status`, `test board`. Không cần lặp PSRAM readback nếu không có lỗi hoặc thay đổi memory configuration; kết quả trước là 8 MiB OPI, 64 KiB readback PASS.
2. **Sáu nút Braille:** wiring trùng mapping ban đầu đã được user-confirmed PASS. Dùng firmware R9.2 kiểm lại raw/debounced press/release cho từng nút và verify GND chung; không lặp chẩn đoán lỗi GND trước đó. Test này xác nhận tích hợp firmware mới.
3. **Ba nút chức năng:** Study15, Practice16, Submit17; lần lượt nhấn/thả một nút, chờ log press/release và đúng tên/pin. Sau đó mới chạy `masks` để xác minh đủ 64 tổ hợp Braille; kết quả chỉ là GPIO/mask test.
4. **OLED:** SDA4/SCL5; chạy `test oled`, xác nhận và kiểm Serial scan trước SSD1306 init. Ghi địa chỉ ACK và quan sát các trang test.
5. **microSD:** HW-125 CS9/SCK10/MOSI11/MISO12; chạy `test sd`; kiểm mount, manifest, thư mục, WAV tồn tại, đọc file và throughput. Dùng gói `sdcard_gtts_dev`; chưa được production approved.
6. **MAX98357A:** DOUT18/BCLK8/LRCK6; nối đúng breakout, volume thấp. Chạy tone trước, dừng nếu reset/brownout/nóng bất thường. GPIO3 strap risk của Revision 9 đã bỏ khỏi LRC wiring.
7. **WAV:** chỉ sau SD và tone PASS; chạy `test audio wav`, kiểm `/audio/system/boot.wav`, nghe nội dung và xác nhận status; có thể dùng `five` cho năm lần phát. Audio gTTS còn HUMAN_REVIEW_PENDING; playback pass không phải pronunciation approval.
8. **LED:** trước test cần người dùng xác nhận rõ dây LED đã chuyển sang GPIO7, có điện trở nối tiếp và cathode về GND. Sau đó `test led`, quan sát nhấp nháy, `stop`. Kết quả GPIO15 cũ không dùng thay cho bước này.
9. **Wi-Fi:** dùng test credential cục bộ không commit/log; chạy `test wifi`, xác nhận kết nối và reconnect. Chỉ chứng minh Wi-Fi. HTTPS backend phải test riêng trên Master Firmware sau provisioning bảo mật và phê duyệt nạp riêng.

## Phân loại bằng chứng cũ và hiện tại

- Stability soak 600 giây: PASS trên Stability Test cũ, giữ nguyên.
- Cold boot: PASS 10/10 trên Stability Test cũ, giữ nguyên; warm reset vẫn NOT_VERIFIED.
- OPI PSRAM: PASS trước đây, 8 MiB và readback 64 KiB; không lặp nếu không bất thường.
- Sáu nút Braille: user-confirmed PASS trên mapping ban đầu 39/40/41/42/2/1. R9.2 dùng đúng lại mapping này; cần xác minh một lượt tích hợp với firmware mới nhưng không lặp tìm lỗi GND đã giải quyết.
- LED cũ GPIO15 không xác nhận LED mới GPIO7. LED7, function buttons R9.2, OLED, SD, I2S, WAV, Wi-Fi/HTTPS và 64 masks: chưa test R9.2.
- Không flash ngoài phê duyệt app-only diagnostic R9.2; không ghi bootloader, partition, OTA metadata, NVS hoặc eFuse. `production_ready=false`.
