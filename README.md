# BrailleBuddy VN IoT v2

Firmware ESP32-S3-N16R8 mặc định dùng `PROFILE_STANDALONE_NO_MIC`: 9 nút, microSD **SPI**, I2S loa, OLED, LED, PIN/NVS, Học/Luyện tập và Wi-Fi. GPIO14/21/47 được giữ cho INMP441 sau này. Không có USB OTG storage hoặc VoIP. Backend FastAPI/SQLite hiện là mock; firmware chỉ gọi HTTPS `/v1/inbox/unread-count` có Bearer sau PIN, chưa lấy contact/nội dung inbox hoặc gửi tin.

Nguồn Braille: [Thông tư 15/2019/TT-BGDĐT](https://chinhphu.vn/default.aspx?docid=198030&pageid=27160). `assets/lessons.json` chứa 29 chữ/6 bài ở mức `SOURCE_VERIFIED`, chưa `INSTRUCTOR_APPROVED`. `sdcard/` có 73 WAV Piper tiếng Việt qua kiểm định dạng, nhưng chưa nghe kiểm tra. `sdcard/manifest.json` đặt `production_ready=false`. **Chưa flash hoặc nghiệm thu trên phần cứng.**

Build bằng công cụ đi kèm Arduino IDE/Core ESP32 3.3.11: `powershell -File tools/build_arduino.ps1`. Thêm `-ContentProfile SourceVerifiedDev` chỉ để thử nội dung chưa được giáo viên duyệt. Test host: `powershell -File tools/run_host_tests.ps1`. Kiểm thẻ: `python tools/validate_audio.py --sd-root sdcard` và `python tools/validate_sdcard.py`. Hướng dẫn sao chép FAT32: [SD_DEPLOYMENT.md](docs/SD_DEPLOYMENT.md). Hướng dẫn phần cứng: [HARDWARE_TEST_GUIDE.md](docs/HARDWARE_TEST_GUIDE.md).

GPIO hiện hành là Revision 6: D1–D6 39/40/41/42/2/1, Học/Luyện/Gửi 6/7/8, SD CS/MISO/MOSI/SCK 9/10/11/12, OLED SDA/SCL 4/5, ampli WS/DIN/BCLK 16/17/18. Dây SD/thứ tự ampli và GND hai bàn ngoài còn chờ xác nhận; **chưa nạp board**. `sdcard_gtts_dev/` là gói thử gTTS riêng, chưa được duyệt nghe/quyền và `production_ready=false`; `sdcard/` vẫn giữ âm Piper active.

Xem [trạng thái](docs/IMPLEMENTATION_STATUS.md), [ma trận kiểm thử](docs/TEST_MATRIX.md), [biên bản phần cứng](docs/HARDWARE_VALIDATION_REPORT.md) và [việc tiếp theo](docs/NEXT_STEPS.md). Giữ `legacy/` nguyên bản, không đặt PIN hoặc credentials vào source/thẻ SD.
