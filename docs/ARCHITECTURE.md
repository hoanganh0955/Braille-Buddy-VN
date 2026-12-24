# Kiến trúc v2

```mermaid
flowchart LR
  B[9 nút] --> I[InputManager] --> S[StateMachine]
  S --> A[PIN/NVS]
  S --> L[Bài học và luyện tập offline]
  L --> D[microSD WAV / I2S loa]
  S --> M[Draft/MessageManager]
  M --> N[Wi-Fi HTTPS] --> API[Backend độc lập]
  Z[Zalo OA webhook/API] <--> API
  API --> DB[(SQLite persistent)]
```

Thiết bị tự boot khi có nguồn, không chờ Serial hoặc Python. Học/luyện tập và PIN phải chạy khi mất mạng. Firmware hiện có InputManager, state/OLED/LED, PIN verifier, `OfflineLearning` với NVS progress, `AudioManager` SD/I2S queue và WiFiManager STA/reconnect; chưa có dữ liệu chấm được duyệt hoặc WAV production nên không đạt offline acceptance. Input loop lấy mẫu mỗi vòng; audio tick phát tối đa 512 byte PCM mỗi lần nhưng SD/I2S có thể chặn ngắn, cần đo hardware. Backend FastAPI/SQLite đã có device/admin token, contact allowlist, inbox/outbox, idempotency và worker mock; TLS, Zalo adapter thật, webhook verification và mic production chưa tích hợp. Zalo OA và tài khoản cá nhân là hai phạm vi khác nhau.

**Cập nhật 2026-12-10:** `StorageManager` mount SPI microSD một lần, remount cách tối thiểu 5 giây sau lỗi, giới hạn JSON ≤16 KiB và WAV ≤960128 byte. `SdLessonCatalog` kiểm SHA256 từ manifest, nạp bảng chữ lúc boot và file bài học khi chọn bài; policy PIN/NVS ở flash. 29 mapping đã chép từ PDF chính thức ở mức `SOURCE_VERIFIED`; chỉ build `SourceVerifiedDev` mới cho phép học nguồn này. Có 73 WAV Piper qua kiểm định dạng, nhưng chưa nghe kiểm tra hoặc phát trên board. SHA256 là kiểm toàn vẹn, không chứng thực nguồn: người thay SD có thể thay cả manifest và dữ liệu. Profile mặc định không khởi tạo I2S RX hoặc task microphone. Backend vẫn mock và chưa có client firmware.
