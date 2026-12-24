# Báo cáo tích hợp ngoại vi, nguồn và ổn định

Cập nhật: 2026-12-21. `production_ready=false`.

## Bằng chứng được kế thừa

| Kiểm thử | Trạng thái | Phạm vi |
|---|---|---|
| Stability Test soak 600 giây | PASS lịch sử | 599 heartbeat, không reset quan sát; không chạy lại. |
| Stability Test cold boot | PASS 10/10 lịch sử | Chỉ Stability Test. |
| HardwareDiagnostics R9.2 cold boot | PASS 1/1 | BOARD_ONLY, ngoại vi chưa init. |
| Flash | PASS | 16 MiB. |
| OPI PSRAM | PASS nhận diện | 8 MiB; không lặp stress. |
| R9.2 app-only verify | PASS lịch sử | Chỉ xác minh artifact R9.2. |
| LED và 9 nút | PASS theo người dùng, lịch sử | Không đủ log để gán chắc mapping/revision; không chứng minh tương tác đồng thời. |
| Legacy sáu nút + I2S | PASS lịch sử | Dây và pin map khác R9.2. |
| Full stack nóng/mất Serial | Quan sát người dùng | Board trần bình thường; lắp đầy đủ làm module nóng và Serial/nạp kém ổn định; tháo ngoại vi thì hồi phục. Chưa có log tải lỗi hay phép đo V/I/T. |

`POWER_INTEGRITY_NOT_VERIFIED`; chưa kết luận do firmware, RAM, thiếu nguồn hay module hỏng. Không cố ý tái hiện cấu hình nóng.

## GPIO R9.2 và lệch dây chức năng

Source trung tâm: dots 39/40/41/42/2/1; Study/Practice/Submit 15/16/17; OLED 4/5; SD CS/SCK/MOSI/MISO 9/10/11/12 ở 4 MHz; I2S DOUT/BCLK/LRC 18/8/6; LED7. Source kiểm tra compile-time pin trùng. INMP441 không dùng.

Người dùng vừa xác nhận dây Study/Practice/Submit ở **47/48/45**. Đây là mismatch đã xác nhận so với source 15/16/17. Không kích hoạt nút và không nạp R9.3 cho bài nút/I2S cho tới khi dây được chuyển về source hoặc có GPIO revision mới được phê duyệt. GPIO45 là strapping pin. GPIO48 có thể là RGB LED trên một số carrier; cần nhận dạng board chính xác.

## Khác biệt legacy có thể tạo xung đột dây

`legacy/04_full_sd_i2s` dùng dots 39/40/41/42/2/1; Study/Practice/Send 4/5/48; I2S BCLK/LRCK/DOUT 18/8/17; SD SCK/MISO/MOSI/CS 12/13/11/10, SPI 20 MHz. R9.2 dùng Study/Practice/Submit 15/16/17; I2S DOUT/BCLK/LRC 18/8/6; SD CS/SCK/MOSI/MISO 9/10/11/12 ở 4 MHz. Nếu harness cũ còn nối, GPIO18/8/17 và 10/12 có thể ghép nhầm các tín hiệu hiện tại. Đây là giả thuyết dây, chưa phải nguyên nhân quá nhiệt được chứng minh.

Legacy cũng khởi tạo SPI/SD rồi I2S 16 kHz, PCM16 mono theo trình tự khác; việc legacy từng chạy không xác nhận dây R9.2 hoặc nguồn hiện tại đúng.

## Diagnostic và bước tích hợp

HardwareDiagnostics R9.2 khởi động BOARD_ONLY và chỉ init khi operator xác nhận, nhưng chỉ có một test active; bắt đầu test mới sẽ dừng test cũ. Nó không chứng minh được nút đồng thời I2S.

IntegrationDiagnostics R9.3 được tạo riêng, build PASS nhưng **chưa nạp/chưa chạy hardware**. Dùng central pins R9.2, nút và I2S enable có confirmation, task I2S riêng, loop poll nút/UART, tone biên độ thấp/hữu hạn, stop/deinit và telemetry. Chi tiết build/hash/preflight ở `docs/BUTTON_I2S_INTEGRATION_REPORT.md`.

## Thứ tự và an toàn

Mọi đổi dây chỉ khi USB và nguồn ngoài đều ngắt. Không ghép hai rail 5V; khi PC USB cấp board, HW-131 không nối nguồn dương vào VIN/5V ESP32. Buttons là tiếp điểm GPIO–GND, không nối rail dương. Xác minh module HW-125 cụ thể và logic của nó; tên HW-125 không đủ để kết luận tương thích. OLED dùng 3.3V/logic tương thích. MAX98357A: xác minh VIN/GND/DIN/BCLK/LRC; loa nằm giữa SPK+ và SPK−, không nối một đầu loa về GND. Đo V/I khi có dụng cụ phù hợp; nếu chưa đo, ghi NOT VERIFIED.

Stage A: 9 nút/Serial; B: thêm MAX98357A tone thấp và đồng thời bấm nút; C: LED; D: OLED; E: SD read-only; F: WAV; G: Wi-Fi/HTTPS; H: integrated 10–15 phút chỉ khi A–G an toàn. Hiện A–H chưa chạy trên R9.3. Dừng ngay nếu nóng bất thường, mất COM liên tục, brownout/reset lặp lại hoặc có mùi.

## R9.3 preflight update

User selected moving function buttons from 47/48/45 to 15/16/17. Not yet confirmed physically complete. Current COM enumeration has only Bluetooth COM3–COM6; no ESP32/CH340 port, so no live flash/security/OTA queries. Offline artifact and app0 bounds pass; no write. Keep board bare for next preflight because the previous fully connected setup caused abnormal heating. Log: hardware/diagnostics/logs/20261221_R93_offline_preflight.txt.

## USB enumeration isolation checkpoint — 2026-12-21

Passive Windows enumeration at 14:37:13 UTC showed COM3–COM6 only, all Bluetooth PnP OK; no present CH340 VID 1A86:55D3 or Espressif VID 303A device. No SerialPort was opened and no reset/flash/build was performed. The physical wiring configuration was not confirmed at capture time; therefore no stage can be blamed for COM absence. Board-only baseline and all staged additions (breadboard GND, six Braille buttons, three function buttons, MAX98357A) remain NOT RUN. Evidence is in `hardware/diagnostics/logs/20261221_USB_isolation_enumeration.txt`. No V/I/temperature measurement; no component fault inferred.

## IntegrationDiagnostics R9.5-USB — microSD chỉ đọc — 2026-12-22

R9.5 = R9.4 + `enable sd`/`confirm sd`/`sd info`/`sd verify`/`disable sd`, kèm phân loại mã I2C. SD mở chỉ đọc, 4 MHz, không format; `sd verify` kiểm size và SHA-256 theo manifest từng khối trong loop nên nút và OLED vẫn chạy.

Build PASS: `tools/build_integration_diagnostics_r95_usb.ps1`. Artifact `hardware/diagnostics/artifacts/IntegrationDiagnosticsR95_USB.bin`, 422800 B, SHA-256 `24C397A3891EFFEB58C378FEC6BFCFD97540ABE497F265146F74764DF9FEDD8E`. Payload `[0x10000,0x77390)`, sector erase `[0x10000,0x78000)`, trong app0. Host tests PASS: 10 C++ và 42 Python; `sdcard_gtts_dev` 0 lỗi. CHƯA FLASH; live preflight và phê duyệt riêng còn thiếu. HW-125 chưa xác minh nguồn/mức logic.

## Thẻ và adapter microSD — 2026-12-22

- Thẻ: FAT32, khoảng 1 GB, người dùng đã chép `sdcard_gtts_dev`. `validate_sdcard.py --root G:/` 0 lỗi; so nội dung với nguồn trùng khớp (ngoài `System Volume Information` của Windows). PASS trên máy tính; đọc bằng ESP32 NOT_RUN.
- Adapter theo ảnh người dùng gửi: Catalex MicroSD Card Adapter v1.0, thứ tự chân CS/SCK/MOSI/MISO/VCC/GND, có regulator và IC đệm. Thiết kế thông dụng của loại này: VCC 4,5–5,5 V, regulator 3,3 V, đệm cấp 3,3 V nên MISO khoảng 3,3 V. Ký hiệu chip trên module thật và mức MISO NOT_VERIFIED (ảnh không đọc được mã chip).
- Dự kiến: VCC từ rail 5 V riêng của HW-131, không nối rail này vào 5V/VIN ESP32 hoặc OLED. Chưa nối.

## R9.5 live preflight PASS — chưa flash — 2026-12-22

COM10 trở lại sau khi Windows từng báo `Device Descriptor Request Failed` (nguyên nhân chưa rõ); R9.4 phản hồi, USB ổn định khoảng 25 s. Preflight chỉ đọc PASS: cùng MAC, ESP32-S3 rev 0.2, 16 MiB, Secure Boot/Flash Encryption disabled, bảng phân vùng khớp build, OTA seq=1 chọn app0. Artifact khớp SHA-256 và nằm trong app0. Log `20261222T135437Z_r95_live_preflight.txt`.

Lệnh chờ phê duyệt: `esptool.exe --chip esp32s3 --port COM10 --baud 115200 --before no-reset --after no-reset write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x10000 hardware/diagnostics/artifacts/IntegrationDiagnosticsR95_USB.bin`. Board đang ở bootloader; RST đưa về R9.4.

## R9.5 đã flash — 2026-12-22

Người dùng phê duyệt app-only. Write PASS, verify-flash PASS (digest matched), log `20261222T140105Z_r95_write_verify.txt`. Runtime PASS: banner R9.5-USB, GPIO_REV=9.2, BOARD_ONLY, SD 9/10/11/12, log `20261222T140115548Z_r94_runtime.*`. Ngoại vi chưa kích hoạt trên R9.5; microSD NOT_RUN.

## microSD trên ESP32 (R9.5): PASS — 2026-12-22

Người dùng nối HW-125 và cấp nguồn từ HW-131 (điện áp chưa được báo cáo). SPI 4 MHz, SDSC 1006632960 B. Manifest 88 file; SHA-256 88/88 đạt, 73/73 WAV, 15366120 B trong 39,6 s (khoảng 388 kB/s, gồm cả tính hash và cập nhật OLED), đọc khối 4 KiB lâu nhất 10,5 ms. WAV 16 kHz/16-bit/mono cần 32 kB/s. OLED live và nút đều bật, `i2c_errors=0`. Log `20261222T150024405Z_r94_runtime.*`.

Recovery PASS: ba chu kỳ mount/info/disable, `heap_free=335164` và `psram_free=8384664` không đổi. Log `20261222T150115818Z_r94_runtime.*`.

Chưa chạy: nhấn nút đồng thời khi đọc SD (0 event trong lượt này), rút/lắp thẻ khi đang chạy, phát âm thanh từ SD.

## Nút + OLED + SD đồng thời: PASS — 2026-12-22

Trong lúc `sd verify`: 122 event, chín nút press/release cân bằng, 26 giá trị mask gồm 25 và 63, mask cuối 0. SD 88/88 file đạt trong 44,9 s; `i2c_errors=0`; telemetry 948–1094 ms; không reset. Log `20261222T150410189Z_r94_runtime.*`. Phase B đạt với R9.5; Master Firmware, phát WAV và rút/lắp thẻ khi chạy vẫn NOT_RUN.

## Tất cả ngoại vi đồng thời trên R9.6, 5 phút: PASS theo log — 2026-12-22

OLED live + chín nút + microSD + I2S: 306,5 s, không reset, không mất USB. 36/36 WAV `result=OK`; `i2c_errors=0`, `i2s_errors=0`, `init_errors=0`; đọc SD lâu nhất 10,6 ms; heap 318–323 kB không giảm dần; nhiệt độ chip (chỉ xu hướng) 25,6–26,6 °C. 98 event, chín nút press/release cân bằng. Log `20261222T160104300Z_r94_runtime.*`. Nguồn: ESP32 từ USB máy tính, ngoại vi từ HW-131. Nhiệt bên ngoài và chất lượng âm trong bài này chờ người dùng xác nhận.

Trước đó USB lại lỗi descriptor lúc 22:56–23:00 khi cấp điện với mọi ngoại vi, rồi trở lại 23:00:17. Người dùng nghĩ do dây lỏng; nguyên nhân NOT_VERIFIED, có thể tái diễn. Mask đã thấy: 37/64.
