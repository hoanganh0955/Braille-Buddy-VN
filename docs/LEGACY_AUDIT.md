# Audit mã nguồn BrailleBuddy legacy

Nguồn chính: `legacy/BrailleBuddy_Code_Pack_2026-08-31/04_full_sd_i2s/`. Các thử nghiệm 01/02 và bản PC audio 03 chỉ dùng đối chiếu. Không sửa file legacy.

| Phần | Kết luận | Bằng chứng và việc cần làm |
|---|---|---|
| `BrailleConfig.h` | Refactor | Baseline GPIO nút, SPI, I2S TX có thể giữ; thêm OLED, mic, LED, kiểm tra trùng pin và bỏ hằng PC audio. |
| `BrailleData.h` | Thay thế | Chứa kana, 10 bài và đường dẫn WAV tiếng Nhật; không thích hợp cho 29 chữ Việt hoặc luật dấu nhiều ô. |
| `BrailleApp.h` | Refactor lớn | Có sửa lỗi cuối bài trong `continueAfterLesson()`, tiến khi đúng trong `handleStudyCorrect()`, gợi ý sau 1/2/3 lỗi, và snapshot chord trong `updateButtons()`. Tuy nhiên state gắn cứng kana và audio blocking; nút/Serial trộn business logic; NVS `braille-jp-v1` không được migrate sang tiếng Việt. |
| `AudioPlayer.h` bản SD | Refactor lớn | Dùng `SPI`, `SD`, `ESP_I2S.h` (Arduino-ESP32 3.x), hỗ trợ WAV PCM16. `play()` đọc/ghi trong `while (remaining > 0)` và `playTone()` lặp tới hết âm; chỉ tự lấy mẫu nút Practice, có thể bỏ lỡ Study/Submit. Cần queue, bounded chunk/task và không chặn InputManager. |
| `AudioPlayer.h` bản PC | Thay thế runtime | Serial/Python host là dependency vận hành, trái standalone; chỉ giữ làm debug/test. |
| `01_button_test` | Tái dùng kiểm thử | Có wiring/debounce cơ bản; có `delay(800)` khởi động, không có double/chord snapshot/PIN context. |
| `02_audio_test` | Tái dùng chẩn đoán | I2S TX/SD WAV để thử dây; chưa phải kiến trúc audio non-blocking. `PC_Speaker_Test.py` không dùng runtime. |
| `03_full_pc_audio` | Tài liệu tham chiếu | Chứa các sửa lỗi state trước đây nhưng phụ thuộc PC audio. Không nhập logic Serial command vào production. |
| Python CLI/prepare/check | Refactor tools | Có thể giữ thao tác chuyển/kiểm WAV; cần catalog tiếng Việt, PCM16 mono 16 kHz và xác nhận đủ file. Không dùng CLI trong đường vận hành. |

Các lỗi đã biết trong legacy được xử lý cục bộ bằng `continueAfterLesson`, `handleStudyCorrect`, nhánh chuyển mode, `disarmPhysicalButtons`, snapshot trong `updateButtons`. Các nhánh đó phụ thuộc state và thứ tự audio của bản Nhật; cần regression mới, không coi là bảo đảm v2. Legacy `update()` bỏ qua `updateButtons()` khi audio busy, nhưng `play()` lại blocking, nên nhấn nút vẫn có thể mất. NVS dùng nhiều khóa riêng, cần kiểm tra mất điện/partial write. `readBrailleMask` và sampler trong playback có thể bất đồng thời điểm. GPIO48 có thể xung đột LED tích hợp board. SPI SD và I2S TX trên chân khác nhau nhưng mic RX chưa tồn tại ở baseline. `ESP_I2S.h` cần xác minh với Arduino-ESP32 3.x trên toolchain thật. Chưa quan sát bộ nhớ trên thiết bị; buffer WAV 2048 byte trên stack và nhiều mảng đường dẫn/chuỗi cần đo stack/heap thực tế.
