# Điều tra flash và boot ESP32-S3 — 2026-12-16

## Bằng chứng chỉ đọc

Lệnh chính đã chạy: `powershell -NoProfile -File tools/capture_uart_raw.ps1 -Port COM9 -DurationSeconds 60`, `powershell -NoProfile -File tools/backup_flash_readonly.ps1 -Port COM9 -ExpectedMac '9c:13:9e:aa:ee:14' -TimeoutSeconds 45`, `python tools/inspect_flash_backup.py`, `powershell -NoProfile -File tools/run_host_tests.ps1`. Esptool 5.3.1 dùng `--before no-reset --after no-reset`; lệnh đọc flash là `read-flash`, không có `write-flash` trong workflow. Công cụ backup có thể chạy lại: bản verified được kiểm hash và trả về ngay, không đọc/ghi lại chip.

- COM9 UART0 và COM10 native USB đều đọc MAC/flash/security thành công sau ROM Download Mode thủ công. Chip ESP32-S3 rev v0.2; flash vật lý 16 MiB, quad 3,3 V; Secure Boot và Flash Encryption tắt. Không sửa eFuse.
- Help esptool có tùy chọn `--no-stub`. Phép thử lịch sử trên COM10 khi stub đã chạy trả `Failed to configure SPI flash pins (Bad data length)`; chưa chứng minh ROM-only read hoạt động hoặc không hoạt động khi vừa vào ROM. Sau khi quy trình theo khối hoàn tất, không lặp thêm phép thử này để tránh tăng rủi ro thao tác không cần thiết.
- Bản sao lưu flash đủ **16.777.216 byte**, SHA-256 `CC34D4827FD6863131427AA83911CF3B5E45D14BF4659BE1CFAC82C857B5AE2F`, ở `%LOCALAPPDATA%\BrailleBuddyVN\flash-backups\2026-12-16-resumable\esp32s3_full_16mb.bin`. Manifest cùng thư mục ghi **79 khối**, 108 lượt thử, 22 lượt lỗi trước khi fallback/tiếp tục, trạng thái `VERIFIED`. Dải `0x000000–0xFFFFFF` liên tục, không chồng/gap. Đọc lại bảy sector tại `0x0`, `0x8000`, `0x9000`, `0xE000`, `0x10000`, `0x3F0000`, `0xFFF000`: mỗi sector 4096 byte và khác **0 byte** so với bản ghép. Các file dump chứa dữ liệu riêng/NVS, không đặt trong repo hoặc OneDrive; SHA không phải bảo mật hay chữ ký.
- ACL thư mục backup chính, thư mục session và UART capture đã được giới hạn cho tài khoản Windows hiện tại (`dinom`), SYSTEM và Administrators; kiểm ACL của file dump và file thử cũ cho cùng ba chủ thể. Đây là kiểm soát truy cập của Windows, **không phải mã hóa**. Không chia sẻ các file này hoặc đồng bộ sang dịch vụ đám mây.
- Thu raw UART COM9 bằng `tools/capture_uart_raw.ps1`: 1960 byte, SHA-256 `EA11E8E6F26EB3EC6C8E87875EAF9885C3302F1661AB158AC9F8CDB7F40BE046`, file binary/ASCII/hex/timestamps trong `%LOCALAPPDATA%\BrailleBuddyVN\uart-captures\20261216T093648416Z_COM9_115200.*`. Dấu thời gian nhận byte đầu `09:37:31.550Z`, cuối `09:37:48.640Z`. File cũ toàn dấu `?` do decoder không dùng làm bằng chứng.

## Boot hiện tại

Log raw sau RESET bình thường: ROM `boot:0x29 (SPI_FAST_FLASH_BOOT)`, `mode:DIO`, nạp 3 segment dài `0x10cc`, `0xc2c`, `0x30b0`, entry `0x403c88b8`. Điều này khớp header bootloader hiện đọc từ flash. Ứng dụng đang in `ESP32-S3 STABILITY TEST`, flash 16.777.216 byte, PSRAM **0 byte theo ứng dụng hiện tại**, heap khoảng 358.868 byte và 17 nhịp `[ALIVE]` liên tiếp trong cửa sổ 17 giây; **không thấy watchdog reset trong cửa sổ đó**. ROM trước đây báo embedded PSRAM 8 MB, nhưng PSRAM runtime chưa được kiểm đúng cấu hình. Dòng `esp_core_dump_flash: Incorrect size of core dump image` xuất hiện, ứng dụng vẫn chạy; chưa xác định nội dung coredump và không xóa nó.

Log `RTCWDT_RTC_RST` do người dùng cung cấp trước đó có entry/độ dài segment khác bản bootloader vừa sao lưu. Chưa xác định thời điểm hoặc image tạo log cũ. **Chưa tái hiện watchdog reset trên image hiện tại**; không quy lỗi cho bootloader, ứng dụng hay nguồn. Cần hỏi mốc nạp `STABILITY TEST` và thu dài hơn nếu lỗi còn xuất hiện.

## Image và partition

- Bootloader `0x0`: checksum và validation hash hợp lệ; header DIO, 80 MHz, flash size **4 MB**, ESP-IDF v5.5.5, build Jul 20 2026. App0 `0x10000` trong partition 1280 KiB: checksum/hash hợp lệ; header DIO, 80 MHz, 4 MB, ESP-IDF v5.5.5, cùng ngày build. Metadata của Arduino core ghi project `arduino-lib-builder`, không đủ để xác định chính xác sketch nguồn. Chi tiết `image-info` trong thư mục backup riêng.
- Partition ở `0x8000` khớp **từng byte** 3072 byte với `tools/partitions/default.csv` của Arduino Core 3.3.11: NVS `0x9000/0x5000`, otadata `0xE000/0x2000`, app0 `0x10000/0x140000`, app1 `0x150000/0x140000`, SPIFFS `0x290000/0x160000`, coredump `0x3F0000/0x10000`. Layout chỉ định nghĩa 4 MB dù chip có 16 MB. Nhiều vùng ngoài 4 MB có dữ liệu khác `0xFF`; không xem là trống/khả dụng cho ghi đè.
- App1 không bắt đầu bằng magic ESP image `0xE9` (byte đầu `0xA2`), nên chưa có image OTA hợp lệ tại đầu app1. Otadata sector đầu có seq 1, CRC32 trên seq khớp và trạng thái `0xFFFFFFFF` (undefined); sector sau seq 0, không coi là lựa chọn OTA hợp lệ. Các dữ kiện này **phù hợp app0 được boot**, nhưng chưa kiểm toàn bộ thuật toán chọn slot của bootloader.
- Flash eFuse báo quad. Cấu hình board Arduino `esp32s3-octal` (WROOM2) dùng boot OPI, còn image hiện trên chip là DIO. Chưa có bằng chứng image OPI đã được nạp thành công. Nhãn người dùng đọc `S3-N16R8` chưa xác nhận WROOM-1/WROOM-2. Header 4 MB là cấu hình image/partition, không chứng minh nguyên nhân watchdog. 80 MHz có thể cần đánh giá độ ổn định, nhưng log hiện tại chưa cho thấy lỗi ở tốc độ này.

## Phương án phục hồi có điều kiện

Hiện bootloader và app0 đều hợp lệ, ứng dụng hiện tại chạy qua cửa sổ quan sát; **không có căn cứ để thay bootloader ngay**. Bản sao lưu 16 MB đã có để rollback, nhưng mọi thao tác ghi vẫn cần chấp thuận riêng. Nếu lỗi tái hiện và cần thử app tối giản, chuẩn bị image UART0 không ngoại vi/PSRAM, giữ partition `default` hiện có; kiểm image header, checksum, kích thước và cấu hình module trước khi đề xuất ghi. Arduino Core 3.3.11 không cung cấp bootloader ESP32-S3 DIO 40 MHz dựng sẵn; nếu thực sự cần bootloader 40 MHz, phải build/kiểm riêng bằng toolchain thích hợp.

Các vùng **không được ghi** trong đề xuất app-only tương lai: bootloader `0x0–0x7FFF`, partition `0x8000–0x8FFF`, NVS `0x9000–0xDFFF`, otadata `0xE000–0xFFFF`, app1 và data partition. Ứng dụng app0 bắt đầu `0x10000`; kích thước image và sector erase cuối **chưa thể chốt trước khi build ứng viên cụ thể**. Khi có image, phải công bố offset, kích thước, sector erase làm tròn 4096 byte, hash, lệnh ghi chính xác và cách rollback trước khi xin phép. Không ghi trong milestone này; không nạp master hoặc đổi partition.

Chẩn đoán RAM: xem `RAM_DIAGNOSTIC_FEASIBILITY.md`. Esptool có `load-ram`, nhưng ứng dụng Arduino hiện có có DROM/IROM ánh xạ flash; chưa có RAM image/linker được xác minh. Trạng thái `BLOCKED_TOOLCHAIN`, chưa chạy trên chip.

## 2026-12-16 — Stability Test upload timeline and 600-second runtime

### Local upload evidence

- Temporary source `C:\Users\dinom\AppData\Local\Temp\.arduinoIDE-unsaved20261115-17196-14r7sr7.d2er\sketch_dec15a\sketch_dec15a.ino` exists; SHA-256 `70711FB816A54445D28F0370B57306048E63D8AD35EAF2744B5440B035C0526B`, last modified 2026-12-15 12:06:40 UTC. It contains the `ESP32-S3 STABILITY TEST` banner, `[ALIVE]` heartbeat, reset/heap reporting and P/PONG command, matching the observed running application.
- Arduino IDE 2026-12-15 log records `Received port after upload` for `sketch_dec15a` on COM9 at 19:50:24 and 19:52:58 ICT; options show ESP32-S3, QIO/4M/default partitions, PSRAM disabled, `EraseFlash=none`, 921600 baud. It also records the sketch on COM10 at 20:02:02 ICT. This is IDE completion/monitor evidence, not an upload binary hash; the sketch name alone does not establish exact bytes written. Source content and timestamps make it likely the Stability Test was installed before the later user-reported RTCWDT, but do not prove chronology beyond doubt.
- Arduino IDE 2026-12-16 log has two uploader exit-code-1 errors at 14:12:32 and 14:12:54 ICT; no later `Received port after upload` event was found in that retained log. This supports, but does not prove beyond retained logs, that no successful upload followed the RTCWDT report.
- Do not infer a bootloader cause from chronology.

### 600-second capture

`tools/capture_uart_raw.ps1 -Port COM9 -DurationSeconds 600 -ProbeIntervalSeconds 60 -MonitorUsb` completed without reset, external peripheral, power change or flash write. Serial settings: 115200 8N1, no flow control, DTR/RTS false.

- UTC interval `2026-12-16T15:39:34.861Z`–`2026-12-16T15:49:35.160Z`; 51,808 raw bytes.
- Protected raw capture outside repository: `%LOCALAPPDATA%\BrailleBuddyVN\uart-captures\20261216T153934815Z_COM9_115200.bin`; SHA-256 `DCA19DEA932B4C1B417A36AB02741A1E19D31432C538E23EB042019F69C439B3`. Sibling ASCII, hex, event, USB, probe and JSON metadata files share the same prefix.
- One valid ROM boot: `rst:0x1 (POWERON),boot:0x8 (SPI_FAST_FLASH_BOOT)`, DIO, entry `0x403c88b8`; application reports `POWER_ON (1)`. Binary/noisy bytes occur before valid ROM text; they are preserved and not treated as a second boot.
- 599 sequential heartbeats, Count 1–599 and uptime 1–599 seconds; no missing counter, uptime reset or second boot banner. Exactly 599 is expected in this window because first heartbeat follows setup.
- Heap 358,868 bytes throughout; minimum-free heap observed 353,616 bytes (initial 353,720, then stable). Application reports PSRAM 0 bytes.
- Nine `P` probes returned nine PONGs; COM9 stayed in every 5-second port sample.
- **PASS: 600-second board-only Stability Test runtime.** This does not establish warm-reset/cold-cycle reliability, peripheral behavior or runtime PSRAM.

### Next boot reliability phase

Warm RST 10 runs and cold power cycle 10 runs remain NOT RUN. For each attempt, preserve one raw log and record sequence, boot mode, ROM reset reason, bootloader output, application startup, time to first heartbeat, watchdog, and port enumeration. Stop the series on a failed boot and preserve its log for comparison. During cold cycles, disconnect the sole USB power for 10 seconds; do not connect external rails or peripherals.
### Warm-reset capture follow-up (không tính lượt hợp lệ)

- Capture 15 giây `20261216T155221605Z_COM9_115200.*` (1646 byte, SHA-256 `93424A07BECAFDF58A9B0185D19AC0EEFD08DC309BB584E6B3101DA4AFEDDA1A`): heartbeat tiếp tục khoảng 766–781 giây; không ROM banner/boot mới được bắt trong cửa sổ. Không tính là warm-reset run.
- Capture 30 giây retry `20261216T155303798Z_COM9_115200.*` (3331 byte, SHA-256 `6A5ECBC1591399D2246C01A495B3E4D2D63C2A1E79F76264E9FE2986C50CDC8B`): raw có heartbeat 783–785, sau đó counter 13–37, rồi ROM `POWERON/SPI_FAST_FLASH_BOOT` tại khoảng 15:53:28.803Z và app khởi động lại. Vì chuỗi có counter rollback trước ROM banner, đây là **AMBIGUOUS**, có thể là hơn một reset/byte buffering hoặc capture boundary; không tính vào 10 lượt có kiểm soát.
- Capture tách biệt kế tiếp `20261216T155520971Z_COM9_115200.*` (2932 byte, SHA-256 `3A816150E689D164B013F2596E2976E85C9DD59A7F19DD94397693AD5D3A690F`): chỉ thấy đoạn heartbeat đứt đầu rồi tăng khoảng 113–142; không thấy ROM boot banner. Không có reset nào được xác minh trong file.

Hiện có **0/10 warm reset runs hợp lệ**. Không suy luận nút RST không hoạt động chỉ từ các capture này; các lần nhấn do người vận hành báo, nhưng sự kiện không thể đồng bộ chắc với cửa sổ raw. Trước khi tiếp tục, bắt đầu raw capture 30 giây và đợi dòng `CAPTURE_READY`, sau đó nhấn-thả RST đúng một lần ngay lập tức; không thực hiện thao tác thứ hai cho đến khi capture hoàn tất. Mỗi lượt hợp lệ phải chứa đúng một ROM banner, một lần app startup, reset reason và heartbeat đầu tiên. Dừng nếu counter reset mà không có ROM log.
Collector refinement: `tools/capture_uart_raw.ps1` now calls `DiscardInBuffer()` after opening COM9 and starts the requested duration after emitting `CAPTURE_READY`, so queued pre-capture RX bytes are excluded. Metadata records `pre_capture_rx_buffer_discarded=true` and port-open/start timestamps. This was exercised by a new 30-second raw capture. It contained only a continuing heartbeat sequence (Count 37–66, uptime continuing), no ROM banner/reset evidence, SHA-256 `6BFE1080D59F154D7A0024C41252BA1C9087ED97DAEB8ECCD9D922C40882B94E`; hence the reported RST action was not observable in that capture. Warm tests remain 0/10 valid. No reset has been triggered programmatically and no flash was written.

Latest verified checkpoint: docs/COLD_BOOT_RESULTS_2026-12-17.md. It records cold boot 10/10 PASS, warm reset NOT_VERIFIED, diagnostic app-only write bounds, PSRAM runtime status, and the pending upload approval gate.
