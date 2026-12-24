# Kế hoạch triển khai

Âm thanh 2026-12-10: gTTS đã tạo đủ 116 mẫu chữ và 73 WAV thử nghiệm trong staging. Cổng kế tiếp là **nghe duyệt từng chữ/lời nhắc và xác minh quyền phân phối** trước khi thay `assets/audio_sd/` hoặc `sdcard/`. Trong khi chờ, tiếp tục đồng bộ contact/inbox và nhắn tin có xác nhận; đã nối số tin chưa đọc qua HTTPS ở mức build/host. Không coi file WAV hợp lệ là nghiệm thu phát âm.

1. P0: audit nguồn, setup repo/tài liệu, xác minh toolchain. Hoàn thành ở mức tài liệu/build.
2. P1: InputManager, state machine, display, LED/power, hardware abstraction; host tests rồi build ESP32-S3.
3. P2: PIN, NVS, bộ dữ liệu Braille đã duyệt, bài học/luyện tập, audio WAV theo queue. Engine và codec fixture đã có; nội dung và hardware validation còn chặn.
4. P3: Wi-Fi/TLS, backend FastAPI/SQLite, xác thực thiết bị, hàng đợi và ACK.
5. P4: đối chiếu tài liệu Zalo OA chính thức, adapter mock và real, webhook, mapping contact.
6. P5: INMP441, wake word, STT/TTS, AI spelling và xác nhận.
7. P6–7: thử nguồn độc lập, 30 phút, regression, tài liệu triển khai và nghiệm thu.

Không đánh dấu hoàn thành theo kế hoạch; xem `IMPLEMENTATION_STATUS.md` để biết bằng chứng thực tế.

## Ưu tiên cập nhật 2026-12-10

Lượt 2026-12-10 tiếp theo: benchmark chữ đứng riêng và phân đoạn 29 WAV đã qua kiểm tự động; nghe phân biệt A/Ă/Â, E/Ê, O/Ô/Ơ, U/Ư, D/Đ vẫn chờ người dùng. Phase A có đường cấu hình USB Serial sau PIN trong SETTINGS và lưu NVS nguyên mẫu, chưa có flash encryption. Tiếp theo là HTTPS worker có CA/time hợp lệ, rồi mới nối API tin nhắn. Không coi microphone là điều kiện cho các bước đó.

Đã thêm HTTPS worker kiểm `/health` nền với CA/time/timeout, build PASS, board NOT RUN. Giai đoạn kế tiếp phải thêm bounded JSON cho contacts/inbox và thử idempotency/ACK trước khi nối xác nhận gửi; không đưa private message vào worker khi chưa có chính sách hủy ở lock.

1. SPI StorageManager, kiểm manifest/checksum và gói `sdcard/` (mã và host validation đã có; board NOT RUN).
2. Bảng Braille 29 chữ, 5 dấu thanh theo PDF Thông tư 15/2019, duyệt giáo viên và golden vectors (SOURCE_VERIFIED; chưa INSTRUCTOR_APPROVED).
3. 73 WAV Piper tiếng Việt, nghe thẩm định và phát qua loa thật (format PASS; nghe/loa NOT RUN).
4. Học/Luyện offline với PIN và NVS trên board (đã nối dataset SD; hardware NOT RUN).
5. Profile không microphone mặc định, dự trữ FullWithMic nhưng tính năng mic vẫn DEFERRED.
6. Soạn tin bằng chín nút, xác nhận gửi, Wi-Fi/HTTPS/backend; sau đó Zalo OA và AI/TTS động.
7. Thử nguồn độc lập, GPIO48, PSRAM, SD, loa, NVS và pin; microphone chỉ tích hợp trong giai đoạn sau khi có module.

## GPIO Revision 9 checkpoint — 2026-12-20

Current wiring and centralized configuration: D1–D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRC→GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1→GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.
