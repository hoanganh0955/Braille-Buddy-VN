# Changelog

## 2026-12-20 — GPIO Revision 9.2

- Đồng bộ `BrailleConfig.h`, Master, HardwareDiagnostics, static/diagram tests, BOM, Wokwi wiring và hướng dẫn theo pin map R9.2 mới; bỏ INMP441, tránh GPIO3/35–38/45/48. Button logic vẫn INPUT_PULLUP/active LOW/GND chung.
- Cả build script kiểm tra resolved `dio_opi/include` và `CONFIG_SPIRAM_MODE_OCT`, không chỉ tin FQBN label.
- BOARD_ONLY diagnostic `test board` chỉ báo cáo board, không tự lặp PSRAM stress; bài test memory vẫn lệnh explicit.
- Build default.csv DIO/OPI với Arduino ESP32 Core 3.3.11: Master 1,145,939 B app/61,428 B RAM; diagnostic 1,012,871 B app/48,364 B RAM. Host 10 C++ executables + 26 Python PASS; backend 7 PASS.
- Diagnostic app candidate 1,013,024 B, SHA256 `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`; proposed app0 range [0x10000,0x107520), sector envelope [0x10000,0x108000). No flash write. Chờ approval riêng.
- Hardware: soak/cold boot/PSRAM PASS được giữ nguyên từ firmware test trước; function buttons/OLED/SD/I2S/WAV/LED7/Wi-Fi R9.2 chưa test. `production_ready=false`.
- Image preflight bằng esptool 5.3.1 PASS; app-only artifact được user phê duyệt có điều kiện. Live preflight/upload BLOCKED vì user hiện không thể vào Download Mode; COM9 đã reassign, CH340 là COM7. Không có lệnh serial hoặc ghi flash.

## 2026-12-12 — chuẩn bị Revision 6 và chẩn đoán board

- Đồng bộ GPIO trung tâm theo Revision 6, thêm kiểm compile-time chân cấm, SPI SD 4 MHz, OLED I2C 100 kHz và quét 0x3C/0x3D. Sketch mic riêng dùng cùng tốc độ SD nhưng không chạy profile mặc định.
- Mở rộng HardwareDiagnostics: thông tin board/pin/reset, 9 nút RAW/debounce/mask, scan I2C, đọc SD, âm thử và queue/cancel/missing. Chưa nạp board.
- Thêm công cụ tạo gói gTTS phát triển riêng, metadata/checksum và cờ production_ready=false; âm active Piper không thay. Duyệt nghe/quyền gTTS còn thiếu.
- Build ESP32 Core 3.3.11 PASS: master 1145859/3145728 byte flash, 61428 byte RAM; diagnostic 525904/3145728 byte flash, 30560 byte RAM. Host 9 C++ + 18 Python PASS, backend 7 PASS. Đây không phải nghiệm thu phần cứng.

## 2026-12-08 — khởi tạo

- Giải nén gói bàn giao, đặt `legacy/`, `references/`, `requirements/` tại root; không sửa nội dung các file legacy.
- Tạo nền firmware: GPIO tập trung, InputManager có boot guard/chord/double/long, state machine, LED idle, PIN verifier NVS.
- Thêm test host cho gesture và chuyển state.
- Dùng công cụ build đi kèm Arduino IDE và ESP32 core 3.3.11; cài thư viện Adafruit OLED trong workspace, sửa API PBKDF2 cho mbedTLS mới, build sketch thành công.
- Thêm inventory 29 chữ/6 bài ở `assets/lessons.json` và validator; mapping Braille để trống chờ kiểm duyệt.
- Build lại với menu Arduino IDE đúng flash 16 MB, OPI PSRAM và partition ESP SR 16M; PASS, thêm script `tools/build_arduino.ps1`.

## 2026-12-09 — tiếp tục offline và chẩn đoán

- Sửa PIN NVS thành một blob fail closed; thêm test host mọi 64 mask, wake và auto-lock khi audio bận.
- Thêm engine học/luyện thuần C++, progress NVS, catalog 29 chữ chưa duyệt, manifest 57 WAV, validator và fixture regression test.
- Thêm AudioManager microSD/I2S PCM16 mono 16 kHz với queue, ưu tiên, ngắt và giới hạn chunk; tích hợp vào sketch production. Chưa có WAV production hoặc thử trên board.
- Thêm hai sketch chẩn đoán riêng, resource monitor development-only và `docs/HARDWARE_TEST_GUIDE.md`; không flash.
- Thêm review record từng chữ, validator kiểm nguồn/trang/người duyệt; sửa race chord khi thả chấm trong debounce Gửi và thêm test.
- Arduino IDE build PASS cuối: production 445804/26064, HardwareDiagnostics 509680/30416, MicrophoneDiagnostic 390500/23016 (flash bytes/global RAM bytes).
- Thêm WiFiManager đọc profile NVS, modem sleep và reconnect backoff; host policy test PASS. Arduino IDE production build PASS 997767/48372 (flash/global RAM), chưa test kết nối thật.
- Thêm host pipeline test xác nhận chord không chuyển mode và double mask 0 chuyển MESSAGE/hoàn nguyên; thêm `tools/run_host_tests.ps1`.
- Thêm backend nền FastAPI/SQLite: Bearer device/admin, contact allowlist, inbox ACK, idempotency, durable mock queue và worker; 4 API test PASS, Uvicorn localhost smoke PASS. Zalo webhook thật bị khóa 503 và mock được ghi nhãn rõ.
- Thêm Docker Compose local-bound, Dockerfile và `.dockerignore`; Compose config PASS, chưa chạy image hoặc deploy public.
- Bổ sung regression test backend cho token cấu hình và contact disabled; 6/6 pytest PASS. Chuyển temp pytest vào workspace để tránh lỗi quyền `%TEMP%` của máy chạy test.
- Chặn gesture đang chờ khi production tự chuyển LOCKED; thêm host regression. Arduino IDE build cuối 997779 B flash / 48372 B global RAM (+12/0 so với trước), host regression PASS.

## 2026-12-10 — SPI SD và profile không microphone

- Thêm `HardwareProfile.h`, build script chọn StandaloneNoMic/FullWithMic và SourceVerifiedDev; không khởi tạo I2S RX trong production.
- Thêm `StorageManager`, `SdLessonCatalog`, path/size/SHA256 guard và controlled remount. AudioManager dùng SD SPI tập trung; giữ WAV stream 512 byte/tick.
- Đối chiếu PDF Thông tư 15/2019: 29 chữ, 5 dấu thanh, dấu câu/hoa chọn lọc SOURCE_VERIFIED; giữ chốt giáo viên duyệt.
- Tạo 73 WAV Piper tiếng Việt và gói `sdcard/` 86 mục; format/SHA validator PASS, human listening NOT RUN, production_ready=false.
- Thêm MessageComposer nút bấm, sửa ranh giới input khi PIN mở khóa, audio nhận chữ số/đổi nháp. Chưa có send/HTTPS/contact UI.
- Arduino IDE production cuối PASS 1011359/3145728 B app partition và 50036 B global RAM. SourceVerifiedDev 1011375/50036, FullWithMic 1011343/50036. Host 7 C++ + 6 Python PASS, backend 6 PASS, Compose config PASS. Hardware diagnostics build 520480/30456. Board NOT RUN.
- Tách NVS progress SourceVerifiedDev thành namespace `bb-progress-dev`, production vẫn `braille-vn-v1`; dev build mới 1011395/50036, production không đổi.
- Kiểm tra lại host sau tách NVS: 7 C++ và 6 Python PASS. Backend thêm API danh sách contact được bật và số tin chưa đọc, xác thực device token; pytest 7 PASS. Firmware chưa kết nối API.

## 2026-12-10 — tinh chỉnh 73 WAV

- Lượt chữ cái rõ nét: 29 mẫu phát âm đứng riêng Piper 0,72, 104 mẫu benchmark/5 nhóm (gồm tên 17 phụ âm nguồn), 29 WAV dạy ghép 600 ms + chỉ dẫn chấm nguồn; 44 WAV khác tạo lại ở 0,81. 73/73 format và đuôi 500 ms PASS; âm thanh 8.076.912 → 9.194.760 byte, người nghe chưa duyệt.
- Thêm SETTINGS sau PIN với USB Serial provisioning 60 giây cho Wi-Fi/backend URL/token/CA trong NVS nguyên mẫu. Không có HTTPS client, NVS/Serial chưa mã hóa. Host 8 C++ + 12 Python PASS; build 1023175/3145728 flash, 56860 RAM. Gói SD package_version 2, firmware vẫn đọc bản 1.
- Thêm HTTPS health worker nền có CA PEM, NTP/time gate, timeout 3 giây, response cap; chưa gọi API tin nhắn. Arduino build 1143787/3145728 flash, 61332 RAM. Hardware/TLS runtime NOT RUN.

- Giữ 73 WAV gốc và lời đọc cũ trong `assets/audio_backup_20261210/` và `assets/audio_original_text.json`. Viết lại hướng dẫn Braille/PIN/feedback, tạo lại 73 WAV Piper tốc độ 0,90.
- Chuẩn hóa PCM16 mono 16 kHz, RMS thận trọng và đúng 8.000 mẫu zero cuối; mở rộng manifest 73 mục với transcript/voice/rate/duration/SHA256/review status. Gói SD được đóng lại với checksum mới, `production_ready=false`.
- Báo cáo audit và phiếu nghe: `docs/AUDIO_QUALITY_REPORT.md`, `docs/AUDIO_REVIEW_CHECKLIST.md`, hai JSON đo từng tệp. Chưa có người nghe duyệt.
- AudioManager reset I2S TX khi interrupt để bỏ dữ liệu chờ, giữ I2S khi Complete. Build Arduino Core 3.3.11 PASS **1011411/3145728 B**, RAM **50036 B**; host **7 C++ + 10 Python PASS**, backend **7 PASS**, SD/audio validator PASS 73/73. Hardware NOT RUN.
## 2026-12-10 — chẩn đoán phát âm chữ cái

- Thêm `tools/diagnose_alphabet.py`, `tools/write_diagnostic_report.py`, `audio_diagnostics/` và `docs/AUDIO_ROOT_CAUSE_ANALYSIS.md`; giữ WAV thô/trung gian/133 ứng viên/15 playlist/HTML nghe thử cho 29 chữ.
- Gỡ thao tác chọn và chép tự động từ benchmark vào thư viện canonical; chặn tạo WAV dạy cho chữ chưa được người nghe duyệt. Validator bổ sung cảnh báo chữ đáng ngờ dưới 0,20 s, không coi đó là kết luận phát âm.
- Không thay 73 WAV đang dùng, `sdcard/` hay firmware; chờ nghe duyệt trước khi tạo lại.

## 2026-12-10 — gTTS benchmark và staging

- Thêm `tools/generate_audio.py`, `tools/validate_gtts_stage.py`, `tools/write_gtts_report.py`, kiểm thử cache/NFC/MP3/ghép đoạn và tài liệu nghe. gTTS 2.5.4 tạo 116 MP3 chữ, 24 playlist, 73 WAV staging không dùng nguồn Piper lỗi.
- Giữ nguyên audio active/SD và firmware, chưa duyệt phát âm. Stage validator PASS 73/73; build Arduino IDE giữ 1.143.787 B flash/61.332 B RAM.

## 2026-12-10 — đồng bộ số tin chưa đọc

- `NetworkManager` gọi endpoint inbox count có Bearer sau PIN, đọc body giới hạn 128 byte, đưa số đếm lên OLED và xóa khi khóa. Parser thuần C++ có host test; build Arduino IDE PASS 1.145.791 B flash/61.428 B RAM. Chưa kiểm board hoặc lấy nội dung tin nhắn.


## GPIO Revision 9 checkpoint — 2026-12-20

Current wiring and centralized configuration: D1–D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRC→GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1→GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.

## 2026-12-22 — R9.3-USB diagnostic

- Added separate Hardware CDC/JTAG build with CDC-on-boot for Native USB CLI/telemetry.
- Preserved the verified UART0 R9.3 artifact and added build/contract checks.
- Build and host regression PASS; USB artifact pending flash approval and hardware runtime validation.