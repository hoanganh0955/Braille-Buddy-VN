# BrailleBuddy JP PC Audio v9

Đây là bản tạm thời không dùng MAX98357A/I2S, microSD hoặc LittleFS. ESP32 giữ
nguyên logic Study, Practice, chọn bài, phát lại theo ngữ cảnh, kiểm tra Braille
và lưu tiến độ. Khi cần phát âm thanh, ESP32 gửi đường dẫn WAV qua cổng Serial;
`braille_cli.py` phát file bằng loa laptop rồi báo hoàn tất cho ESP32.

Các thay đổi chính của v9:

Các sửa lỗi bổ sung trong bản FIX3 này:

- **Mỗi lần mở lại CLI là một PC session mới.** Python xóa dữ liệu Serial cũ
  đang chờ ở phía PC rồi gửi `pc_session_start` trước khi reader bắt đầu.
  Firmware hủy request WAV còn sót từ CLI trước, đưa state về `HOME` và đặt
  `selectedLesson = 1`, nhưng **không xóa learned progress**. Đây là sửa lỗi
  mở lại CLI vẫn phát/loop `lesson10_title.wav` của phiên trước.
- Nếu CLI bị đóng giữa lúc ESP32 đang chờ một WAV, `pc_session_start` có thể
  ngắt trực tiếp blocking playback thay vì để state cũ tiếp tục sau reconnect.
- `*_intro.wav` được tính lại từ đầu cho mỗi PC session; trong cùng session,
  mọi lần đổi mode sau lần đầu dùng `switch_study.wav`/`switch_practice.wav`.
- Sau toàn bộ handshake/audio khởi động, firmware xóa các lần nhấn vật lý đã
  bị giữ/tích lũy trong lúc code đang block, đồng bộ lại Study/Practice/Send và
  chỉ arm nút khi cả ba đã HIGH ổn định 250 ms. Điều này xử lý trường hợp ESP32
  vô tình vào `LESSON_SELECT`; triệu chứng điển hình là vừa gõ `practice` đã
  phát `lesson10_title.wav` vì state trước đó đã ở bài 1.
- Các lệnh `study`, `hold_study`, `practice` in state trước khi xử lý, ví dụ
  `[CLI] practice | state=再開方法を選択中`.

- Khi Python nhận `AUDIO|...`/`TONE|...`, CLI trả `audio_started` ngay trước
  khi phát. ESP32 chỉ chờ khoảng 1,8 giây để nhận ACK request; nếu request bị
  hụt thì retry nhanh thay vì có thể đứng 2 x 120 giây (xấp xỉ 4 phút).
- Thời gian chờ kết nối PC lúc boot giảm còn 3 giây; nếu CLI kết nối muộn,
  `AudioPlayer` vẫn tự handshake/retry ở request tiếp theo.
- Nút đang giữ LOW trong lúc boot/kết nối COM bị bỏ qua cho tới khi thả ra,
  tránh biến thành long-press và tự nhảy vào Study sau một khoảng chờ dài.
- Mỗi lần mới vào Study, màn chọn bài luôn reset về bài 1; Study = bài kế,
  Practice = bài trước, Send = xác nhận, quay vòng chính xác trong 1–10.
- Quy tắc audio mode được gom về một chỗ: mode đầu tiên sau boot dùng
  `study_intro.wav` hoặc `practice_intro.wav`; mọi lần chọn mode sau đó dùng
  `switch_study.wav` hoặc `switch_practice.wav`.
- Từ Study bấm Practice luôn đi qua cue Practice trước. Nếu chưa có chữ đã học,
  sau cue mới phát `no_learned_items.wav` thay vì bỏ mất `switch_practice.wav`.
- Ở màn hình quay lại, Practice giờ chọn Practice mode thay vì tự nhảy vào bài
  học trước; nhờ vậy không còn hiện tượng vào thẳng bài 6/7/8/9 theo tiến độ cũ.

**Quan trọng:** bản firmware FIX3 và `braille_cli.py` FIX3 phải được dùng cùng
nhau vì protocol serial có thêm phản hồi `audio_started`.

- Power-on intro chỉ được đánh dấu đã phát sau khi laptop phát thành công.
- NVS lưu riêng trạng thái của cả 48 chữ; học trực tiếp bài phía sau vẫn có thể
  vào Practice ngay sau một đáp án đúng.
- Nút Practice được ghi nhận cả khi đang phát WAV trên laptop.
- Màn hình Next/Repeat chờ 12 giây trước khi tự chuyển bài.
- Practice đếm mọi đáp án sai theo ba mức; sau mức 3 bộ đếm được khóa ở 3.
- Sai lần 3 ưu tiên `wrong_03.wav`, sau đó phát lại nội dung Study của chữ.
- Màn chọn bài luôn bắt đầu từ bài 1 và quay vòng trong bài 1–10.
- Intro chỉ phát khi chọn chế độ lần đầu sau khi khởi động; các
  lần chuyển sau dùng `switch_study.wav` hoặc `switch_practice.wav`.
- Khi CLI kết nối muộn và đã bỏ lỡ yêu cầu AUDIO, firmware tự gửi lại
  yêu cầu thay vì chờ hết timeout dài.

## Phần cứng cần dùng

Chỉ cần ESP32-S3 và 9 nút hiện có. Mỗi nút nối giữa GPIO tương ứng và GND;
firmware sử dụng `INPUT_PULLUP`.

| Chức năng | GPIO |
|---|---:|
| Braille D1 | 4 |
| Braille D2 | 5 |
| Braille D3 | 6 |
| Braille D4 | 7 |
| Braille D5 | 15 |
| Braille D6 | 16 |
| Practice | 8 |
| Study | 18 |
| Send | 17 |

Ma trận nút Braille:

| Cột trái | Cột phải |
|---|---|
| D1 – GPIO4 | D4 – GPIO7 |
| D2 – GPIO5 | D5 – GPIO15 |
| D3 – GPIO6 | D6 – GPIO16 |

Không nối module microSD và MAX98357A trong bản firmware này. GPIO 9, 10, 11,
12, 13, 14 và 21 không được code sử dụng.

## Cấu trúc dự án

```text
BrailleBuddy_JP_PC_Audio_v9/
├── audio/                         WAV nằm trên laptop
│   ├── system/
│   ├── study/
│   ├── lessons/
│   ├── chars/
│   ├── hints/
│   └── practice/
├── code_cpp/BrailleBuddy_JP/      sketch Arduino
│   ├── BrailleBuddy_JP.ino
│   ├── BrailleApp.h
│   ├── BrailleConfig.h
│   ├── BrailleData.h
│   └── AudioPlayer.h
└── code_python/
    ├── braille_cli.py              CLI và trình phát WAV trên Windows
    ├── prepare_audio.py            kiểm tra/chuẩn hóa WAV
    └── requirements.txt
├── start_braille_cli_COM9.bat     mở CLI nhanh trên Windows
└── tests/                          kiểm thử state machine
```

## Chuẩn bị audio trên laptop

Chép các WAV vào thư mục `audio` của dự án theo đúng tên và thư mục con. Bản
này phát WAV trực tiếp trên Windows, không cần chép file vào ESP32 hay thẻ nhớ.
Nên tiếp tục dùng WAV PCM signed 16-bit, mono, 16 kHz để giữ một bộ file chuẩn.

Kiểm tra toàn bộ catalog (cần FFmpeg/ffprobe trong PATH):

```powershell
py .\code_python\prepare_audio.py validate .\audio --ignore-missing
```

## Nạp firmware

1. Mở `code_cpp\BrailleBuddy_JP\BrailleBuddy_JP.ino` bằng Arduino IDE.
2. Chọn đúng bo ESP32-S3 và đúng cổng COM.
3. Nhấn Upload. Không cần Upload LittleFS và không cần nạp audio.
4. Đóng Serial Monitor sau khi nạp để Python có thể giữ cổng COM.

## Chạy CLI và phát âm thanh

Mở PowerShell/CMD tại thư mục gốc dự án:

```powershell
py -m pip install -r .\code_python\requirements.txt
py .\code_python\braille_cli.py --list-ports
py .\code_python\braille_cli.py --port COM9
```

Thay `COM9` bằng cổng thực tế. CLI mặc định lấy audio từ thư mục `audio` cùng
dự án. Nếu audio nằm nơi khác:

```powershell
py .\code_python\braille_cli.py --port COM9 --audio-root "D:\BrailleBuddy_JP_PC_Audio_v9\audio"
```

Bản FIX3 không yêu cầu reset ESP32 chỉ để làm sạch state cũ. Mỗi lần CLI mở cổng,
Python tự gửi `pc_session_start`; firmware đưa giao diện về HOME và Lesson 1
trong khi vẫn giữ nguyên tiến độ đã học. Nếu muốn kiểm tra riêng luồng boot/
Welcome Back thì vẫn có thể nhấn RESET/EN. Nếu một request audio bị hụt, ESP32
retry sau khoảng 1,8 giây thay vì đứng vài phút. Kết nối đúng sẽ thấy:

```text
PC音声との接続を待っています。
PC音声：準備完了
[音声再生] ...\audio\system\power_on_intro.wav
```

CLI tự gửi lại `pc_session_start` + `pc_audio_ready` mỗi khi ESP32 in `PC_AUDIO_WAIT`, vì vậy có
thể nhấn RESET/EN trong khi cửa sổ Python vẫn đang mở mà không cần tắt và
mở lại CLI. Sau khi intro kết thúc, `status` phải hiện
`音声：PC CLI接続済み`; lúc đó ba nút chức năng mới nhận thao tác
theo trạng thái hiện tại.

## Lệnh kiểm thử

```text
help                 danh sách lệnh
status               trạng thái và tiến độ
tone_ok              laptop phát 880 Hz trong 0,5 giây
tone_fail            laptop phát 330 Hz trong 0,5 giây
study                mô phỏng nhấn Study ngắn
hold_study           mô phỏng giữ Study 2 giây
practice             mô phỏng nhấn Practice
replay               phát lại audio theo ngữ cảnh
submit               gửi trạng thái 6 nút Braille hiện tại
mask 0..63           gửi trực tiếp bitmask để kiểm thử
reset_progress       xóa tiến độ đã lưu
```

`status` phải hiện `音声：PC CLI接続済み`. Nếu hiện `PC CLI未接続`, đóng mọi
Serial Monitor, chạy lại Python rồi reset ESP32. Âm lượng được chỉnh bằng âm
lượng Windows/laptop, không còn tham số volume trong firmware.

## Cách hoạt động của âm thanh

ESP32 gửi một trong hai dòng:

```text
AUDIO|/audio/lessons/lesson01_a.wav
TONE|880|500
```

Python phát xong mới trả `audio_done`; nếu thiếu hoặc không mở được WAV, Python
trả `audio_error`. Nhờ vậy luồng bài học không chuyển sang câu kế tiếp trước khi
loa laptop phát xong.

## Kiểm thử bốn luồng chính

1. Chạy CLI, nhập `reset_progress`, sau đó reset ESP32. Power-on intro phải phát;
   reset lần nữa phải phát Welcome Back.
2. Chọn bất kỳ bài nào, nhập đúng một chữ rồi nhấn Practice. Chữ vừa học phải
   xuất hiện trong tập câu hỏi, không cần hoàn thành cả bài.
3. Hoàn thành chữ cuối của một bài. Sau `study_next_or_repeat.wav`, thiết bị chờ
   12 giây; Study ngắn = bài sau, Study giữ 2 giây = học lại bài.
4. Trong Practice, gửi sai liên tiếp: lần 1 phát `wrong_01_xx`; lần 2 phát
   `wrong_02_xx` + hint; lần 3 phát `wrong_03.wav` + nội dung Study của chữ.


## FIX4: logic chuyển mode Study ↔ Practice

Logic chuyển mode được tách khỏi logic chọn lesson:

- Từ HOME chọn Study: `study_intro.wav` → chọn lesson 1–10.
- Từ HOME chọn Practice: `practice_intro.wav` → Practice (nếu đã có ký tự được học).
- Khi **đã thực sự ở Study** (`STUDY_WAIT_INPUT` hoặc màn quyết định cuối lesson),
  bấm Practice: `switch_practice.wav` → thông báo `モード切替：練習` → Practice.
- Khi **đã thực sự ở Practice**, bấm Study: `switch_study.wav` → thông báo
  `モード切替：学習` → quay về Study. Nếu Study trước đó bị tạm dừng để vào
  Practice, thiết bị tiếp tục đúng ký tự Study đang học.
- Riêng màn `LESSON_SELECT`: Study vẫn là lesson kế, Practice vẫn là lesson trước,
  Send xác nhận. Đây là điều hướng lesson, chưa được tính là thao tác đổi mode.
- `status` in thêm `モード：未選択/学習/練習` để kiểm tra state thực tế.
