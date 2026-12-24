# BrailleBuddy JP — Test + Full Code Pack

Gói này tách dự án thành 4 phần độc lập để debug phần cứng và chạy 2 kiến trúc audio khác nhau.

## 1) Test từng nút
- `01_button_test/ButtonTest_PC_Audio_Wiring/`: pin theo bản dùng audio trên máy tính.
- `01_button_test/ButtonTest_SD_I2S_Wiring/`: pin theo bản dùng SD + I2S.
- Mỗi lần nhấn/thả, Serial Monitor in đúng tên nút và GPIO.
- Có đủ 6 nút Braille + Study + Practice + Submit.

## 2) Test audio riêng
- `02_audio_test/PC_Speaker_Test.py`: test loa máy tính bằng WAV hoặc beep, không cần ESP32.
- `02_audio_test/I2S_Stereo_Speaker_Test/`: test MAX98357/I2S không cần SD. Gõ `l`, `r`, `b` trên Serial để test Left, Right, Both.
- `02_audio_test/SD_WAV_I2S_Test/`: test riêng chuỗi SD -> WAV -> I2S -> MAX98357 bằng `/audio/test.wav`.

## 3) Code hoàn chỉnh — máy tính thay loa + SD
- `03_full_pc_audio/`
- Firmware giữ logic Study/Practice/FIX4.
- ESP32 chỉ gửi đường dẫn WAV qua Serial; Python trên Windows tìm và phát WAV.
- `check_audio_files.py` kiểm tra toàn bộ catalog audio, gồm `switch_study.wav` và `switch_practice.wav`.

## 4) Code hoàn chỉnh — SD + I2S
- `04_full_sd_i2s/`
- Không cần Python/PC để phát âm thanh.
- WAV được đọc trực tiếp từ microSD và stream PCM sang MAX98357 qua I2S.
- Hỗ trợ PCM WAV 16-bit mono hoặc stereo.

## Pin profile bản PC audio
- Braille D1..D6: GPIO 4, 5, 6, 7, 15, 16
- Practice: GPIO 8
- Study: GPIO 18
- Submit: GPIO 17

## Pin profile bản SD + I2S
Các chân audio 8/17/18 không thể đồng thời làm nút, nên bản SD/I2S dùng profile riêng:
- Braille D1..D6: GPIO 39, 40, 41, 42, 2, 1
- Study: GPIO 4
- Practice: GPIO 5
- Submit: GPIO 48
- I2S BCLK: GPIO 18
- I2S LRCK/WS: GPIO 8
- I2S DOUT: GPIO 17
- microSD SCK: GPIO 12
- microSD MISO: GPIO 13
- microSD MOSI: GPIO 11
- microSD CS: GPIO 10

Nếu dây thực tế của Study/Practice hoặc SD khác, chỉ sửa các hằng số trong `BrailleConfig.h` trước khi upload.

## Định dạng WAV cho bản SD/I2S
Khuyến nghị: PCM signed 16-bit little-endian, mono, 16000 Hz. Code cũng nhận PCM 16-bit stereo và tự đổi sample rate I2S theo header WAV.

## Arduino core
Bản SD/I2S dùng API `ESP_I2S.h` của Arduino-ESP32 hiện hành. Chọn board ESP32-S3 và core Arduino-ESP32 3.x.
