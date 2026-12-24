# Quyết định kỹ thuật

## GPIO Revision 9.2 — 2026-12-20

Theo wiring mới nhất người dùng, R9.2 thay R9/R9.1: dots 39/40/41/42/2/1; function keys 15/16/17; OLED SDA/SCL 4/5; SD CS/SCK/MOSI/MISO 9/10/11/12; MAX98357A DOUT/BCLK/LRCK 18/8/6; LED7. Buttons INPUT_PULLUP active LOW, GND chung. Không dùng GPIO3, 35–38, 45, 48; INMP441 bị loại. Giữ mapping do người dùng chỉ định; compile-time pin whitelist/unique assertions là guard, không phải xác nhận điện áp hoặc xung đột trên board cụ thể.

Diagnostic `test board` chỉ báo cáo board; không tự chạy PSRAM stress để tránh lặp test đã PASS. Bài test PSRAM vẫn explicit, chỉ dùng khi có dấu hiệu bất thường. Không sửa bootloader/partition/OTA/NVS/eFuse. R9.2 diagnostic build mới chỉ được nạp app-only sau khi duyệt riêng và preflight đọc lại.

Approval/update 2026-12-20: user approved app-only write of the exact diagnostic hash `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`, conditional on fresh live checks. The current operator cannot enter Download Mode; port mapping changed from COM9 to CH340 COM7. No serial access or flash write has occurred, and the approval does not waive the live safety gate.

**Ghi chú bàn giao 2026-12-10:** các dòng lịch sử bên dưới về giữ Piper, Google Translate chỉ là mốc nghe và worker GET `/health` đã được thay bằng quyết định mới ở cuối file. Trạng thái hiện hành: gTTS thử nghiệm chỉ ở staging; `/v1/inbox/unread-count` có Bearer sau PIN; không tự promotion hoặc coi gTTS là API production. Xem `SESSION_HANDOFF.md`.

- 2026-12-08: Root workspace là dự án v2; gói ZIP và thư mục giải nén gốc giữ lại để đối chiếu. `legacy/` chỉ đọc.
- Giữ GPIO baseline; GPIO48 có thể xung đột LED onboard, chờ kiểm tra board revision và wiring thực tế.
- Không nhập bảng mã kana vào v2. Dataset tiếng Việt chỉ được phát hành khi có nguồn và người duyệt.
- PIN dùng quy ước chữ số a–j riêng cho đăng nhập, không áp dụng cho bộ giải mã văn bản.
- Khởi động vào LOGIN và fail closed; chưa có lối tắt serial hoặc mạng.
- Khi không có trusted clock, lockout khởi động lại đủ 60 giây nếu NVS lưu >=5 lỗi.
- 2026-12-09: Lưu PIN verifier và failed count trong một blob `pin_record`; bản ghi hỏng làm auth fail closed. Không tự migrate key PIN prototype cũ vì chưa flash bản cũ.
- 2026-12-09: Engine học/luyện dùng `Letter` có tối đa 4 cell, nhưng production catalog đặt `verified=false`/`cellCount=0` cho mọi chữ cho tới khi có nguồn và người duyệt. Fixture test không đưa vào firmware production.
- 2026-12-09: Progress ghi một blob NVS sau câu đúng, chỉ cập nhật RAM khi write thành công. Nếu blob corrupt thì chặn khởi tạo thay vì reset ngầm.
- 2026-12-09: Audio WAV chỉ chấp nhận PCM16 mono 16 kHz, tối đa 30 giây/file, mỗi tick phát tối đa 512 byte. Kết quả hardware và độ trễ phải đo trước khi gọi non-blocking đã nghiệm thu.
- 2026-12-09: Sketch chẩn đoán riêng dùng `bb-diag-v1` cho NVS, file Wi-Fi private gitignored; không thêm chế độ vượt PIN vào production. Resource report production chỉ có khi build với `BB_ENABLE_DIAGNOSTICS`.
- 2026-12-09: Snapshot chord tại cạnh nhấn Gửi thô, nhưng chỉ công nhận sau debounce Gửi. Như vậy thả chấm trong 35 ms debounce không biến chord thành empty double.
- 2026-12-09: Mỗi mapping chữ có source/page/reviewer/status riêng; validator ngăn đưa một mask chưa có chứng cứ vào header production.
- 2026-12-09: Wi-Fi thiếu profile là offline hợp lệ; profile trong một blob NVS không mã hóa, chỉ API SETTINGS sau PIN mới được phép ghi. Chưa có UI provisioning nên không mở lối Serial không xác thực. Backoff tối đa 60 s, không chờ kết nối để học.
- 2026-12-09: Backend nền dùng SQLite WAL và Bearer token riêng cho device/admin. Provider mặc định là mock, trả `MOCK_ACCEPTED`; webhook OA thật trả 503 cho đến khi có validator theo tài liệu chính thức và credentials. Tin ở trạng thái `SUBMITTING` khi worker khởi động lại chuyển `UNKNOWN` để tránh gửi trùng khi kết quả OA không rõ.
- 2026-12-09: Docker Compose chỉ bind API ở 127.0.0.1 và lọc build context bằng `.dockerignore`. Chưa công bố dịch vụ hoặc coi mock là nghiệm thu Zalo.
- 2026-12-10: Mặc định PROFILE_STANDALONE_NO_MIC; FullWithMic giữ chân nhưng cũng disable RX/wake/STT đến khi có module và kiểm thử. SPI microSD tiếp tục ở GPIO10–13, không dùng USB OTG.
- 2026-12-10: Chép 29 chữ và 5 dấu thanh từ trang PDF 4 của Thông tư 15/2019 vào SOURCE_VERIFIED. Chỉ INSTRUCTOR_APPROVED mới mở production; SourceVerifiedDev là build thử rõ nhãn. Quy tắc dấu `qu`/`gi` cần codec và duyệt riêng.
- 2026-12-10: StorageManager giữ SPI mount, kiểm path/size và SHA256 dataset/bài học khi đọc; WAV stream 512 byte/tick. SHA không phải chữ ký số. Gói SD tự động có production_ready=false tới khi duyệt nội dung và nghe WAV.
- 2026-12-10: Production `SdLessonCatalog` so mapping SD với mapping `INSTRUCTOR_APPROVED` được chốt trong firmware image; trạng thái sửa được trên thẻ không thể tự nâng quyền nội dung. SourceVerifiedDev cho phép thử có chủ ý và không là profile production.
- 2026-12-10: Progress của SourceVerifiedDev dùng namespace NVS `bb-progress-dev`, tách khỏi `braille-vn-v1` của production; PIN vẫn dùng namespace production. Không tự di chuyển tiến độ thử sang production.
- 2026-12-10: Piper vi_VN-vais1000-medium tạo WAV trên máy phát triển, model SHA256 cố định và nguồn giọng ghi trong CONTENT_AUTHORING. Không đưa model/credential vào firmware hoặc SD.
- 2026-12-10: MessageComposer chỉ soạn nháp và chốt confirmation; firmware chưa gửi vì chưa có contact, TTS review và HTTPS. Không cấp quyền send qua double Submit, AI, voice hoặc lock transition.
- 2026-12-10: Giữ Piper vi_VN-vais1000-medium, không dùng endpoint Google Translate. Benchmark chữ thường/hoa và tên 17 phụ âm từ giáo trình tiếng Việt Đại học Thành Đô; chọn tạm tên chữ nguồn cho phụ âm và ký tự thường cho nguyên âm ở 0,72, chưa coi đúng cách phát âm khi chưa nghe. WAV dạy chữ ghép 600 ms zero và chấm nguồn; các lời khác 0,81.
- 2026-12-10: Gói SD audio mới tăng `package_version` lên 2, giữ `firmware_schema=1`; StorageManager đọc bản 1/2. `production_ready=false` không thay đổi.
- 2026-12-10: Phase A dùng cửa cấu hình USB Serial chỉ sau PIN vật lý và giữ Gửi ở HOME, hạn 60 s; không echo payload. Đây là nguyên mẫu có giới hạn: cáp/host và NVS chưa mã hóa; chưa gọi là provisioning bảo mật production.
- 2026-12-10: Phase B bắt đầu với worker GET `/health` qua HTTPS, CA PEM đã parse trong NVS, yêu cầu đồng hồ hợp lệ và timeout 3 giây. Worker chỉ lấy profile lúc boot, cấu hình backend mới cần reboot; chưa xử lý nội dung riêng tư hay gửi tin.
# Quyết định 2026-12-10 — gTTS chỉ dùng để thử tài nguyên tĩnh

gTTS 2.5.4 tạo MP3 thử nghiệm từ `lang=vi` với cache riêng cho provider. Không đưa gTTS vào firmware hoặc backend TTS động vì thư viện dựa trên giao diện Google Translate không chính thức. Chỉ thay gói âm sau khi người dùng nghe duyệt và xác minh quyền phân phối; Google Cloud TTS là phương án API chính thức cần credentials/chi phí được phép.

# Quyết định 2026-12-10 — số đếm inbox chỉ khi PIN mở

Firmware dùng endpoint `/v1/inbox/unread-count` có Bearer token thay vì `/health` public để chứng minh xác thực thiết bị. Phản hồi chỉ có số đếm, parser cố định ≤128 byte, xóa khi khóa; nội dung tin nhắn cần thiết kế riêng với ranh giới PIN và ACK.

## Revision 6 — 2026-12-12

Prompt phần cứng mới thay các đề xuất GPIO cũ: D1–D6=39/40/41/42/2/1, chức năng=6/7/8, SD CS/MISO/MOSI/SCK=9/10/11/12, OLED SDA/SCL=4/5, ampli WS/DIN/BCLK=16/17/18, LED15 tùy chọn; mic 14/21/47 chỉ dự trữ. Quyết định tốc độ SD ban đầu 4 MHz, I2C 100 kHz. Chưa chuyển gTTS staging vào audio active vì chưa duyệt nghe và quyền. Gói SD gTTS phát triển riêng giữ `production_ready=false`; checksum chỉ kiểm toàn vẹn, không xác thực nguồn. Phần lịch sử về GPIO48 không còn áp dụng.


## GPIO Revision 9 checkpoint — 2026-12-20

Current wiring and centralized configuration: D1–D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRC→GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1→GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.

## Quyết định checkpoint COM7 — 2026-12-21

COM7 thay COM9 cho tiếp tục chẩn đoán dựa trên PnP CH340 ID `USB\\VID_1A86&PID_55D3\\5B3E035953`; enumeration/open không chứng minh giao tiếp ESP32. Probe help/status nhận 0 byte, reset capture 0 byte và close error; giữ firmware/reset status chưa xác minh. Không flash, không peripheral tests trước khi biết diagnostic đang chạy. Artifact R9.2 chỉ được xem xét app-only sau fresh live preflight, xác minh rollback và phê duyệt rõ phạm vi ghi. USB máy tính là nguồn hiện tại, HW-131 không cấp ESP32.

## R9.2 app-only preflight decision — 2026-12-21

Fresh live evidence confirms current bootloader and diagnostic image are DIO/80 MHz IDF5.5.5, physical flash 16 MiB, and partition/OTA data match the verified backup. Proposed write is app0 only. Keep user approval as a final gate; preflight and previous conditional authorization do not execute flash writes. No reset or write occurred in this preflight.

## Quyết định diagnostic tích hợp R9.3 — 2026-12-21

Tách IntegrationDiagnostics R9.3 khỏi HardwareDiagnostics R9.2; giữ nguyên Master, artifact R9.2, legacy và gTTS. Dùng centralized R9.2 GPIO, không bật nút với dây GPIO47/48/45 hiện được xác nhận vì source yêu cầu 15/16/17. Không thay GPIO. BOARD_ONLY startup; peripheral activation yêu cầu confirm; I2S tone hữu hạn chạy task riêng; collector giữ raw UART và summary telemetry. Nạp app-only chỉ sau safety/mapping gate, live preflight và phê duyệt riêng.

## Quyết định Native USB cho diagnostic phát triển — 2026-12-22

Giữ R9.3 UART0 nguyên vẹn làm artifact dự phòng; build R9.3-USB riêng bằng menu options chính thức của Core 3.3.11: `USBMode=hwcdc`, `CDCOnBoot=cdc`. Chỉ transport Serial thay đổi; GPIO và logic chẩn đoán giữ nguyên. Không dùng UART diagnostic cho Native USB verification. App-only write R9.3-USB cần phê duyệt riêng; không tác động bootloader, partition, NVS, OTA metadata hoặc eFuse.
## I2S no-audio root-cause review — SD_MODE and slot selection (2026-12-22)

No hardware/code changes in this review. The installed R9.3-USB tone path calls `I2SClass::begin(I2S_MODE_STD, 16 kHz, PCM16, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_BOTH)` and writes one mono sine sample stream. Arduino ESP32 Core 3.3.11 source/docs state TX mono + `I2S_STD_SLOT_BOTH` transmits the mono source to both wire slots. The legacy `AudioPlayer.h` and legacy `SD_WAV_I2S_Test.ino` use the same mono/BOTH configuration. The separate legacy stereo-only test explicitly interleaves left/right samples at peak 9000 and different legacy pins; it does not imply the present R9.2 mapping or amplitude should change. R9.3 peak PCM amplitude 900 is one tenth of that legacy tone test (20 dB lower in sample amplitude), so a quiet/unheard result does not alone prove a channel-format fault.

The official MAX98357A/MAX98357B datasheet specifies an internal 100 kΩ ±8% pulldown on SD_MODE; low SD_MODE shuts the output down. SD_MODE also selects channel: direct HIGH selects left, a ~210.2 kΩ pull-up to 3.3 V selects right, and a ~634 kΩ pull-up selects the left/right average; those resistor recommendations are for the IC’s reference circuit and must not be applied blindly to an unidentified breakout. Since the user reports breakout `SD` is unwired, shutdown is a strong candidate if the breakout has no external pull-up. Actual breakout pull network/model is NOT VERIFIED. GAIN unwired was intentionally left at board default and must remain unchanged. Do not connect SD to 5 V.

Before a new acoustic test, obtain the breakout model/schematic or a clear photo of its top/bottom silk and components (power off before moving/handling wires). Confirm whether `SD` is the IC SD_MODE pin and whether a board-level pull-up/down is present. Only after that evidence should a safe control level be chosen. The current diagnostic already duplicates mono into both slots, so no stereo-source firmware change is justified by channel selection alone. Keep the current 900 amplitude; do not increase arbitrarily. Current run evidence still stands: software I2S init/write and resource recovery PASS; user-heard acoustic output NOT HEARD; no root cause confirmed; no 5/10-minute stability acceptance; buttons+I2S press concurrency NOT RUN. Source: Analog Devices MAX98357A/MAX98357B datasheet (SD_MODE sections, pp. 15–17), Arduino ESP32 Core 3.3.11 ESP_I2S implementation and Arduino I2S documentation. `production_ready=false`.
