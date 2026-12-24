# Kết quả cold boot và checkpoint diagnostic — 2026-12-17

## 1. Kết quả 10 cold boot

Board chạy Stability Test hiện có, nguồn duy nhất USB máy tính qua COM9; HW-131 tắt, ngoại vi cô lập. Collector dùng 115200 8N1, DTR/RTS và flow control tắt. Mỗi lượt ngắt USB ít nhất 10 giây rồi cắm lại cùng cáp. Cả 10 lượt đều thấy USB-UART mất/trở lại, ROM POWERON/SPI_FAST_FLASH_BOOT, reset reason POWER_ON (1), heartbeat uptime bắt đầu ở 1 giây và 14 heartbeat trong cửa sổ 15 giây.

| Lượt | Log stem trong LocalAppData | Mất nguồn (s) | Uptime trước → sau | Heartbeat | Reset reason | ROM boot | MinHeap (B) | SHA-256 raw |
|---:|---|---:|---|---:|---|---|---:|---|
| 1 | 20261217T062910284Z_trial01 | 20.149 | 5 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x8 SPI_FAST_FLASH_BOOT | 353620 | 6E363CF67C8F6DB96EA1A85C08D85FEC99F1861FC274668876C59064A8D6B709 |
| 2 | 20261217T063032978Z_trial01 | 12.288 | 46 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x2b SPI_FAST_FLASH_BOOT | 353620 | 3056289A51F0B79A1981C2785543CDDB924F84DC38F8E2C0F50FB6C66517554A |
| 3 | 20261217T063143418Z_trial01 | 14.148 | 35 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x8 SPI_FAST_FLASH_BOOT | 353620 | 38FE8A0D70785C47DC94E3625DFADAF4A6281CD9A44F53AC2F5F079B78DCCFC1 |
| 4 | 20261217T063244205Z_trial01 | 13.253 | 32 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x29 SPI_FAST_FLASH_BOOT | 353620 | 409A7C6ABBC03F44B3B43770D894D710076E1062696E6D191AC738B6A514B4CD |
| 5 | 20261217T063347216Z_trial01 | 12.165 | 35 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x8 SPI_FAST_FLASH_BOOT | 353620 | 38FE8A0D70785C47DC94E3625DFADAF4A6281CD9A44F53AC2F5F079B78DCCFC1 |
| 6 | 20261217T063508582Z_trial01 | 11.363 | 40 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x8 SPI_FAST_FLASH_BOOT | 353620 | 950E1134669E967FFFC6D20F7F6748508C64B2E80F432DF63132A2B0E8751EE4 |
| 7 | 20261217T063612248Z_trial01 | 16.542 | 41 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x8 SPI_FAST_FLASH_BOOT | 353620 | F9E329258F4F21AC6F2E2B7BE397F70D4793E480FFBA8CB8D7239EA48DFBB8DC |
| 8 | 20261217T063715077Z_trial01 | 11.314 | 33 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x2b SPI_FAST_FLASH_BOOT | 353620 | D8192672A2DCC14B3920E14250C305AE4616A033463B3EF0C0324535F6161AEF |
| 9 | 20261217T063818471Z_trial01 | 15.461 | 40 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x8 SPI_FAST_FLASH_BOOT | 353620 | DD7ABFB5D7379B658F37BC4BC84BFD45A92ED668E6994D0649168EFEAA54CF07 |
| 10 | 20261217T063915496Z_trial01 | 10.953 | 30 → 1–14 | 14 | POWER_ON (1) | 0x1 POWERON, boot 0x8 SPI_FAST_FLASH_BOOT | 353620 | 1FFFCAE787C8DB5470EC9439C11D1E76D36AFC4E9F79E6FD1BF625C5729679F1 |

Raw binary, event CSV và JSON metadata nằm trong %LOCALAPPDATA%\BrailleBuddyVN\cold-boot-captures. Đây là log UART của Stability Test, không phải bản sao flash.

Kết luận: COLD BOOT 10/10 PASS với ứng dụng, nguồn và dây hiện tại. Soak test 600 giây vẫn PASS và không chạy lại. Warm reset NOT_VERIFIED (0/10); tạm hoãn COM10/RST. ROM strap values có 0x8, 0x29 và 0x2b nhưng mọi lần đều boot SPI_FAST_FLASH_BOOT và chạy app. Có cảnh báo core-dump image size trong log; nguyên nhân chưa xác định. Không có flash/NVS/eFuse write.

## 2. Native USB và RESET

COM10 enumerate với VID 303A/PID 1001. Watcher 45 giây, 42 mẫu, luôn present/OK trong lượt người dùng báo nhấn RST. Capture sau đó có bootloader output nhưng không có rst line hay heartbeat và không thể liên kết chắc thời gian; capture kế tiếp 45 giây không có byte. Không tính warm reset PASS. COM9 là USB-UART; cầu có thể còn enumerate khi MCU reset nên âm Windows không phải tiêu chí.

## 3. BOARD_ONLY diagnostic và PSRAM

- Build đã có: Arduino ESP32 Core 3.3.11; FlashSize 16M; PSRAM OPI; partition default; flash DIO 80 MHz; upload speed 115200.
- Compiler: 1.012.143 / 1.310.720 B app; RAM toàn cục 48.364 B.
- App binary: 1.012.288 B; SHA-256 C8C12F2EAFCA14D8504056A66ED961ED5F449AFD8668A3A3CC22B9E3D3479B16.
- esptool image-info: ESP32-S3, 16 MB, DIO/80 MHz, IDF 5.5.5; image hợp lệ.
- Compiled partition table 3072 B khớp byte với partition table tại 0x8000 trong backup. OTA seq=1 có CRC hợp lệ và chọn app0; OTA copy thứ hai seq=0 không hợp lệ; app1 không có image header.
- Bootloader hiện tại image hợp lệ ESP32-S3 DIO/80 MHz, header 4 MB; không có căn cứ thay bootloader. Partition layout kết thúc dưới 4 MiB, app image cùng Core/IDF. Tương thích tĩnh đã rà; xác minh runtime cần boot diagnostic.
- Source BOARD_ONLY không tự khởi tạo SPI/SD, OLED/I2C, I2S TX/RX, Wi-Fi, LED hoặc GPIO ngoại vi. PSRAM test dùng OPI, psramFound(), total/free và cấp phát/ghi/đọc tối đa 64 KiB theo khối 4 KiB. Chưa upload; PSRAM runtime NOT_VERIFIED.

## 4. Phương án app-only — chờ phê duyệt

- App0 partition: [0x10000, 0x150000).
- Diagnostic image ghi tại 0x10000, dài 1.012.288 B, vùng data [0x10000, 0x107240).
- Sector erase dự kiến [0x10000, 0x108000) exclusive, nằm trọn trong app0.
- Không ghi bootloader 0x0, partition table 0x8000, NVS 0x9000, OTA metadata 0xE000; không thay eFuse.
- Lệnh dự thảo, chưa thực hiện:

    & "$env:LOCALAPPDATA\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe" --chip esp32s3 --port COM9 --baud 115200 --before no-reset --after no-reset write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB 0x10000 ".arduino-build-diagnostics-default-psram\HardwareDiagnostics.ino.bin"

Trước khi ghi phải đóng Serial Monitor, kiểm tra lại COM, ROM Download Mode, kích thước và SHA-256. Không thêm --erase-all. Sau khi được phê duyệt, đọc lại đúng app range và so hash. Rollback chỉ app0 bằng dữ liệu [0x10000, 0x150000) từ backup đã xác minh; không phục hồi NVS, bootloader hay partition table. Chưa có lệnh ghi nào được chạy.

Sau khi diagnostic khởi động ổn định và được kiểm tra PSRAM, thử từng ngoại vi theo GPIO Revision 6: LED, nút, OLED, SD, tone/WAV rồi Wi-Fi; ngắt mọi nguồn trước khi đổi dây. Không nạp master firmware, không khởi tạo microphone. production_ready=false.

## Preflight nạp diagnostic — 2026-12-17

Người dùng đã phê duyệt app-only diagnostic với phạm vi đã trình bày. Các kiểm tra trước kết nối ROM PASS:

- COM9 hiện diện: USB Serial Device, VID 1A86/PID 55D3, PnP OK.
- Artifact: 1.012.288 byte; SHA-256 đúng C8C12F2EAFCA14D8504056A66ED961ED5F449AFD8668A3A3CC22B9E3D3479B16.
- esptool v5.3.1; image-info xác nhận ESP32-S3, 16 MB, DIO/80 MHz, IDF 5.5.5.
- Partition binary 3072 byte và khớp byte với backup tại 0x8000.
- OTA sequence 1 hợp lệ chọn app0; OTA record thứ hai sequence 0 không hợp lệ.
- Backup 16 MiB có trạng thái VERIFIED; image rollback app0 dài 1.310.720 byte và khớp chính xác vùng backup [0x10000,0x150000). Không in/chép backup hoặc dữ liệu nhạy cảm.
- Proposed app data [0x10000,0x107240), sector erase dự kiến [0x10000,0x108000), nằm trong app0. Không ghi bootloader, partition, otadata, NVS hoặc eFuse.

Chưa xác nhận giao tiếp chip ROM trong lượt này. Đã yêu cầu người dùng đóng Serial Monitor và vào Download Mode thủ công trên COM9; sau xác nhận sẽ chạy chip-id/flash-id/security query chỉ đọc. Chưa chạy write-flash. Nếu nhận diện chip, flash, security hoặc kết nối ROM không đạt, dừng trước ghi.
