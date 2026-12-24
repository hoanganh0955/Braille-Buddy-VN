# Braille Buddy VN

Thiết bị giúp người khiếm thị học chữ nổi tiếng Việt, luyện tập và nhắn tin Zalo bằng sáu nút chấm và giọng đọc, chạy trên ESP32-S3.

> **Bản thử nghiệm, chưa nghiệm thu** (`production_ready=false`). Bảng ký hiệu đã đối chiếu với Thông tư 15/2019/TT-BGDĐT nhưng chưa có giáo viên chữ nổi duyệt.

| Thư mục | Nội dung |
| --- | --- |
| `firmware/` | Mã nguồn cho ESP32-S3; file chính là `BrailleBuddyVN/BrailleBuddyVN.ino` |
| `sdcard_gtts_dev_v5/` | Bài học và 99 tệp âm thanh cho thẻ microSD |
| `backend/` | Máy chủ nhắn tin (FastAPI, SQLite, Zalo Bot) |
| `tools/` | Build firmware, chạy máy chủ, nạp Wi-Fi và cấu hình máy chủ vào thiết bị |

**Mục lục**

- [Cài đặt từ đầu](#cài-đặt-từ-đầu): [1. Công cụ](#1-cài-công-cụ-và-tải-repo) · [2. Nối dây](#2-nối-dây) · [3. Thẻ microSD](#3-chép-thẻ-microsd) · [4. Firmware](#4-build-và-nạp-firmware) · [5. PIN](#5-bật-máy-và-đặt-pin) · [6. Bot Zalo](#6-tạo-bot-zalo) · [7. Máy chủ](#7-cài-máy-chủ) · [8. Kết nối thiết bị](#8-kết-nối-thiết-bị) · [9. Duyệt người nhắn](#9-chạy-máy-chủ-và-duyệt-người-nhắn)
- [Cách dùng thiết bị](#cách-dùng-thiết-bị)
- [Xử lý sự cố](#xử-lý-sự-cố)
- [Riêng tư và bảo mật](#riêng-tư-và-bảo-mật)

## Cài đặt từ đầu

| Bạn muốn | Làm các bước |
| --- | --- |
| Lắp một thiết bị mới | 1 đến 9 |
| Chỉ học và luyện tập, không nhắn tin | 1 đến 5 |
| Thiết bị đã chạy, chuyển máy chủ sang máy tính khác | 1, 7, 8, 9 |

Cần máy tính Windows. Các lệnh chạy trong PowerShell, tại thư mục gốc của repo.

### 1. Cài công cụ và tải repo

```powershell
winget install Git.Git
winget install astral-sh.uv
winget install Gyan.FFmpeg
winget install ArduinoSA.IDE.stable   # chỉ cần khi build firmware
```

Đóng rồi mở lại PowerShell, sau đó tải repo. Repo riêng tư nên cần đăng nhập GitHub bằng tài khoản được mời.

```powershell
git clone https://github.com/hoanganh0955/Braille-Buddy-VN.git
cd Braille-Buddy-VN
```

### 2. Nối dây

GPIO Revision 9.2; nguồn chuẩn là [firmware/BrailleConfig.h](firmware/BrailleConfig.h).

| Linh kiện | Chân ESP32-S3 | Nguồn |
| --- | --- | --- |
| Nút chấm 1, 2, 3, 4, 5, 6 | 39, 40, 41, 42, 2, 1 | Chân còn lại nối GND |
| Nút Study, Practice, Submit | 15, 16, 17 | Chân còn lại nối GND |
| OLED SDA, SCL | 4, 5 | 3V3 của HW-131 |
| microSD (HW-125) CS, SCK, MOSI, MISO | 9, 10, 11, 12 | 5V của HW-131 |
| MAX98357A DIN, BCLK, LRC | 18, 8, 6 | VIN: 5V, SD: 3V3 của HW-131 |
| LED: chân dương qua điện trở 1 kΩ | 7 | Chân âm nối GND |

- ESP32 lấy điện qua cổng Type-C, HW-131 chỉ nuôi các linh kiện. GND nối chung, **không nối 5V của HW-131 vào 5V/VIN của ESP32**.
- **Ngắt USB và mọi nguồn khác trước khi đổi dây.** Ngắt điện ngay nếu có mùi khét hoặc linh kiện nóng bất thường.
- Không dùng GPIO 3, 35–38, 45, 48.
- **Không nuôi ESP32 bằng pin 9V qua HW-131:** đã thử, ESP32 kẹt khi khởi động.

### 3. Chép thẻ microSD

Dùng thẻ định dạng FAT32. Chép **toàn bộ nội dung bên trong** `sdcard_gtts_dev_v5/` vào thư mục gốc của thẻ, sao cho thư mục `audio` và file `manifest.json` nằm ngay ở gốc thẻ. Tắt nguồn trước khi lắp hoặc tháo thẻ. Thiếu thẻ, thiết bị không đọc bài được.

Giọng đọc tạo bằng gTTS, quyền sử dụng khi phát hành chưa được xác nhận.

### 4. Build và nạp firmware

Thiết bị đã có firmware thì bỏ qua bước này; đổi máy tính không cần nạp lại.

**Chuẩn bị Arduino IDE:** mở IDE ít nhất một lần, thêm địa chỉ `https://espressif.github.io/arduino-esp32/package_esp32_index.json` vào **File → Preferences → Additional boards manager URLs**, rồi cài:

- Boards Manager: **esp32** của Espressif, phiên bản **3.3.11**
- Library Manager: **Adafruit SSD1306** 2.5.17, **Adafruit GFX** 1.12.6, **Adafruit BusIO** 1.17.4

**Build** (không nạp vào board):

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_master_usb.ps1
```

**Chuẩn bị nạp:** nối board bằng cáp USB truyền được dữ liệu, xem số cổng trong Device Manager và thay vào `COM10`. Lệnh cuối phải báo ESP32-S3 và flash 16MB.

```powershell
$port = "COM10"
$esptool = "$env:LOCALAPPDATA\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe"
$app = "hardware\diagnostics\artifacts\BrailleBuddyVN_Master_USB_SourceVerifiedDev.bin"
& $esptool --port $port flash-id
```

#### Cập nhật thiết bị đang dùng

Chỉ ghi phần ứng dụng, để giữ PIN, Wi-Fi và tiến độ học. Trước hết, đọc bảng phân vùng trên board:

```powershell
& $esptool --port $port read-flash 0x8000 0xC00 "$env:TEMP\bb_partitions.bin"
(Get-FileHash "$env:TEMP\bb_partitions.bin").Hash -eq "148B959CBFF1C38AA8E1D5C0BA9D612C54997B945E56A63F41223EEF650653A1"
```

Chỉ làm tiếp nếu kết quả là `True`:

```powershell
& $esptool --port $port write-flash 0x10000 $app
& $esptool --port $port verify-flash 0x10000 $app
```

**Không bấm Upload trong Arduino IDE và không dùng `erase-flash`** với thiết bị đang dùng: các cách đó ghi cả bootloader, bảng phân vùng hoặc xóa dữ liệu đã lưu.

#### Nạp lần đầu cho board mới

> **Chưa được thử trên board trắng.** Địa chỉ dưới đây lấy từ kết quả build của Arduino. Lệnh này ghi đè bootloader và bảng phân vùng, nên không dùng cho thiết bị đang có dữ liệu.

```powershell
$b = ".arduino-build-master-usb"
& $esptool --port $port write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB 0x0 "$b\BrailleBuddyVN.ino.bootloader.bin" 0x8000 "$b\BrailleBuddyVN.ino.partitions.bin" 0xe000 "$b\boot_app0.bin" 0x10000 "$b\BrailleBuddyVN.ino.bin"
```

Nếu không kết nối được, giữ nút **BOOT**, bấm rồi thả **RST**, thả **BOOT** và chạy lại lệnh. Nạp xong, rút cáp rồi cắm lại.

### 5. Bật máy và đặt PIN

1. Cắm USB vào ESP32 trước, rồi bật HW-131. Khi tắt thì làm ngược lại.
2. Lần đầu, nhập PIN mới gồm sáu chữ số, rồi nhập lại để xác nhận. Mỗi chữ số là một ô Braille: **giữ các chấm, bấm Submit, rồi thả tay**.

| Số | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 0 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Chấm | 1 | 1-2 | 1-4 | 1-4-5 | 1-5 | 1-2-4 | 1-2-4-5 | 1-2-5 | 2-4 | 2-4-5 |

Đến đây đã học và luyện tập được, không cần mạng. Các bước sau chỉ dành cho nhắn tin.

### 6. Tạo bot Zalo

1. Trong Zalo trên điện thoại, tìm Official Account **Zalo Bot Manager** (hoặc vào từ [bot.zaloplatforms.com](https://bot.zaloplatforms.com)) và bấm **Tạo bot**.
2. Đặt tên bắt đầu bằng chữ "Bot", ví dụ `Bot Braille Buddy`.
3. Zalo gửi **Bot Token** qua tin nhắn. Token giống như mật khẩu của bot: không gửi cho ai, không chụp màn hình, không đưa vào repo.

Tên nút có thể khác theo phiên bản Zalo. Nếu đã có bot thì dùng lại token cũ, và **tắt máy chủ ở máy cũ**: hai máy cùng nhận tin của một bot sẽ lấy mất tin của nhau.

### 7. Cài máy chủ

**Mở tường lửa:** chạy một lần trong PowerShell có quyền quản trị.

```powershell
New-NetFirewallRule -DisplayName "BrailleBuddy" -Direction Inbound -Protocol TCP -LocalPort 8443 -RemoteAddress LocalSubnet -Action Allow
```

**Nối máy tính vào đúng mạng sẽ dùng**, rồi chạy:

```powershell
# Lệnh rút gọn; chạy lại dòng này mỗi khi mở cửa sổ PowerShell mới
$py = "run --no-project --python 3.13 --with fastapi --with uvicorn --with cryptography --with gTTS==2.5.4 python tools/lan_backend.py".Split(" ")

# Tạo chứng chỉ và token cho thiết bị
uv @py init

# Lưu Bot Token, mã hóa theo tài khoản Windows
powershell -ExecutionPolicy Bypass -File tools\set_zalo_token.ps1
```

Dữ liệu nằm trong `%LOCALAPPDATA%\BrailleBuddyVN\lan-backend`, ngoài repo. Nếu báo `refusing a non-private address` vì router dùng dải địa chỉ lạ, thêm `--allow-unusual-address` vào cả lệnh `init` và `serve`.

### 8. Kết nối thiết bị

Thiết bị chỉ dùng Wi-Fi **2.4 GHz**, phải chung mạng nội bộ với máy tính, và mạng cần có Internet. Wi-Fi trường học hoặc quán thường chặn các thiết bị liên lạc với nhau; khi đó hãy dùng điểm phát sóng của điện thoại.

Nối USB, thay `COM10` bằng cổng của bạn, rồi làm lần lượt với từng lệnh:

```powershell
powershell -ExecutionPolicy Bypass -File tools\provision_wifi.ps1 -Port COM10
powershell -ExecutionPolicy Bypass -File tools\provision_backend.ps1 -Port COM10
```

1. Chạy lệnh **trước**.
2. Trên thiết bị, đăng nhập rồi giữ Submit 2 giây ở trang chủ để vào Cài đặt. Thiết bị nhận dữ liệu trong 60 giây.
3. Giữ Practice 2 giây để thoát Cài đặt, rồi làm lại với lệnh thứ hai.

Xong cả hai thì khởi động lại thiết bị.

### 9. Chạy máy chủ và duyệt người nhắn

```powershell
uv @py serve --zalo --zalo-send
```

Giữ cửa sổ này mở, nhấn `Ctrl+C` để dừng. `--zalo` nhận tin thật; `--zalo-send` gửi tin thật sau khi người dùng xác nhận trên thiết bị. Bỏ cả hai để chạy thử không cần Zalo.

**Mời người mới:** mở chat với bot, dùng menu ba chấm để chia sẻ bot hoặc lấy mã QR; hoặc sao chép link chat trong phần Thông tin của **Zalo Bot Creator**. Chỉ gửi link hoặc mã QR, không gửi token.

Khi họ nhắn tin đầu tiên, cửa sổ máy chủ hiện `CHO DUYET: <mã> | <tên>`. Mở cửa sổ PowerShell thứ hai tại thư mục repo, chạy lại dòng `$py = ...`, rồi:

```powershell
uv @py contacts                                   # xem danh sách và nội dung tin đang chờ
uv @py allow zalo-xxxx                            # duyệt một người
uv @py allow zalo-group-xxxx --name "Nhóm lớp"    # duyệt và đặt tên một nhóm
```

Duyệt xong, các tin đang chờ được chuyển tới thiết bị. Mỗi người giữ tối đa 3 tin chờ, trong 7 ngày. Tên Zalo do người dùng tự đặt, nên hãy đọc nội dung trước khi duyệt. Nhóm chat chưa được kiểm thử đầy đủ; bot chỉ nhận tin nhóm có tag bot hoặc trả lời tin của bot.

**Kiểm tra không cần Zalo:** khi máy chủ đang chạy, `uv @py message "Xin chào"` tạo một tin thử; `Unread` trên thiết bị phải tăng.

## Cách dùng thiết bị

**Bấm** là nhấn rồi thả ngay, **giữ** là khoảng 2 giây. Để gõ một ô Braille, giữ các chấm rồi bấm Submit.

| Đang ở | Study | Practice | Submit |
| --- | --- | --- | --- |
| Trang chủ | Vào Học | Vào Luyện tập | Bấm hai lần: Tin nhắn. Giữ: Cài đặt |
| Học | Bấm: nghe lại. Giữ: chọn bài | Giữ: về trang chủ | Kèm chấm: trả lời |
| Luyện tập | Bấm: chuyển sang Học | Bấm: nghe lại. Giữ: về trang chủ | Kèm chấm: trả lời |
| Tin nhắn, bản nháp trống | Bấm: nghe tin. Giữ: chọn người nhận | Bấm: tin kế tiếp. Giữ: thoát | Kèm chấm: gõ chữ |
| Chọn người nhận | Bấm: người kế tiếp | Bấm: người trước. Giữ: hủy | Bấm: chọn |
| Đang soạn | Bấm: nghe bản nháp. Giữ: xóa ký tự cuối | Bấm: dấu cách. Giữ: thoát, giữ bản nháp | Kèm chấm: gõ chữ. Giữ: nghe lại để gửi |
| Chờ xác nhận gửi | Bấm: đổi người nhận. Giữ: xóa bản nháp | Giữ: hủy gửi | Bấm: gửi |

- **Đổi PIN:** trong Cài đặt, giữ Study.
- **Quên PIN:** ở màn hình đăng nhập, giữ cả ba nút lệnh 10 giây, nghe hết cảnh báo rồi thả, sau đó giữ lại cả ba nút 3 giây. Wi-Fi và tiến độ được giữ; kết nối máy chủ và bản nháp bị xóa, nên cần chạy lại `provision_backend.ps1`.
- **Tự khóa** sau 2 phút không thao tác; màn hình tắt sau 1 phút, lần bấm đầu tiên chỉ để đánh thức.
- **Chưa có:** số, dấu câu và chữ hoa trong tin nhắn; micro và gọi điện.

### Bảng chữ cái

| Chữ | Chấm | Chữ | Chấm | Chữ | Chấm |
| --- | --- | --- | --- | --- | --- |
| a | 1 | h | 1-2-5 | q | 1-2-3-4-5 |
| ă | 3-4-5 | i | 2-4 | r | 1-2-3-5 |
| â | 1-6 | k | 1-3 | s | 2-3-4 |
| b | 1-2 | l | 1-2-3 | t | 2-3-4-5 |
| c | 1-4 | m | 1-3-4 | u | 1-3-6 |
| d | 1-4-5 | n | 1-3-4-5 | ư | 1-2-5-6 |
| đ | 2-3-4-6 | o | 1-3-5 | v | 1-2-3-6 |
| e | 1-5 | ô | 1-4-5-6 | x | 1-3-4-6 |
| ê | 1-2-6 | ơ | 2-4-6 | y | 1-3-4-5-6 |
| g | 1-2-4-5 | p | 1-2-3-4 | | |

**Dấu thanh** gõ sau phụ âm đầu, trước phần vần: huyền 5-6, sắc 3-5, hỏi 2-6, ngã 3-6, nặng 6. Ví dụ "chào": c, h, huyền, a, o.

## Xử lý sự cố

| Hiện tượng | Cách xử lý |
| --- | --- |
| Máy tính không thấy cổng COM | Cắm lại, thử cổng khác hoặc cáp truyền được dữ liệu; cáp chỉ để sạc sẽ không hiện cổng |
| Script báo cổng đang bận | Đóng Serial Monitor hoặc chương trình khác đang dùng cổng |
| Màn hình tối | Bấm một nút để đánh thức; kiểm tra HW-131 đã bật |
| Màn hình hiện `ERROR`, loa im | Tắt máy, lắp lại thẻ nhớ, kiểm tra dây và nội dung thẻ |
| Báo tổ hợp chưa hợp lệ | Giữ đủ các chấm cho tới khi bấm xong Submit |
| `Wi-Fi: OFF` | Kiểm tra router và băng tần 2.4 GHz; nạp lại Wi-Fi nếu đã đổi mạng |
| Máy chủ báo `The PC address changed` | Chạy lại `init`, `provision_backend.ps1`, khởi động lại thiết bị rồi mở lại máy chủ |
| `Unread` không tăng | Kiểm tra lần lượt: thiết bị đã đăng nhập, Wi-Fi ON, máy chủ đang chạy với `--zalo`, người gửi đã được duyệt, tường lửa đã mở cổng 8443. Sau khi khởi động, chờ khoảng một phút |
| Máy chủ không hiện yêu cầu từ thiết bị | Thiết bị và máy tính chưa chung mạng, tường lửa chưa mở, hoặc Wi-Fi chặn các thiết bị liên lạc với nhau |
| `Zalo Bot error 401` | Token sai hoặc đã đổi: chạy lại `set_zalo_token.ps1`, rồi mở lại máy chủ |
| Có tin nhưng không nghe được | Máy chủ cần Internet và `ffmpeg` để tạo giọng đọc; kiểm tra bằng `ffmpeg -version` |
| `Delivery: UNKNOWN` | Chưa rõ tin đã gửi hay chưa; hỏi người nhận trước khi gửi lại |
| `Delivery: MOCK` | Máy chủ đang chạy không có `--zalo-send`, tin không được gửi thật |

## Riêng tư và bảo mật

- Tên người gửi, tin chữ và bản nháp được gửi tới Google để tạo giọng đọc. Tin thoại thì không. Hãy báo cho người nhắn biết.
- Tin nhắn chữ được lưu không mã hóa trên máy tính chạy máy chủ.
- Bộ nhớ của ESP32 chưa mã hóa, nên người giữ thiết bị có thể đọc được cấu hình đã lưu.
- **Không đưa Bot Token, mật khẩu Wi-Fi hoặc mã PIN vào mã nguồn, thẻ SD hay repo này.**
- Dùng xong trên máy mượn: xóa thư mục `%LOCALAPPDATA%\BrailleBuddyVN` và gỡ quy tắc tường lửa bằng `Remove-NetFirewallRule -DisplayName "BrailleBuddy"` (cần quyền quản trị).
