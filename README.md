# Braille Buddy VN

Thiết bị giúp người khiếm thị học chữ nổi tiếng Việt, luyện tập và nhắn tin Zalo bằng sáu nút chấm và giọng đọc, chạy trên ESP32-S3.

> **Bản thử nghiệm, chưa nghiệm thu** (`production_ready=false`). Bảng ký hiệu đã đối chiếu với Thông tư 15/2019/TT-BGDĐT nhưng chưa có giáo viên chữ nổi duyệt.

| Thư mục | Nội dung |
| --- | --- |
| `firmware/` | Mã nguồn cho ESP32-S3; file chính là `BrailleBuddyVN/BrailleBuddyVN.ino` |
| `sdcard_gtts_dev_v5/` | Bài học và 99 tệp âm thanh cho thẻ microSD; thiếu thẻ này thiết bị không đọc bài được |
| `backend/` | Máy chủ nhắn tin (FastAPI, SQLite, Zalo Bot) |
| `tools/` | Build firmware, chạy máy chủ, nạp Wi-Fi và cấu hình máy chủ vào thiết bị |

## Nối dây: GPIO Revision 9.2

Nguồn chuẩn là [firmware/BrailleConfig.h](firmware/BrailleConfig.h).

| Linh kiện | Chân ESP32-S3 |
| --- | --- |
| Nút chấm 1, 2, 3, 4, 5, 6 | 39, 40, 41, 42, 2, 1 |
| Nút Study, Practice, Submit | 15, 16, 17 |
| OLED SDA, SCL | 4, 5 |
| microSD (HW-125) CS, SCK, MOSI, MISO | 9, 10, 11, 12 |
| MAX98357A DIN, BCLK, LRC | 18, 8, 6 |
| LED, qua điện trở | 7 |

Nút nối giữa chân GPIO và GND. Không dùng GPIO 3, 35–38, 45, 48.

- ESP32 lấy điện qua cổng Type-C, HW-131 chỉ nuôi các linh kiện. GND nối chung, **không nối hai cực dương với nhau**.
- Bật ESP32 trước rồi mới bật HW-131; khi tắt thì làm ngược lại. Ngắt mọi nguồn trước khi đổi dây.
- **Không nuôi ESP32 bằng pin 9V qua HW-131:** đã thử, ESP32 kẹt khi khởi động.

## Firmware

Cần Windows, Arduino IDE với ESP32 Core 3.3.11 và các thư viện Adafruit SSD1306 2.5.17, Adafruit GFX 1.12.6, Adafruit BusIO 1.17.4. Board: ESP32-S3-N16R8.

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_master_usb.ps1
```

Lệnh này chỉ build và kiểm tra, không nạp vào board. File kết quả nằm trong `hardware\diagnostics\artifacts\`.

**Cập nhật thiết bị đang dùng:** chỉ ghi phần ứng dụng vào `0x10000` bằng `esptool`, sau khi kiểm tra đúng board và bảng phân vùng. Không bấm Upload trong Arduino IDE và không xóa toàn bộ flash: các cách đó ghi đè bootloader, bảng phân vùng hoặc dữ liệu đã lưu.

Chép toàn bộ nội dung `sdcard_gtts_dev_v5/` vào thư mục gốc của thẻ FAT32. Giọng đọc tạo bằng gTTS, quyền sử dụng khi phát hành chưa được xác nhận.

## Máy chủ nhắn tin

Cần `uv` và `ffmpeg`. Máy tính và thiết bị dùng chung mạng nội bộ. Chạy từ thư mục gốc của repo:

```powershell
# 1. Một lần: tạo chứng chỉ, token thiết bị và cơ sở dữ liệu trong %LOCALAPPDATA%
uv run --no-project --python 3.13 --with fastapi --with uvicorn --with cryptography --with gTTS==2.5.4 python tools/lan_backend.py init

# 2. Một lần: lưu Bot Token của Zalo, mã hóa theo tài khoản Windows
powershell -ExecutionPolicy Bypass -File tools\set_zalo_token.ps1

# 3. Chạy máy chủ (Ctrl+C để dừng)
uv run --no-project --python 3.13 --with fastapi --with uvicorn --with cryptography --with gTTS==2.5.4 python tools/lan_backend.py serve --zalo --zalo-send
```

- `--zalo` nhận tin thật; `--zalo-send` gửi tin thật tới người nhận sau khi người dùng xác nhận trên thiết bị. Bỏ hai tùy chọn này để chạy thử không cần Zalo.
- Người nhắn lần đầu phải được duyệt: thay `serve ...` bằng `contacts` để xem danh sách và tin đang chờ, `allow <mã>` để duyệt và chuyển các tin đó tới thiết bị. Tin chờ chỉ nằm trên máy tính, giữ 3 tin gần nhất mỗi người trong 7 ngày. Với nhóm chat, thêm `--name "Nhóm ..."`.
- Nếu báo `refusing a non-private address` vì router dùng dải địa chỉ lạ, thêm `--allow-unusual-address` vào lệnh.
- **Kết nối thiết bị:** nối USB, chạy `tools\provision_wifi.ps1` hoặc `tools\provision_backend.ps1` trước (thêm `-Port COMx` nếu không phải COM10), rồi trên thiết bị đăng nhập và giữ Submit 2 giây ở trang chủ để vào Cài đặt. Làm xong cả hai thì khởi động lại thiết bị.

Tên người gửi, tin chữ và bản nháp được gửi tới Google để tạo giọng đọc. **Không đưa Bot Token, mật khẩu Wi-Fi hoặc mã PIN vào mã nguồn, thẻ SD hay repo này.** Bộ nhớ của ESP32 chưa mã hóa, nên người giữ thiết bị có thể đọc được cấu hình đã lưu.
