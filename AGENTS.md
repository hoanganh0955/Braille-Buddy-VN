# Hướng dẫn tác nhân — BrailleBuddy VN IoT v2

Trước khi sửa mã, đọc CODEX_PROMPT_BrailleBuddy_v2.md, docs/SESSION_HANDOFF.md, docs/IMPLEMENTATION_STATUS.md, docs/NEXT_STEPS.md, docs/DECISIONS.md, docs/KNOWN_ISSUES.md và docs/TEST_MATRIX.md. Yêu cầu mới nhất của người dùng ưu tiên hơn tài liệu cũ.

- Giữ legacy/ byte-for-byte. Không flash hardware, xóa NVS thật, sửa bootloader/partition/OTA/eFuse hoặc deploy public nếu chưa được phê duyệt đúng thao tác.
- Không đưa credential vào source/log/SD. Không tuyên bố hardware/Zalo PASS khi thiếu bằng chứng.
- Sau chỉnh sửa chạy regression phù hợp, ghi lệnh/kết quả/build size; cập nhật status, matrix và handoff bằng tiếng Việt UTF-8.
- GPIO hiện hành là Revision 9.2 trong firmware/BrailleConfig.h: DOT1–6 = 39/40/41/42/2/1; STUDY/PRACTICE/SUBMIT=15/16/17; OLED SDA/SCL=4/5; SD CS/SCK/MOSI/MISO=9/10/11/12; I2S DOUT/BCLK/LRCK=18/8/6; LED=7. Không dùng GPIO3, 35–38, 45, 48. Không tự đổi mapping.
- Nút dùng INPUT_PULLUP, active LOW, GND chung. Trước LED test GPIO7 phải user xác nhận dây LED đã chuyển từ GPIO1. Sáu nút Braille có bằng chứng cũ trên cùng mapping; không lặp troubleshooting GND, nhưng kiểm tích hợp firmware mới.
- INMP441 bị loại; không tạo microphone RX/task/init. Profile duy nhất PROFILE_STANDALONE_NO_MIC.
- Khi dùng USB máy tính làm nguồn ESP32, HW-131 phải tách khỏi 5V/VIN ESP32. Không ghép hai nguồn 5V; ngắt mọi nguồn trước khi đổi dây.
- External SPI microSD bắt buộc. gTTS staged assets không tự promote; human pronunciation/license review pending. sdcard production_ready=false. Không chuyển secrets lên SD; checksum không phải signature.
- Không lặp soak 600 s hoặc PSRAM test đã PASS nếu không có dấu hiệu bất thường.

## Checkpoint 2026-12-20 — R9.2

Source/config, Master, HardwareDiagnostics, test, BOM và Wokwi diagram dùng R9.2. Build Master/Diagnostic Arduino ESP32 Core 3.3.11, DIO/OPI, default.csv PASS; host 10 C++ executables + 26 Python PASS; backend 7 PASS. Diagnostic 1,013,024 B, SHA-256 `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`; esptool image-info PASS. App-only candidate: offset 0x10000, end 0x107520, sector envelope end 0x108000, within verified app0. User approved this artifact conditionally. COM9 absent; matching CH340 appears COM7 and user cannot currently enter Download Mode, so no live preflight or write. Không dùng diagnostic cũ. `production_ready=false`.

## Checkpoint bổ sung 2026-12-21 — COM7

COM7 CH340 PnP OK (`USB\\VID_1A86&PID_55D3\\5B3E035953`), nhưng probe `help/status` nhận 0 byte; capture 30 s sau RST nhận 0 byte và collector gặp lỗi SerialPort.Close. Chưa xác minh firmware, MCU reset hoặc Download Mode. Không chạy peripheral test hay flash đến khi có serial/ROM evidence và fresh preflight. Collector đã bắt lỗi Close; regression 10 C++ + 26 Python PASS. Hardware upload vẫn cần phê duyệt artifact/offset cụ thể sau live checks. Giữ R9.2 mapping, `production_ready=false`.

## Checkpoint 2026-12-21 — IntegrationDiagnostics R9.3

R9.3 diagnostic-only sketch/build exists at `hardware/diagnostics/IntegrationDiagnosticsR93/IntegrationDiagnosticsR93.ino` and `tools/build_integration_diagnostics.ps1`; built with Arduino Core 3.3.11, default.csv, DIO/80 MHz, OPI. App 349,968 B, SHA-256 `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`; app0 candidate `[0x10000,0x66000)` erase envelope. Not flashed or hardware-tested. Host 10 C++ + 30 Python PASS. R9.3 uses centralized R9.2; user confirmed physical Study/Practice/Submit wires are 47/48/45, which conflict with source 15/16/17. Do not activate buttons or flash for button/I2S tests until wiring is safely corrected or a new GPIO revision is approved, and fresh preflight/approval passes. Thermal symptom with all peripherals remains unresolved; do not reproduce. See `docs/BUTTON_I2S_INTEGRATION_REPORT.md`.

## R9.3 preflight follow-up — 2026-12-21

User selected moving Study/Practice/Submit wires to 15/16/17; completion is not yet confirmed. Offline R9.3 artifact check remains PASS (349,968 B, SHA-256 `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`). Current host enumeration snapshot showed only Bluetooth COM3–6 and no ESP32/CH340 port, so live preflight is BLOCKED and no flash was attempted. R9.3 is not installed. Require board bare, safe single-source USB setup, live read-only checks, then explicit R9.3-specific approval before app-only write. No source changed; do not rebuild or rerun unrelated passing tests. `production_ready=false`.
## Latest R9.3-USB checkpoint — 2026-12-22

Built separate Native USB diagnostic with Core 3.3.11 `USBMode=hwcdc,CDCOnBoot=cdc` (`ARDUINO_USB_MODE=1`, `ARDUINO_USB_CDC_ON_BOOT=1`). Artifact `hardware/diagnostics/artifacts/IntegrationDiagnosticsR93_USB.bin`, 366,272 B, SHA-256 `9B364F682AF87E0213FFDB5404342CF2A25E50FAA355DADE8B765A3827D1EF7C`; DIO/80MHz/16MB, OPI, default partition match. UART artifact retained unchanged in `hardware/diagnostics/artifacts/IntegrationDiagnosticsR93_UART0.bin`. Host tests 10 C++ + 32 Python PASS. Fresh COM10 Native USB no-reset chip-id PASS. USB artifact has NOT been flashed; ask exact approval. Do not repeat historical soak/cold boot/PSRAM stress. `production_ready=false`.