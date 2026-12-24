# Ma trận truy vết yêu cầu

## GPIO Revision 9.2 — 2026-12-20

| Yêu cầu dây hiện hành | Mã/tài liệu | Kiểm thử | Trạng thái |
|---|---|---|---|
| Mapping tập trung, 19 GPIO duy nhất; cấm 3/35–38/45/48 | `firmware/BrailleConfig.h` | `gpio_revision_test.cpp` | PASS host; mapping source khớp người dùng |
| Master dùng pin map R9.2 | `firmware/BrailleBuddyVN/BrailleBuddyVN.ino` | Arduino Core 3.3.11 default.csv DIO/OPI | Build PASS; chưa nạp |
| Diagnostic BOARD_ONLY R9.2 và peripheral on-demand | `HardwareDiagnostics.ino` | Python diagnostic boot/regression | Build PASS; chưa nạp |
| Wiring/BOM/Wokwi R9.2 | `hardware/diagram.json`, `hardware/BOM.md`, hardware docs | test diagram | PASS host; không thay thế hardware validation |
| Function keys, OLED, SD, I2S, WAV, LED7, Wi-Fi | GPIO config/diagnostic | test bench theo R9.2 | NOT_TESTED |

| Yêu cầu v2 | Thiết kế/mã | Kiểm thử | Trạng thái |
|---|---|---|---|
| 9 nút, debounce/double/long/chord/boot guard | `firmware/InputManager.h` | Host `input_state_test.cpp`, KT-01/02 | Một phần; PASS host |
| OLED các mode và dirty update | `firmware/DisplayManager.h` | KT-OLED | Build PASS; hardware NOT RUN |
| LED idle/wake và tự khóa | `StateMachine.h`, sketch | KT-POWER | Một phần; NOT RUN board |
| PIN 6 số, salted KDF, lockout reboot | `AuthenticationManager.h`, `pin_record` một blob | KT-24, KT-PIN | Build PASS; NOT RUN board |
| 29 chữ/6 bài, codec được duyệt | `assets/lessons.json`, `SdLessonCatalog.h`, `OfflineLearning.h` | KT-03..15, KT-BRAILLE-SOURCE | 29 chữ SOURCE_VERIFIED từ PDF; giáo viên duyệt và board BLOCKED |
| SPI SD, manifest và WAV tiếng Việt | `StorageManager.h`, `AudioManager.h`, `sdcard/manifest.json` | KT-SD-PACKAGE, KT-13/14 | Host SHA/73 WAV PASS; SD/loa hardware NOT RUN |
| Wi-Fi auto reconnect, offline không chặn | `WiFiManager.h`, `ReconnectPolicy.h` | KT-WIFI-POLICY, KT-16 | Policy host PASS, build PASS; provisioning/TLS/hardware NOT RUN |
| Backend auth, storage, ACK/dedup, mock queue, contact/unread API | `backend/app.py`, `db.py`, `worker.py`, `provider.py` | KT-BACKEND-FOUNDATION, KT-BACKEND-CONTACTS, KT-BACKEND-MOCK | API 7 PASS; provider MOCK ONLY; firmware client/live Zalo còn thiếu |
| TLS và backend public độc lập | deploy config nền, reverse proxy chưa có | KT-18/standalone | NOT RUN |
| Zalo OA nhắn tin | dự kiến | KT-17/18 | BLOCKED credentials và triển khai |
| Voice/STT/TTS/AI | dự kiến | KT-22/26/27/30 | NOT RUN |
| VoIP/call signaling | Loại khỏi v2 | KT-20/21/31 | REMOVED |
| Profile không INMP441, giữ GPIO mic | `HardwareProfile.h`, build script, production sketch | KT-PROFILE-NOMIC | Build PASS; boot board NOT RUN |
| Soạn nháp 9 nút, xác nhận riêng | `MessageComposer.h` | KT-MESSAGE-DRAFT | Host PASS; NVS/contact/TTS/HTTPS còn lại |
| INMP441/STT/wake/voice | Diagnostic riêng, production disabled | KT-MIC-VOICE | BLOCKED_HARDWARE/DEFERRED |
| Mệnh đề gọi ở KT-23/29/32 | Thay bằng xác nhận gửi/nguồn | KT-23/29/32 mới | SUPERSEDED; NOT RUN |

Đề cương là nguồn yêu cầu, không phải biên bản nghiệm thu.

## GPIO Revision 9 checkpoint — 2026-12-20

Current wiring and centralized configuration: D1–D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRC→GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1→GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.
