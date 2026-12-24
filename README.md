# Braille Buddy VN

Thiết bị giúp người khiếm thị học chữ nổi tiếng Việt, luyện tập và nhắn tin Zalo bằng sáu nút chấm và giọng đọc, chạy trên ESP32-S3.

> **Bản thử nghiệm, chưa nghiệm thu** (`production_ready=false`). Bảng ký hiệu đã đối chiếu với Thông tư 15/2019/TT-BGDĐT nhưng chưa có giáo viên chữ nổi duyệt.

- Hướng dẫn sử dụng: [PDF](docs/Huong_dan_su_dung_Braille_Buddy.pdf) · [Word](docs/Huong_dan_su_dung_Braille_Buddy.docx)
- Trạng thái mới nhất: cuối [docs/SESSION_HANDOFF.md](docs/SESSION_HANDOFF.md)

## Chức năng

- **Học và luyện tập:** 29 chữ cái, 6 bài, lưu tiến độ, không cần mạng.
- **Tin nhắn Zalo qua bot:** nghe tin chữ và tin thoại, chọn người nhận, soạn có dấu thanh, nghe lại rồi mới gửi.
- **Mã PIN 6 số:** tự khóa, đổi mã, đặt lại khi quên mà vẫn giữ Wi-Fi.

Chưa có: số, dấu câu và chữ hoa trong tin nhắn. Tin nhóm Zalo đã có trong máy chủ nhưng chưa kiểm thử thật. Thiết bị không có micro và không gọi điện.

## Nối dây: GPIO Revision 9.2

Nguồn chuẩn là [firmware/BrailleConfig.h](firmware/BrailleConfig.h). Một số tài liệu cũ trong `docs/` còn ghi các revision trước, không dùng để nối dây.

| Linh kiện | Chân ESP32-S3 |
| --- | --- |
| Nút chấm 1, 2, 3, 4, 5, 6 | 39, 40, 41, 42, 2, 1 |
| Nút Study, Practice, Submit | 15, 16, 17 |
| OLED SDA, SCL | 4, 5 |
| microSD (HW-125) CS, SCK, MOSI, MISO | 9, 10, 11, 12 |
| MAX98357A DIN, BCLK, LRC | 18, 8, 6 |
| LED, qua điện trở | 7 |

Nút nối giữa chân GPIO và GND. Không dùng GPIO 3, 35–38, 45, 48.

### Nguồn điện

- ESP32 lấy điện qua cổng Type-C. HW-131 chỉ nuôi các linh kiện. GND nối chung, **không nối hai cực dương với nhau**.
- Bật ESP32 trước rồi mới bật HW-131; khi tắt thì làm ngược lại. Ngắt mọi nguồn trước khi đổi dây.
- **Không nuôi ESP32 bằng pin 9V qua HW-131:** đã thử, ESP32 kẹt khi khởi động và đèn nguồn nhấp nháy. Dùng nguồn 5V từ 2A đang được đề xuất nhưng chưa kiểm thử.

## Build và kiểm thử

Cần Windows, Arduino IDE với ESP32 Core 3.3.11, Python và `g++`. Board: ESP32-S3-N16R8.

```powershell
# Test trên máy tính (C++ và Python)
powershell -ExecutionPolicy Bypass -File tools\run_host_tests.ps1

# Build firmware, không nạp vào board
powershell -ExecutionPolicy Bypass -File tools\build_integration_diagnostics_usb.ps1
powershell -ExecutionPolicy Bypass -File tools\build_master_usb.ps1
```

Lệnh build đầu tạo bảng phân vùng tham chiếu mà lệnh thứ hai dùng để đối chiếu; chỉ cần chạy một lần sau khi tải repo. Quy tắc nạp firmware an toàn nằm trong [AGENTS.md](AGENTS.md).

## Thẻ SD

Gói đang dùng là `sdcard_gtts_dev_v5/` (99 WAV): chép toàn bộ nội dung vào thư mục gốc của thẻ FAT32. Các gói cũ hơn được giữ để quay lại phiên bản trước. Giọng đọc tạo bằng gTTS, quyền sử dụng khi phát hành chưa được xác nhận.

## Máy chủ nhắn tin

`tools/lan_backend.py` chạy máy chủ thử nghiệm trong mạng nội bộ, kết nối với Zalo Bot. Cách nạp Wi-Fi và kết nối máy chủ vào thiết bị: [docs/PROVISIONING.md](docs/PROVISIONING.md).

Tên người gửi, tin chữ và bản nháp được gửi tới Google để tạo giọng đọc. **Không đưa Bot Token, mật khẩu Wi-Fi hoặc mã PIN vào mã nguồn, thẻ SD hay repo này.**

## Cấu trúc

| Thư mục | Nội dung |
| --- | --- |
| `firmware/` | Firmware chính |
| `backend/`, `tools/` | Máy chủ, công cụ build, âm thanh và nạp cấu hình |
| `tests/` | Test chạy trên máy tính |
| `hardware/` | Danh sách linh kiện và firmware chẩn đoán |
| `docs/` | Tài liệu và kết quả kiểm thử |
| `legacy/` | Mã nguồn gốc, giữ nguyên |
