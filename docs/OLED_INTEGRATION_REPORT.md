# Báo cáo tích hợp OLED — R9.4-USB

Cập nhật: 22-12-2026. R9.4 là diagnostic riêng, không đổi GPIO Revision 9.2. `production_ready=false`.

## Phạm vi

Kiểm thử OLED 128×64 I2C đồng thời với 9 nút. Pin từ `firmware/BrailleConfig.h`: SDA GPIO4, SCL GPIO5; Dot1–6 GPIO39/40/41/42/2/1; Study/Practice/Submit GPIO15/16/17. OLED dự kiến VDD 3V3 và GND chung. Kết quả đấu dây và hiển thị thực tế chưa được xác minh bằng R9.4. MAX98357A được tạm hoãn và cần cách ly khi board mất nguồn. Không dùng SD, LED ngoại vi, Wi‑Fi hoặc microphone.

## Thiết kế diagnostic

- Khởi động `BOARD_ONLY`. `setup()` chỉ mở Native USB Serial CDC và in banner, pin, status, help; không tự khởi tạo I2C, OLED, nút hoặc I2S/SD/Wi‑Fi/microphone.
- `scan i2c` mới khởi động Wire ở 100 kHz, quét một lượt 0x08–0x77, ghi ACK và trạng thái 0x3C/0x3D. Không retry vô hạn.
- ACK không xác định controller. Operator phải chọn `oled type ssd1306` hoặc `oled type sh1106`; không có suy đoán mặc định. SH1106 cũng cấu hình pre/post clock ở 100 kHz.
- Buttons và OLED có thể chạy cùng lúc, mỗi nhóm có gate `enable` → `confirm`. Debounce nút 35 ms. `oled live` hiển thị MODE, Braille mask, Study/Practice/Submit, số event và uptime; nhấn Study/Practice đổi mode trên màn hình.
- `oled test` luân phiên trang tiêu đề, STUDY, PRACTICE và mẫu checkerboard/viền theo timer; `oled invert` đổi sáng/tối; `oled text` và `oled clear` kiểm tra chữ/xóa. `disable oled` giải phóng driver/framebuffer, kết thúc Wire và đặt SDA/SCL về INPUT. `stop all` dừng OLED và nút.
- Lệnh: `help`, `status`, `health`, `pins`, `scan i2c`, `oled type ssd1306|sh1106`, `enable buttons`, `confirm buttons`, `enable oled`, `confirm oled`, `oled test`, `oled text`, `oled clear`, `oled invert`, `oled live`, `disable oled`, `disable buttons`, `monitor start`, `monitor stop`, `stop all`.

## Build và kiểm thử phần mềm

Lệnh build: `powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_integration_diagnostics_r94_usb.ps1`.

FQBN: `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200,USBMode=hwcdc,CDCOnBoot=cdc`. Arduino ESP32 Core 3.3.11; DIO/80 MHz/16 MiB; OPI PSRAM. Thư viện: Adafruit SSD1306 2.5.17, SH110X 2.1.14, GFX 1.12.6, BusIO 1.17.4. Compiler xác nhận `ARDUINO_USB_MODE=1`, `ARDUINO_USB_CDC_ON_BOOT=1`.

- Build PASS: sketch 359,272 B / app0 1,310,720 B; RAM toàn cục 24,576 B / 327,680 B.
- Image-info PASS: binary 359,424 B; ESP32-S3, DIO, 80 MHz, 16 MiB; checksum và validation hash hợp lệ.
- Bảng phân vùng 3,072 B khớp byte với build R9.3-USB dùng default.csv; SHA-256 `148B959CBFF1C38AA8E1D5C0BA9D612C54997B945E56A63F41223EEF650653A1`.
- Artifact `hardware/diagnostics/artifacts/IntegrationDiagnosticsR94_USB.bin`, SHA-256 `BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744`.
- app0 `[0x10000,0x150000)`; payload `[0x10000,0x67C00)`; sector erase `[0x10000,0x68000)`. Đây là kiểm tra offline; chưa xác nhận trạng thái flash/OTA live cho lượt nạp R9.4.
- Lần build đầu thất bại do gọi `clearDisplay()` qua lớp cơ sở `Adafruit_GFX`. Đã sửa dispatch qua driver cụ thể; build cuối PASS.
- `tools/run_host_tests.ps1`: PASS, 10 chương trình C++ và 37 Python tests; inventory 29 chữ/6 bài và 73 đường dẫn audio hợp lệ. Có lỗi import trong lần chạy test đầu; đã sửa trước lượt PASS cuối.
- Backend không chạy lại do không thay đổi backend.

## Trạng thái phần cứng

Windows thấy Native USB COM10, VID/PID 303A:1001, PnP OK, ProblemCode 0. Live ROM preflight hoàn tất 2026-12-22 bằng esptool 5.3.1 ở 115200, `--before no-reset --after no-reset`, không reset: ESP32-S3 rev 0.2, flash 16 MiB, Secure Boot/Flash Encryption disabled. Bảng phân vùng live tại 0x8000 (3072 B) khớp byte với default.csv; OTA metadata đọc riêng tại 0xE000 cho thấy entry 0 seq=1, CRC hợp lệ, chọn app0; NVS không đọc. Artifact được hash lại và khớp 359424 B / SHA-256 `BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744`. Payload `[0x10000,0x67C00)`, sector erase `[0x10000,0x68000)`, trong app0 `[0x10000,0x150000)`. Preflight PASS; chưa ghi flash. Cần phê duyệt riêng lệnh app-only bên dưới. Scan OLED/controller, hiển thị, buttons+OLED, ổn định và recovery vẫn NOT_RUN. Âm thanh loa DEFERRED/NOT_PASSED; I2S init và cleanup trước đó vẫn PASS.

## Lệnh chờ phê duyệt app-only

```powershell
esptool.exe --chip esp32s3 --port COM10 --baud 115200 --before no-reset --after no-reset write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x10000 "C:\Users\dinom\OneDrive\Desktop\Braile Buddy VN\hardware\diagnostics\artifacts\IntegrationDiagnosticsR94_USB.bin"
```

Lệnh chỉ ghi app0 payload; sector envelope là `[0x10000,0x68000)`. Không chạm bootloader, partition, NVS, OTA metadata, app1 hay eFuse. Sau khi được duyệt mới ghi; tiếp đó verify-flash độc lập, rồi chuẩn bị capture và đợi người dùng nhấn RST.

## Bước tiếp theo

Sau khi người dùng xác nhận board đã chuẩn bị: tắt nguồn, cách ly MAX98357A, giữ lại OLED và 9 nút nếu dây an toàn, HW‑131 không cấp 5V vào ESP32; sau đó vào Download Mode thủ công. Thực hiện live preflight chỉ đọc trên COM10, xác minh chip/flash/security/partition/OTA và hash artifact. Trình lệnh app-only riêng để phê duyệt trước khi ghi. Sau verify-flash và boot, chạy scan trước; yêu cầu xác định controller từ ký hiệu/tài liệu module rồi mới chọn driver. Thử OLED, tích hợp nút trong 5 phút và cleanup; sau khi đạt mới chuyển sang microSD.

Không ghi bootloader, partition table, NVS, OTA metadata, app1 hoặc eFuse. Không sửa master, `legacy/` hoặc gTTS. `production_ready=false`.

## Live preflight R9.4-USB — 22-12-2026

Người dùng xác nhận board đã vào Download Mode và cách ly I2S. Native USB COM10 VID/PID 303A:1001, PnP OK, ProblemCode 0. esptool 5.3.1 ở 115200, dùng --before no-reset và --after no-reset, không reset board.

Kết quả chỉ đọc:
- Chip ESP32-S3 revision 0.2; flash ID đọc được, dung lượng 16 MiB; USB-Serial/JTAG; PSRAM tích hợp 8 MiB được chip-info báo cáo.
- Secure Boot Disabled; Flash Encryption Disabled.
- Partition table live tại 0x8000, kích thước 3072 B, khớp byte với bảng default.csv của R9.4 build; SHA-256 148B959CBFF1C38AA8E1D5C0BA9D612C54997B945E56A63F41223EEF650653A1.
- OTA metadata đọc riêng tại 0xE000, kích thước 8192 B; entry 0 seq=1, CRC hợp lệ và chọn app0 theo bố cục hai OTA slot; entry 1 chưa khởi tạo. Không đọc vùng NVS.
- Artifact được hash lại: 359424 B, SHA-256 BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744; image-info ESP32-S3/DIO/80 MHz/16 MiB, checksum hợp lệ.
- app0 [0x10000,0x150000); payload [0x10000,0x67C00); erase sector [0x10000,0x68000). Không giao bootloader [0x0,0x8000), partition [0x8000,0x9000), NVS [0x9000,0xE000), OTA [0xE000,0x10000) hoặc app1 từ 0x150000.

Logs:
- hardware/diagnostics/logs/20261222T110118803Z_r94_live_preflight.txt
- hardware/diagnostics/logs/20261222T110223782Z_r94_partition_ota_read.txt
- partition raw: hardware/diagnostics/logs/20261222T110223782Z_r94_partition.bin
- OTA raw: hardware/diagnostics/logs/20261222T110223782Z_r94_otadata.bin

PRE-FLIGHT PASS, nhưng chưa ghi flash. Cần phê duyệt riêng lệnh app-only. Artifact R9.3-USB dự phòng còn nguyên: 366272 B, SHA-256 9B364F682AF87E0213FFDB5404342CF2A25E50FAA355DADE8B765A3827D1EF7C; không tự rollback. Sau khi được phê duyệt, verify-flash độc lập rồi mới yêu cầu RST để boot R9.4. production_ready=false.

## Kết quả ghi/verify và khởi động — 2026-12-22

- App-only write R9.4 qua COM10: PASS; esptool v5.3.1 ghi tại 0x10000, erase `[0x10000,0x68000)`, 359424 B; esptool báo hash dữ liệu ghi đã xác minh. Independent `verify-flash`: PASS, digest matched. Log tóm tắt console: `hardware/diagnostics/logs/20261222_r94_write_verify_console.txt`.
- Lần capture đầu sau RST bị hệ điều hành đóng Native USB stream khi thiết bị tái enumerate; file raw rỗng. Không suy ra firmware lỗi. Collector mới mở COM10 lại và lưu `hardware/diagnostics/logs/20261222T111717177Z_r94_runtime.bin` (2479 B, SHA-256 `9D3728E466361A12122129DE0E109DCF28DDF7AE67815408398E0A93EC134926`). Banner R9.4-USB, GPIO_REV=9.2, BOARD_ONLY, help/status/pins/health: PASS. Telemetry: PSRAM found 8 MiB, free heap 342796 B, minimum 337648 B, largest internal block 278516 B, uptime 3936 ms, temperature trend 25.6 °C. Đây là một ảnh telemetry, không phải bài soak.
- I2C scan được kích hoạt đúng một lần theo lệnh. Log lệnh ban đầu chỉ giữ `I2C_SCAN begin`; scan kết thúc sau đó. Status tiếp theo xác nhận `i2c_started=YES`, `i2c_scanned=YES`, `oled_address=0x00`, `i2c_errors=224`, `init_errors=0`. Không có địa chỉ ACK được xác nhận; OLED driver chưa khởi tạo, buttons vẫn OFF. Không chọn controller và chưa vẽ nội dung.
- Vì bus báo nhiều lỗi, dừng OLED test tại đây. Cần ngắt toàn bộ nguồn trước khi kiểm tra OLED VDD/GND/SDA/SCL, chân đúng, rail/common GND và tình trạng SDA/SCL; sau đó mới quyết định có một lần scan tiếp hay không. Không tiếp tục khi OLED/board nóng bất thường. Không kích hoạt I2S/SD/Wi-Fi.

Log liên quan: `hardware/diagnostics/logs/20261222T111429166Z_COM10_115200.bin` (0 B; capture bị hủy do USB tái enumerate), `hardware/diagnostics/logs/20261222T111717177Z_r94_runtime.*` (boot/status), `hardware/diagnostics/logs/20261222T111747209Z_r94_runtime.*` và `20261222T111810956Z_r94_runtime.*` (các phản hồi lệnh), `hardware/diagnostics/logs/20261222T111838203Z_r94_runtime.*` (scan bắt đầu), `hardware/diagnostics/logs/20261222T111857996Z_r94_runtime.*` (status sau scan).

## Trạng thái hiện tại

Write/verify/boot BOARD_ONLY: PASS. I2C scan: FAIL/không ACK xác minh, với 224 lỗi telemetry. OLED hiển thị, controller, buttons+OLED, 5 phút ổn định và resource recovery: NOT_RUN. Acoustic output: DEFERRED/NOT_PASSED; không kiểm thử lại. `production_ready=false`.
## Kiểm tra lại sau khi thêm GND chung — 2026-12-22

Người dùng báo nguồn OLED riêng từ HW-131 3V3, GND OLED/HW-131/ESP32 dùng chung rail âm, SDA GPIO4, SCK GPIO5; ESP32 chỉ từ USB, không nối chung hai đầu ra 3V3; I2S cách ly. COM10 `303A:1001`, ProblemCode 0. Collector `tools/capture_native_usb_r94_status.ps1` xác nhận lại help/status/pins/health và BOARD_ONLY trước scan.

`scan i2c` ở 100 kHz hoàn tất với `devices=0`, `oled_3c=NO`, `oled_3d=NO`. Sau scan, status xác nhận `i2c_started=YES`, `i2c_scanned=YES`, `oled_address=0x00`; health báo `i2c_errors=112`, `init_errors=0`. R9.4 tăng bộ đếm khi Wire trả mã lỗi dương khác mã 2 (address NACK), do đó 112 không tương ứng NACK địa chỉ thông thường; firmware hiện không lưu mã lỗi từng địa chỉ nên không phân biệt được chính xác timeout với bus-error code. Controller chưa xác định, OLED driver chưa khởi tạo, chưa gửi lệnh hiển thị. GND chung sửa xong nhưng không làm scan thành công; không thể kết luận linh kiện hỏng.

Đối chiếu lần trước: telemetry `i2c_errors=224` sau hai lượt scan trong phiên cũ; lượt hiện tại có 112 lỗi cho một sweep. Kết quả “không ACK” vẫn vậy. Log hiện tại: `20261222T114835140Z_r94_runtime.*` (CLI baseline), `20261222T114846997Z_r94_runtime.*` (I2C scan), `20261222T114911485Z_r94_runtime.*` (health sau scan). Không lặp scan hoặc bật OLED trước khi kiểm tra dây/rail khi đã ngắt toàn bộ nguồn.

Bước tiếp theo: tắt USB và HW-131; xác nhận module thật sự nhận 3V3 giữa VDD/GND, đúng nhãn SDA/SCL và continuity từ các dây đến GPIO4/5, GND chung; kiểm tra không nối nhầm hai rail nguồn. Khi an toàn và wiring được xác nhận, mới chạy một lần scan lại. Nếu vẫn báo lỗi bus, dừng và xem xét ảnh rõ mặt trước/sau hoặc mã module; không đổi GPIO hay nạp firmware.

## Phân tích i2c_errors=112 từ source — 2026-12-22 (Claude Code)

Nguồn đối chiếu: sketch R9.4, `Wire.cpp` và `esp32-hal-i2c-ng.c` của Core 3.3.11 cài trên máy, `i2c_master.c` của ESP-IDF tag v5.5.5 (đúng phiên bản trong `versions.txt` của core).

Đã xác minh:

- Scan quét 0x08–0x77, đúng 112 địa chỉ. `i2c_errors=112` nghĩa là **mọi** địa chỉ đều lỗi khác NACK; 224 là hai lượt scan trong một phiên.
- Probe rỗng gọi `i2c_master_probe`, chỉ trả OK (Wire 0), NOT_FOUND/NACK (Wire 2, không đếm) hoặc TIMEOUT (Wire 5, có đếm). Bus trống có pull-up bình thường phải cho NACK, tức 0 lỗi.
- Mã 4 chỉ còn khả năng khi `Wire.begin` thất bại (buffer NULL; R9.4 không kiểm tra giá trị trả về). Khi đó scan kết thúc gần như tức thì. Log `20261222T111810956Z` và `20261222T111838203Z` chỉ có dòng begin, scan chưa xong khi hết cửa sổ đọc (tối thiểu 250 ms), nên nhánh này bị loại. Kết luận: mã lỗi là **5 = TIMEOUT**.
- Core đã bật pull-up nội cho SDA/SCL. SDA=4, SCL=5, 100 kHz, timeout 50 ms/địa chỉ. R9.4 không khởi tạo ngoại vi khác trên GPIO4/5.
- Driver gộp clock-stretch timeout, mất arbitration và software timeout vào cùng TIMEOUT. Software timeout không reset FSM, nên một lần kẹt có thể kéo dài qua các địa chỉ sau; 112 không chứng minh đường dây LOW suốt lượt scan.

Suy ra: chỉ thiếu ACK (sai địa chỉ, đứt dây khi bus vẫn HIGH) không giải thích được kết quả. Bus không hoạt động đúng về điện, hoặc GPIO/ngoại vi I2C phía ESP32 có lỗi.

Giả thuyết chưa xác minh: (1) OLED không thực sự có 3V3: pull-up trên module trở thành pull-down về rail 0 V, ước tính 0,3–0,6 V với pull-up nội điển hình 45 kΩ và pull-up module 4,7–10 kΩ; (2) SDA/SCL chạm GND hoặc sai thứ tự chân VDD/GND; (3) module kẹt/hỏng; (4) GPIO4/5 hỏng sau sự cố nóng.

Bài phân lập bằng R9.4, không cần nạp: **A** tháo cả bốn dây OLED, HW-131 tắt, scan một lần; **B** nếu A cho 0 lỗi, nối OLED trực tiếp 3V3/GND/GPIO4/GPIO5 của ESP32, scan một lần. A: lỗi 0 → phía ESP32 ổn; lỗi 112 → phía ESP32/GPIO/firmware. B: ACK → HW-131/rail cũ là nguyên nhân; TIMEOUT → module hoặc dây OLED; NACK → bus tốt nhưng module không trả lời. Trạng thái A và B: NOT_RUN.

Lệnh: `powershell -NoProfile -ExecutionPolicy Bypass -File tools/capture_native_usb_r94_status.ps1 -ListenSeconds 1 -ResponseWaitMs 9000 -CommandList 'scan i2c|health'`. Collector nay ghi timeline ms và tham số; mở COM có thể reset board nên scan và health phải cùng phiên.

## Bài B: I2C ACK 0x3C — 2026-12-22

Người dùng báo đã sửa dây đấu sai và cấp OLED (VIN/GND) trực tiếp từ ESP32, SCL GPIO5, SDA GPIO4. Scan: `devices=1`, 0x3C ACK, `i2c_errors=0` (log `20261222T122837373Z`); lặp lại đạt trong log `20261222T122913381Z`. Discovery PASS. Bài A bỏ qua: phía ESP32 đã được chứng minh hoạt động.

Nguyên nhân: người dùng xác nhận dây trước đó đấu sai; dây nào sai chưa ghi nhận. Nguồn cấp cũng đổi cùng lúc, nên chưa loại trừ riêng HW-131/rail cũ. Chưa xác nhận OLED VIN nối chân 3V3 hay 5V của ESP32.

Đã chạy driver SSD1306 (lựa chọn thử, chưa xác minh controller), text, invert và chu kỳ test: lệnh chấp nhận, không lỗi init. R9.4 không đếm lỗi ghi khung hình, nên hiển thị là NOT_VERIFIED cho tới khi người dùng quan sát.

Collector dừng khi nhận đủ phản hồi; ResponseWaitMs là giới hạn trên.
## Bài C: OLED VDD từ HW-131 3V3, GND chung — 2026-12-22

FAIL: 0 ACK, `i2c_errors=112` (log `20261222T123857047Z`). Thời lượng scan 2936 ms, khoảng 26.2 ms/địa chỉ; scan có ACK ở bài B mất 12 ms. Người dùng báo jumper đúng vị trí; điện áp chưa được đo hoặc báo cáo.

Bài B với OLED cấp từ ESP32 đã đạt và người dùng xác nhận màn hình chạy qua các trang (PASS_USER_CONFIRMED, driver SSD1306). Module, GPIO4/5 và firmware đã hoạt động; khác biệt chính là nguồn HW-131 và đường GND qua rail. Dây đấu sai trước đây không phải lời giải thích duy nhất. Nghi vấn: HW-131 không thực sự cấp 3V3 tới VIN, hoặc GND rail hở. Nguyên nhân gốc NOT_VERIFIED.

Kế tiếp, bài D: giữ rail GND và dây tín hiệu, tắt HW-131, chỉ chuyển OLED VIN sang 3V3 ESP32. ACK → lỗi ở đường 3V3 HW-131; TIMEOUT → GND/rail/dây tín hiệu.

Kiểm tra recovery ba chu kỳ bị ngắt, không có log hoàn chỉnh: NOT_RUN.

## Bài C lặp lại khi HW-131 đã bật: PASS — 2026-12-22

Người dùng xác nhận lần FAIL trước HW-131 chưa bật. Khi bật (GND chung, VDD từ HW-131 3V3): 0x3C ACK, không thêm lỗi (bộ đếm giữ 112 từ lượt trước, board không reset), log `20261222T124635001Z`.

Kết luận: OLED không có nguồn trong khi SDA/SCL vẫn nối gây TIMEOUT 112/112 — đã tái hiện và hết khi bật nguồn. Dấu hiệu này trùng lỗi ban đầu, nhưng nguyên nhân của lần ban đầu (dây sai hay chưa có nguồn) không xác minh hồi tố được. Bài D không cần nữa. Điện áp HW-131 chưa đo.

Recovery PASS: ba chu kỳ scan/enable/text/disable, `heap_free=342408` và `psram_free=8385952` không đổi sau mỗi lần disable, log `20261222T124651006Z`.

## Chín nút + OLED live — 2026-12-22

PASS chức năng: 68 event, press/release cân bằng ở cả chín nút, 21 mask khác nhau gồm 25 (0x19) và 63 (0x3F); người dùng xác nhận OLED hiển thị đúng. Log `20261222T125049580Z_r93usb_buttons.*`.

Ổn định 5 phút: INCOMPLETE. Telemetry liên tục 157,8 s (heap 340864 không đổi, `i2c_errors=0`), rồi dừng lúc 19:53:28; sau đó Native USB không còn trong Windows. Chưa rõ do người dùng rút USB hay mất kết nối. Collector cũ không báo mất thiết bị; đã thêm cảnh báo sau 10 s im lặng (mới kiểm cú pháp, chưa thử với thiết bị).

## Chín nút + OLED, 5 phút trên R9.5: PASS — 2026-12-22

Log `20261222T144808481Z_r93usb_buttons.*`: 300,7 s liên tục, chu kỳ telemetry 999–1026 ms, không reset, không mất USB, heap 336052 không đổi, không thêm lỗi I2C (112 là từ lượt scan khi HW-131 tắt). 22 event, chín nút press/release cân bằng, mask cuối 0. Lượt này không ghi nhận tổ hợp nhiều chấm; tổ hợp gồm 63 đã đạt ở log `20261222T125049580Z`.

Người dùng xác nhận lần mất USB lúc 19:53 là do rút cáp. Lỗi `Device Descriptor Request Failed` sau đó chưa rõ nguyên nhân. R9.4/R9.5 không đếm lỗi ghi khung hình OLED; hiển thị dựa trên người dùng quan sát. Kiểm thử đủ 64 mask vẫn NOT_RUN.
