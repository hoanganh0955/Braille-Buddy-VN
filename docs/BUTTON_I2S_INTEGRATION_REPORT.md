# BÃ¡o cÃ¡o tÃ­ch há»£p nÃºt báº¥m vÃ  I2S â€” IntegrationDiagnostics R9.3

Cáº­p nháº­t: 2026-12-21. R9.3 lÃ  revision cháº©n Ä‘oÃ¡n, khÃ´ng pháº£i revision GPIO. **ChÆ°a náº¡p vÃ  chÆ°a kiá»ƒm thá»­ trÃªn pháº§n cá»©ng.** `production_ready=false`.

## Äá»‘i chiáº¿u GPIO vÃ  dÃ¢y thá»±c táº¿

Source táº­p trung [BrailleConfig.h](../firmware/BrailleConfig.h) quy Ä‘á»‹nh Dot1â€“6 = 39/40/41/42/2/1; Study/Practice/Submit = **15/16/17**; I2S DIN/BCLK/LRC = **18/8/6**. NgÆ°á»i dÃ¹ng xÃ¡c nháº­n ba nÃºt chá»©c nÄƒng Ä‘ang ná»‘i **47/48/45**. Hai cáº¥u hÃ¬nh khÃ´ng khá»›p, vÃ¬ váº­y R9.3 **khÃ´ng Ä‘Æ°á»£c báº­t bÃ i test nÃºt** vá»›i dÃ¢y hiá»‡n táº¡i vÃ  khÃ´ng tá»± Ä‘á»•i GPIO.

GPIO45 lÃ  chÃ¢n strapping cá»§a ESP32-S3. GPIO48 cÃ³ thá»ƒ Ä‘iá»u khiá»ƒn RGB LED trÃªn má»™t sá»‘ carrier board, tÃ¹y phiÃªn báº£n board; board hiá»‡n táº¡i chÆ°a Ä‘Æ°á»£c xÃ¡c Ä‘á»‹nh Ä‘á»§ Ä‘á»ƒ káº¿t luáº­n chá»©c nÄƒng GPIO48. GPIO47 cÅ©ng khÃ´ng thuá»™c R9.2. TÃ i liá»‡u Espressif xÃ¡c nháº­n cÃ¡c strapping pin gá»“m GPIO0/3/45/46; FAQ cá»§a ESP32-S3-DevKitC-1 v1.0 ghi RGB LED ná»‘i GPIO48. [Espressif strapping guidance](https://documentation.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html), [Espressif DevKit FAQ](https://docs.espressif.com/projects/esp-faq/en/latest/hardware-related/development-board.html).

Äá»ƒ kiá»ƒm thá»­ firmware hiá»‡n táº¡i, cáº§n táº¯t vÃ  ngáº¯t toÃ n bá»™ nguá»“n trÆ°á»›c khi chuyá»ƒn ba dÃ¢y chá»©c nÄƒng vá» GPIO15/16/17. Náº¿u muá»‘n giá»¯ 47/48/45 thÃ¬ pháº£i cÃ³ quyáº¿t Ä‘á»‹nh GPIO má»›i vÃ  Ä‘Ã¡nh giÃ¡ board/strapping riÃªng; diagnostic R9.3 hiá»‡n táº¡i khÃ´ng há»— trá»£ cáº¥u hÃ¬nh Ä‘Ã³.

## Implementation R9.3

- Sketch riÃªng: `hardware/diagnostics/IntegrationDiagnosticsR93/IntegrationDiagnosticsR93.ino`. HardwareDiagnostics R9.2 vÃ  Master khÃ´ng bá»‹ sá»­a.
- Startup BOARD_ONLY: chá»‰ má»Ÿ Serial 115200; khÃ´ng init GPIO ngoáº¡i vi, OLED, SD, Wi-Fi hoáº·c microphone.
- NÃºt vÃ  I2S chá»‰ khá»Ÿi táº¡o sau `enable ...` rá»“i `confirm ...` trong 30 giÃ¢y. NÃºt dÃ¹ng INPUT_PULLUP, active LOW vÃ  debounce 35 ms.
- I2S phÃ¡t tone sine PCM biÃªn Ä‘á»™ tháº¥p 900/32767, giá»›i háº¡n 100â€“2000 Hz vÃ  1â€“2000 ms. Task FreeRTOS riÃªng ghi I2S; loop chÃ­nh váº«n poll nÃºt vÃ  Serial. `stop audio`, `disable i2s`, `disable buttons`, `stop all` dá»«ng/giáº£i phÃ³ng. ÄÃ¢y lÃ  báº£o Ä‘áº£m kiáº¿n trÃºc trong code, chÆ°a Ä‘Æ°á»£c Ä‘o xÃ¡c nháº­n latency trÃªn board.
- `monitor start` phÃ¡t telemetry má»—i giÃ¢y: uptime, reset reason, free/min/largest internal heap, PSRAM found/total/free, nhiá»‡t Ä‘á»™ ná»™i bá»™ chá»‰ Ä‘á»ƒ theo dÃµi xu hÆ°á»›ng, tráº¡ng thÃ¡i nÃºt/I2S/tone vÃ  counters sá»± kiá»‡n/lá»—i.

Lá»‡nh: `help`, `status`, `pins`, `health`, `enable buttons`, `confirm buttons`, `enable i2s`, `confirm i2s`, `tone <Hz> <ms>`, `stop audio`, `disable i2s`, `disable buttons`, `monitor start`, `monitor stop`, `stop all`.

## Build vÃ  regression

Lá»‡nh build: `powershell -ExecutionPolicy Bypass -File tools/build_integration_diagnostics.ps1`.

- Arduino ESP32 Core 3.3.11; FQBN `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200`.
- DIO, 80 MHz, flash 16 MB Ä‘Æ°á»£c xÃ¡c minh báº±ng `esptool image-info`; OPI Ä‘Æ°á»£c xÃ¡c minh báº±ng resolved `dio_opi` SDK vÃ  `CONFIG_SPIRAM_MODE_OCT`.
- Build PASS: 349,819 B chÆ°Æ¡ng trÃ¬nh / app0 1,310,720 B; global RAM 22,852 B / 327,680 B.
- Binary 349,968 B, SHA-256 `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`; esptool v5.3.1 image checksum/hash há»£p lá»‡.
- Compiled default partition 3,072 B khá»›p byte vá»›i snapshot board `hardware/diagnostics/logs/20261221_COM7_partition_table.bin`.
- `tools/run_host_tests.ps1`: 10 C++ executables vÃ  30 Python tests PASS; kiá»ƒm tra lesson inventory PASS; audio path inventory 73, khÃ´ng cÃ³ lá»—i.
- PowerShell AST parse cho `tools/capture_uart_raw.ps1`: PASS. Backend tests khÃ´ng cháº¡y láº¡i vÃ¬ khÃ´ng cÃ³ backend change.
- Physical test: **NOT RUN**. ChÆ°a cÃ³ dÃ²ng Ä‘o Ä‘iá»‡n Ã¡p, dÃ²ng Ä‘iá»‡n hoáº·c nhiá»‡t Ä‘á»™ ngoÃ i chip.

Collector R9.3 dÃ¹ng Ä‘Æ°á»£c qua `powershell -ExecutionPolicy Bypass -File tools/capture_uart_raw.ps1 -Port COM7 -DurationSeconds 120 -MonitorUsb` (Ä‘á»•i port náº¿u Windows gÃ¡n khÃ¡c). NÃ³ lÆ°u raw UART, ASCII/hex, timestamp/byte events, USB snapshots vÃ  JSON tá»•ng há»£p cÃ¡c dÃ²ng HEALTH cÃ¹ng dáº¥u hiá»‡u brownout/watchdog/panic. KhÃ´ng báº­t `ProbeIntervalSeconds`: lá»‡nh `P` chá»‰ dÃ nh cho Stability Test.

## App-only preflight candidate â€” chÆ°a náº¡p

Theo default.csv, app0 lÃ  `[0x10000, 0x150000)`. Binary káº¿t thÃºc táº¡i `0x65710`; sector erase envelope tá»‘i Ä‘a lÃ  `[0x10000, 0x66000)`, náº±m trong app0 vÃ  khÃ´ng giao NVS, OTA metadata, bootloader hoáº·c partition table. Partition snapshot hiá»‡n cÃ³ khá»›p default.csv; trÆ°á»›c khi ghi váº«n cáº§n live preflight chip/COM/partition/OTA vÃ  xÃ¡c minh láº¡i hash.

Lá»‡nh dá»± kiáº¿n, **chÆ°a cháº¡y**:

```powershell
esptool.exe --chip esp32s3 --port COM7 --baud 115200 --before no-reset --after no-reset write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x10000 ".arduino-build-integration-r93/IntegrationDiagnosticsR93.ino.bin"
```

Readback/verify chá»‰ Ä‘á»c `[0x10000, 0x65710)` vÃ  Ä‘á»‘i chiáº¿u SHA-256 vá»›i binary. KhÃ´ng dÃ¹ng merged image, Arduino multi-image upload hoáº·c erase-flash. Rollback náº¿u cáº§n chá»‰ Ä‘Æ°á»£c xem xÃ©t báº±ng app0 trong backup Ä‘Ã£ xÃ¡c minh vÃ  cáº§n phÃª duyá»‡t riÃªng.

## Káº¿ hoáº¡ch physical test

Chá»‰ sau khi mapping vÃ  nguá»“n Ä‘Æ°á»£c xÃ¡c nháº­n, diagnostic Ä‘Æ°á»£c náº¡p báº±ng phÃª duyá»‡t riÃªng, vÃ  board/amp wiring qua kiá»ƒm tra an toÃ n:

1. A â€” 9 nÃºt + I2S káº¿t ná»‘i nhÆ°ng driver chÆ°a init; theo dÃµi UART/nhiá»‡t xu hÆ°á»›ng ngáº¯n.
2. B â€” enable nÃºt; xÃ¡c minh mask/sá»± kiá»‡n nhanh, khÃ´ng láº·p 64 masks.
3. C â€” giá»¯ nÃºt active, enable I2S; tone 440 Hz/500 ms rá»“i 880 Hz/500 ms, thao tÃ¡c nÃºt trong lÃºc phÃ¡t; kiá»ƒm UART, reset, heap.
4. D â€” náº¿u á»•n Ä‘á»‹nh: tÆ°Æ¡ng tÃ¡c 1 phÃºt, rá»“i 5 phÃºt; tá»‘i Ä‘a 10 phÃºt vá»›i tone ngáº¯n vÃ  khoáº£ng nghá»‰.
5. E â€” stop audio, disable/re-enable I2S, kiá»ƒm nÃºt vÃ  stop all. KhÃ´ng xem lá»‡nh stop lÃ  thay cho ngáº¯t nguá»“n.

Dá»«ng vÃ  yÃªu cáº§u ngáº¯t nguá»“n náº¿u board nÃ³ng báº¥t thÆ°á»ng, COM máº¥t, brownout/reset láº·p láº¡i hoáº·c cÃ³ mÃ¹i. KhÃ´ng cá»‘ Ã½ tÃ¡i hiá»‡n tráº¡ng thÃ¡i nÃ³ng trÆ°á»›c Ä‘Ã¢y.

## Preflight cáº­p nháº­t 2026-12-21

NgÆ°á»i dÃ¹ng chá»n chuyá»ƒn ba dÃ¢y chá»©c nÄƒng vá» 15/16/17; viá»‡c chuyá»ƒn dÃ¢y chÆ°a Ä‘Æ°á»£c xÃ¡c nháº­n hoÃ n táº¥t. Snapshot host hiá»‡n chá»‰ cÃ³ COM3â€“COM6 lÃ  cá»•ng Bluetooth; khÃ´ng cÃ³ ESP32/CH340 COM7. VÃ¬ váº­y live chip/security/partition/OTA preflight chÆ°a cháº¡y, flash BLOCKED.

Offline preflight PASS: binary váº«n 349,968 B vÃ  SHA-256 ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF; image-info DIO/80 MHz/16 MB há»£p lá»‡; compiled default partition 3,072 B byte-match snapshot board. Candidate write data [0x10000,0x65710), sector envelope [0x10000,0x66000), bÃªn trong app0 [0x10000,0x150000), khÃ´ng giao NVS [0x9000,0xE000) hoáº·c OTA metadata [0xE000,0x10000). OTA snapshot 8,192 B chá»‰ lÃ  báº±ng chá»©ng lá»‹ch sá»­, khÃ´ng pháº£i live state. Log offline: hardware/diagnostics/logs/20261221_R93_offline_preflight.txt.

KhÃ´ng build láº¡i, khÃ´ng má»Ÿ Serial/khÃ´ng reset board, khÃ´ng ghi flash. Cáº§n COM thá»±c táº¿ hiá»‡n diá»‡n vÃ  live preflight no-reset; sau Ä‘Ã³ trÃ¬nh lá»‡nh/pháº¡m vi cuá»‘i Ä‘á»ƒ xin phÃª duyá»‡t ghi R9.3. Board tá»«ng nÃ³ng khi ná»‘i táº£i nÃªn preflight/flash tiáº¿p theo cáº§n board tráº§n, HW-131 táº¯t vÃ  khÃ´ng cáº¥p nguá»“n Ä‘á»“ng thá»i.

## Quyáº¿t Ä‘á»‹nh GPIO vÃ  checkpoint preflight má»›i nháº¥t

NgÆ°á»i dÃ¹ng chá»n chuyá»ƒn ba dÃ¢y Study/Practice/Submit sang GPIO15/16/17, giá»¯ nguyÃªn sÃ¡u nÃºt Braille vÃ  I2S theo R9.2. ÄÃ¢y lÃ  quyáº¿t Ä‘á»‹nh mapping, chÆ°a pháº£i xÃ¡c nháº­n Ä‘Ã£ hoÃ n táº¥t Ä‘á»•i dÃ¢y. KhÃ´ng enable buttons trÆ°á»›c khi ngÆ°á»i dÃ¹ng bÃ¡o dÃ¢y Ä‘Ã£ chuyá»ƒn vÃ  Ä‘Ã£ kiá»ƒm tra khi board máº¥t toÃ n bá»™ nguá»“n.

Artifact R9.3 Ä‘Æ°á»£c kiá»ƒm tra ngoáº¡i tuyáº¿n láº¡i, khÃ´ng build láº¡i: 349,968 byte; SHA-256 `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`; image-info PASS (ESP32-S3, DIO, 80 MHz, 16 MB). Partition image compiled 3,072 byte khá»›p byte vá»›i snapshot partition board Ä‘Ã£ lÆ°u. app0 `[0x10000,0x150000)`; binary data `[0x10000,0x65710)`; sector erase envelope `[0x10000,0x66000)`. NVS `[0x9000,0xE000)` vÃ  OTA metadata `[0xE000,0x10000)` náº±m ngoÃ i pháº¡m vi. ÄÃ¢y má»›i lÃ  offline preflight; chÆ°a cÃ³ truy váº¥n live cho chip/security/partition/OTA.

Táº¡i snapshot host gáº§n nháº¥t, chá»‰ COM3â€“COM6 Bluetooth hiá»‡n diá»‡n; COM USB-UART ESP32 khÃ´ng cÃ³ trong danh sÃ¡ch. KhÃ´ng má»Ÿ Ä‘Æ°á»£c phiÃªn live preflight, khÃ´ng reset, khÃ´ng ghi flash. R9.3 váº«n chÆ°a Ä‘Æ°á»£c náº¡p. Cáº§n board tráº§n, HW-131 táº¯t/cÃ¡ch ly dÆ°Æ¡ng, ngoáº¡i vi rÃºt khá»i ESP32 Ä‘á»ƒ preflight app-only an toÃ n do tá»«ng cÃ³ bÃ¡o cÃ¡o nÃ³ng báº¥t thÆ°á»ng. Sau khi cá»•ng tháº­t hiá»‡n diá»‡n, pháº£i cháº¡y láº¡i kiá»ƒm tra hash vÃ  live read-only chip/security/partition/OTA. Sau Ä‘Ã³ má»›i trÃ¬nh lá»‡nh cuá»‘i Ä‘á»ƒ ngÆ°á»i dÃ¹ng phÃª duyá»‡t rÃµ rÃ ng viá»‡c ghi R9.3; phÃª duyá»‡t trÆ°á»›c Ä‘Ã¢y cho R9.2 khÃ´ng Ã¡p dá»¥ng cho artifact R9.3.

KhÃ´ng cÃ³ bÃ i test pháº§n cá»©ng R9.3 nÃ o má»›i Ä‘Æ°á»£c cháº¡y. Káº¿t quáº£ build/regression trÆ°á»›c Ä‘Ã³ váº«n giá»¯ nguyÃªn: build R9.3 PASS, host 10 C++ executables + 30 Python PASS; khÃ´ng cháº¡y láº¡i vÃ¬ source/artifact khÃ´ng Ä‘á»•i. Nhiá»‡t, Ä‘iá»‡n Ã¡p vÃ  dÃ²ng Ä‘iá»‡n váº«n `NOT VERIFIED`; integrated buttons + I2S `NOT RUN`; production readiness váº«n false.

## Live preflight attempt â€” COM7 I/O error

Windows xÃ¡c nháº­n COM7 lÃ  `USB Serial Device`, VID/PID `1A86:55D3`, instance `USB\\VID_1A86&PID_55D3\\5B3E035953`, PnP OK. SerialPort.Open á»Ÿ 115200 8N1, DTR/RTS off Ä‘Ã£ tráº£ vá» thÃ nh cÃ´ng. ÄÃ£ thá»­ `help` vÃ  `status` (khÃ´ng báº­t driver ngoáº¡i vi), nhÆ°ng Close nÃ©m IOException `A device attached to the system is not functioning`. Buffer serial khÃ´ng ká»‹p Ä‘Æ°á»£c lÆ°u nÃªn pháº£n há»“i help/status lÃ  **NOT VERIFIED**; khÃ´ng kháº³ng Ä‘á»‹nh lá»‡nh Ä‘Ã£ Ä‘Æ°á»£c MCU nháº­n. Passive enumeration sau lá»—i váº«n tháº¥y COM7/PnP OK. VÃ¬ váº­y live preflight dá»«ng, khÃ´ng vÃ o Download Mode, khÃ´ng gá»i esptool, khÃ´ng ghi flash.

Artifact Ä‘Æ°á»£c hash láº¡i: 349,968 B, SHA-256 `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`. KhÃ´ng build/regression láº¡i. Log thao tÃ¡c: `hardware/diagnostics/logs/20261221_COM7_R92_preflight_attempt.txt`. KhÃ´ng cÃ³ káº¿t luáº­n linh kiá»‡n há»ng; cáº§n cÃ¡ch ly peripheral vÃ  á»•n Ä‘á»‹nh COM trÆ°á»›c khi tiáº¿p tá»¥c.

## COM7 board-only open failure â€” 2026-12-21

User confirmed all power was removed before isolating peripherals; current board is bare and USB-only, not abnormally hot. PnP identifies COM7 as CH340 VID 1A86/PID 55D3, ProblemCode 0. One 115200 8N1 open with DTR/RTS false failed immediately with â€œA device attached to the system is not functioningâ€; no bytes captured and no help/status sent. An earlier sessionâ€™s Close also failed with that message. No reset or ROM query followed. Windows reports signed Microsoft `usbser` driver 10.0.26100.2454; no likely serial client was found, though no exhaustive handle tool is installed. R9.3 hash/size remains verified; no build or write. Log: `hardware/diagnostics/logs/20261221_COM7_usbser_open_failure.txt`. Next isolate cable/host port one at a time before further serial access.
## R9.3 written; verify-flash PASS â€” 2026-12-21

Sau phÃª duyá»‡t rÃµ rÃ ng, R9.3 Ä‘Æ°á»£c ghi app-only vÃ o 0x10000 qua COM10. esptool xÃ¡c nháº­n chá»‰ xÃ³a envelope `[0x10000,0x66000)` vÃ  ghi 349,968 B; write hash verified. PhiÃªn `verify-flash` Ä‘á»™c láº­p cÅ©ng bÃ¡o digest matched. Má»™t láº§n `read-flash` bá»• sung dá»«ng vá»›i `No more data to read from the serial port`, khÃ´ng táº¡o readback hoÃ n chá»‰nh; khÃ´ng láº·p láº¡i vÃ¬ verify-flash Ä‘á»™c láº­p Ä‘Ã£ PASS. COM10 váº«n PnP OK/ProblemCode 0. KhÃ´ng rollback. Board cÃ²n trong ROM; chá» ngÆ°á»i dÃ¹ng nháº¥n RST Ä‘á»ƒ thu BOARD_ONLY trÆ°á»›c khi ná»‘i láº¡i ngoáº¡i vi. Chi tiáº¿t `hardware/diagnostics/logs/20261221_COM10_R93_write_verify_summary.md`.
## R9.3 application console routing

Inspected `.arduino-build-integration-r93/compile_commands.json` and Arduino ESP32 Core 3.3.11 `HardwareSerial.h`: build defines `ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=0`; Core maps `Serial` to `Serial0`/UART0 when CDC-on-boot is zero. Therefore the native USB COM10 ROM/download endpoint is not expected to carry R9.3 application `Serial` output. Do not treat an empty COM10 application capture as boot failure. To verify banner/BOARD_ONLY, collect UART0 through the boardâ€™s USB-UART connector. With peripherals still isolated and one supply only, switch cable while power is disconnected; then identify the actual COM and test it once. CAPTURE_READY/RST is deferred until the UART0 collector can open the port.
## Native USB diagnostic variant R9.3-USB â€” 2026-12-22

Existing UART0 R9.3 binary is preserved in `hardware/diagnostics/artifacts/IntegrationDiagnosticsR93_UART0.bin` with original hash. R9.3-USB uses a separate sketch/build directory and exact Arduino 3.3.11 menu options `CDCOnBoot=cdc`, `USBMode=hwcdc`; compile defines confirm both enabled. Source differs only in diagnostic banner; same centralized GPIO R9.2, BOARD_ONLY, confirmation gates, button polling/debounce, I2S task/tone, stop and telemetry. No `while(!Serial)`; CDC Core write retries are bounded. Build PASS, image-info PASS, partition exact match. USB artifact 366,272 B SHA-256 `9B364F682AF87E0213FFDB5404342CF2A25E50FAA355DADE8B765A3827D1EF7C`. Payload `[0x10000,0x696C0)`, sector envelope `[0x10000,0x6A000)`. Host tests 10 C++ + 32 Python PASS. Native USB COM10 live chip-id succeeded; no-reset ROM. No USB artifact write/runtime/peripheral tests yet. Awaiting explicit approval for this artifact. Build record: `hardware/diagnostics/logs/20261222_R93_USB_build_preflight.txt`.
## R9.3-USB live preflight â€” 2026-12-22

COM10 Native USB VID 303A/PID1001 PnP OK/ProblemCode 0; current chip-id, flash-id (via RAM stub) and security queries succeeded no-reset. A single `flash-id --no-stub` attempt got ROM `Bad data length` while configuring SPI; normal bounded stub query succeeded with 16 MiB result. Previously read live partition/OTA remains current because only app0 was written by R9.3 UART; seq 1 selects app0. Current R9.3-USB hash/size rechecked; no source changes since build. Fresh live log `hardware/diagnostics/logs/20261222_R93_USB_live_preflight.txt`. R9.3-USB write is NOT RUN and waits for exact approval.
## Checkpoint 2026-12-22 â€” R9.3-USB runtime boot verified

Native USB collector script `tools/capture_native_usb_r93.ps1` passed PowerShell parser validation (one interpolation syntax fix; no firmware source/artifact change). With the board in ROM Download Mode, collector opened COM10 (VID 303A/PID 1001, PnP ProblemCode 0), DTR/RTS disabled. After operator RST it observed one expected USB re-enumeration and reopened COM10. Raw capture: `hardware/diagnostics/logs/20261221T184104133Z_native_usb_r93.bin` (16,156 B; SHA-256 `24CF36CBA0756355A993C496A8F30183256009B6A129BDFD8198D2ECC15B9B5F`), with ASCII/hex/events/JSON sidecars. Actual output verifies ROM SPI_FAST_FLASH_BOOT, `BRAILLEBUDDY IntegrationDiagnostics R9.3-USB`, `STATE BOARD_ONLY`, `GPIO_REV=9.2`, help, status, pins, health and monitor start/stop. No external peripheral initialization occurred.

Runtime observation: uptime increased from 75 ms to 51,078 ms with repeated one-second telemetry; no reset/boot banner recurrence after application startup. Reset reason was printed as `OTHER(11)` by this diagnosticâ€™s limited name mapping (raw numeric evidence only; do not interpret it as a named fault without mapping verification). PSRAM found: YES, 8,388,608 B; free PSRAM observed 8,385,952 B after startup. Free heap 344,768 B, minimum 339,620 B, largest internal block 286,708 B; no trend loss in the captured lines. Internal temperature API reported 23.6â€“24.6 Â°C trend-only. Buttons/I2S remained OFF, counters/errors zero. Collector recorded one expected read-abort during USB re-enumeration and zero close errors; it recovered and completed. This is a short runtime boot check, not a new soak test or peripheral acceptance.

R9.3-USB app-only write and independent verify-flash are PASS under the userâ€™s explicit authorization; exact write/verify evidence is in `hardware/diagnostics/logs/20261222_R93USB_write.txt` and `..._verify.txt`. The UART R9.3 and R9.2 artifacts remain preserved. No bootloader, partition table, NVS, OTA metadata, app1 or eFuse was written. Next is power-off wiring inspection, then button/I2S staged integration only. Stop immediately on abnormal heat, supply symptoms, repeated reset or COM loss. `production_ready=false`.

## GPIO nÃºt R9.2 trÃªn R9.3-USB â€” capture 2026-12-22

NgÆ°á»i dÃ¹ng ná»‘i láº¡i chÃ­n nÃºt theo 39/40/41/42/2/1/15/16/17, GND chung; MAX98357A vÃ  pháº§n cá»©ng khÃ¡c váº«n cÃ¡ch ly. Host collector `tools/capture_native_usb_button_test.ps1` má»Ÿ Native USB COM10, gá»­i `status`, `health`, `enable buttons`, xÃ¡c nháº­n `confirm buttons`, rá»“i `monitor start`. Firmware tráº£ `BUTTONS ACTIVE`; vÃ¬ váº­y driver/init Ä‘Æ°á»£c xÃ¡c nháº­n PASS. Hai capture tiáº¿p theo khÃ´ng ghi nháº­n cáº¡nh nháº¥n/tháº£ nÃ o (`button_events=0`, `braille_mask=0`, `uart_lost=false`, khÃ´ng cÃ³ lá»—i Ä‘Ã³ng cá»•ng). Do khÃ´ng cÃ³ sá»± kiá»‡n Ä‘áº§u vÃ o trong log, thao tÃ¡c nháº¥n váº­t lÃ½ lÃ  NOT RUN/NOT OBSERVED, khÃ´ng pháº£i FAIL; khÃ´ng thá»ƒ Ä‘Ã¡nh giÃ¡ chÃ­n nÃºt hay chord tá»« hai lÆ°á»£t nÃ y.

Trong capture thá»© nháº¥t, status ban Ä‘áº§u lÃ  BOARD_ONLY rá»“i nÃºt Ä‘Æ°á»£c báº­t; capture thá»© hai status thá»±c táº¿ `ACTIVE`, nhÆ°ng collector phiÃªn báº£n Ä‘áº§u chá»‰ nháº­n `BOARD_ONLY` trong cá» metadata. ÄÃ£ sá»­a parser Ä‘á»ƒ nháº­n cáº£ `ACTIVE`; log thÃ´ váº«n giá»¯ nguyÃªn. Cáº£ hai raw log vÃ  checksum: `20261221T185437702Z_r93usb_buttons.bin` 25,322 B SHA-256 `0855CE734F66FB35409987C2EB2431C738EA2779ACB45A371523E502200C7061`; `20261221T185644219Z_r93usb_buttons.bin` 16,884 B SHA-256 `4E33375C851E2259268B01FB2BB4EAB3362DA17C16569179FBDBC8A22A2000EF`. ASCII/hex/events/JSON sidecars cÃ¹ng thÆ° má»¥c. Trong cáº£ hai lÆ°á»£t, uptime tÄƒng liÃªn tá»¥c; heap free/min/largest 344,768/339,620/286,708 B; PSRAM 8 MiB, free khoáº£ng 8,385,952 B; nhiá»‡t Ä‘á»™ ná»™i bá»™ trend-only khoáº£ng 24.6â€“25.6 Â°C. COM10 khÃ´ng rá»›t, khÃ´ng tháº¥y reset hoáº·c lá»—i nguá»“n. Nhiá»‡t Ä‘á»™/dÃ²ng/Ä‘iá»‡n Ã¡p Ä‘o báº±ng thiáº¿t bá»‹ ngoÃ i: NOT VERIFIED. I2S váº«n OFF; MAX98357A chÆ°a káº¿t ná»‘i.

Collector parser sau metadata fix: PASS; khÃ´ng build firmware vÃ  khÃ´ng cháº¡y láº¡i regression vÃ¬ chá»‰ Ä‘á»•i collector. Tiáº¿p theo cáº§n má»™t lÆ°á»£t thao tÃ¡c nÃºt thá»±c táº¿ cÃ³ sá»± kiá»‡n xÃ¡c nháº­n trÆ°á»›c khi thÃªm MAX98357A. Sau khi ngáº¯t toÃ n bá»™ nguá»“n, kiá»ƒm tra nguá»“n vÃ  dÃ¢y ampli rá»“i má»›i tiáº¿p tá»¥c. `production_ready=false`.

## Follow-up button capture â€” 2026-12-22

Two additional windows on Native USB COM10 (`USB\VID_303A&PID_1001`) kept R9.3-USB alive with buttons ON and I2S OFF. Each received `status`, `health` and monitor start/stop without UART loss. The fixed collector now recognizes status `ACTIVE`; PowerShell parser PASS. Both captures reported zero debounced button events and Braille mask 0. Since no press/release appeared in UART, physical actuation was not evidenced in these windows: button/chord functional result remains NOT VERIFIED (NOT OBSERVED, not FAIL). Do not proceed to claim button PASS. Logs: `20261221T185644219Z_r93usb_buttons.bin` (16,884 B, SHA-256 `4E33375C851E2259268B01FB2BB4EAB3362DA17C16569179FBDBC8A22A2000EF`) and `20261221T185844864Z_r93usb_buttons.bin` (12,805 B, SHA-256 `14AB90F5DD6EAC2915A2B36424528B8AAF624535DFA6BD0D0B85052C18CD9DF8`). Health stayed at heap free/min/largest 344,768/339,620/286,708 B, PSRAM found 8 MiB, trend temperature 24.6â€“25.6 Â°C, no reset/I2S/init errors; COM stayed open. Physical voltage/current and calibrated temperature remain NOT VERIFIED. MAX98357A remains isolated. Capture files include binary, ASCII, hex, events, JSON sidecars. Keep no additional hardware active; resume with an observed button action before MAX/I2S concurrency acceptance. `production_ready=false`.


## Repeated capture — observed 9-button and Braille-chord activity

On 2026-12-22, while the operator actuated the keys, Native USB COM10 captured 28 debounced press/release events across the nine configured buttons. Single presses were observed for DOT1–DOT6 (GPIO 39/40/41/42/2/1), STUDY 15, PRACTICE 16 and SUBMIT 17. Dot combinations produced simultaneous nonzero masks, including mask 6 (DOT2+DOT3), mask 20 (DOT3+DOT5), and mask 12 (DOT3+DOT4); the exact reported edges are preserved in the raw log. This is a quick functional check, not a 64-mask sweep.

Capture `hardware/diagnostics/logs/20261221T190100155Z_r93usb_buttons.bin`: 14,216 B, SHA-256 `DC98F69CF6F5363450200C981AEC4A0C1EA34C37A56137AD69B3EF29708D2B7D`; ASCII, hex, events and JSON sidecars are adjacent. COM10 stayed open, `uart_lost=false`, no close/session errors, no observed reset. Uptime advanced 1,160,251–1,204,764 ms. Heap free/min/largest internal 344,768/339,620/286,708 B; PSRAM 8 MiB (free 8,385,952 B); temperature trend 24.6–25.6 °C. I2S remained OFF, tones/errors remained zero. Thus nine button GPIOs and sampled chords PASS quick functional test; concurrent button+I2S remains NOT RUN. External power/current/calibrated temperature remain NOT VERIFIED. Next: power off before connecting MAX98357A, verify labeled pins/supply/speaker wiring, then low-amplitude tones with buttons enabled. `production_ready=false`.

## R9.3-USB buttons + I2S integration — 2026-12-22

User confirmed USB is the sole ESP32 supply; HW-131 5 V is not joined to USB; MAX98357A breakout is powered from ESP32 3V3, common GND, DIN/BCLK/LRC GPIO18/8/6, speaker wired across SPK+/SPK−, no abnormal heat reported. R9.3-USB rebooted normally after power-off rewiring. Native USB COM10 remained available; raw capture `hardware/diagnostics/logs/20261222T080116427Z_r93usb_buttons.bin`, 23,199 B, SHA-256 `4B0D51A85C13C452A128982F963A4A43F95031DEFC5464B156DB9CAF36990544` with ASCII/hex/events/JSON sidecars.

Baseline before peripheral drivers: status BOARD_ONLY; uptime 578 ms; heap free/min/largest internal 344,768/339,620/286,708 B; PSRAM found 8 MiB, free 8,386,096 B; temperature trend 24.6 °C. Buttons enable confirmation succeeded. I2S init succeeded at 16 kHz, PCM16 mono, configured low amplitude 900. Firmware reported `TONE_START` and `TONE_DONE` for 440 and 880 Hz at 500 ms, and later two 2,000 ms tones plus one 500 ms tone during resource recovery; `i2s_errors=0`, `init_errors=0`. User reports **no audible output**. Thus driver init and writes are PASS at the software API level, while acoustic playback is FAIL/NOT HEARD; root cause is not established. No button events occurred during tone windows, so concurrent button-during-tone is NOT RUN/NOT VERIFIED.

With buttons and I2S active but tone idle, the planned first integrated stability window ran about 60 seconds (telemetry uptime roughly 12,109–72,109 ms within this boot). Heap free/min/largest held at 336,948/331,800/286,708 B while I2S task existed; PSRAM free 8,385,952 B; internal temperature trend 24.6 °C; no reset, brownout text, UART loss or driver error. User reported no abnormal heat. The 5- and 10-minute stages are BLOCKED pending audible-output diagnosis and button concurrency, not accepted by extrapolation.

Resource recovery: `stop audio`/`disable i2s` ended the driver and restored pins to INPUT; heap free returned to 344,736 B. I2S then reinitialized, another low-amplitude tone completed, and `stop all` disabled I2S and buttons; status returned BOARD_ONLY. Repeated lifecycle and cleanup PASS; no I2S/init errors. No source firmware/build/flash change. Power/current/calibrated temperature remain NOT VERIFIED.

Before another acoustic trial, inspect the actual breakout silk/schematic while unpowered, especially whether `SD`, `SD_MODE`, or shutdown is tied low; the Analog Devices datasheet states low SD_MODE places the IC in shutdown. Do not change that pin or increase tone amplitude until its breakout wiring/default is identified. Current diagnostic state after stop all: BOARD_ONLY, buttons OFF, I2S OFF. `production_ready=false`.

## I2S no-audio root-cause review — SD_MODE and slot selection (2026-12-22)

No hardware/code changes in this review. The installed R9.3-USB tone path calls `I2SClass::begin(I2S_MODE_STD, 16 kHz, PCM16, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_BOTH)` and writes one mono sine sample stream. Arduino ESP32 Core 3.3.11 source/docs state TX mono + `I2S_STD_SLOT_BOTH` transmits the mono source to both wire slots. The legacy `AudioPlayer.h` and legacy `SD_WAV_I2S_Test.ino` use the same mono/BOTH configuration. The separate legacy stereo-only test explicitly interleaves left/right samples at peak 9000 and different legacy pins; it does not imply the present R9.2 mapping or amplitude should change. R9.3 peak PCM amplitude 900 is one tenth of that legacy tone test (20 dB lower in sample amplitude), so a quiet/unheard result does not alone prove a channel-format fault.

The official MAX98357A/MAX98357B datasheet specifies an internal 100 kΩ ±8% pulldown on SD_MODE; low SD_MODE shuts the output down. SD_MODE also selects channel: direct HIGH selects left, a ~210.2 kΩ pull-up to 3.3 V selects right, and a ~634 kΩ pull-up selects the left/right average; those resistor recommendations are for the IC’s reference circuit and must not be applied blindly to an unidentified breakout. Since the user reports breakout `SD` is unwired, shutdown is a strong candidate if the breakout has no external pull-up. Actual breakout pull network/model is NOT VERIFIED. GAIN unwired was intentionally left at board default and must remain unchanged. Do not connect SD to 5 V.

Before a new acoustic test, obtain the breakout model/schematic or a clear photo of its top/bottom silk and components (power off before moving/handling wires). Confirm whether `SD` is the IC SD_MODE pin and whether a board-level pull-up/down is present. Only after that evidence should a safe control level be chosen. The current diagnostic already duplicates mono into both slots, so no stereo-source firmware change is justified by channel selection alone. Keep the current 900 amplitude; do not increase arbitrarily. Current run evidence still stands: software I2S init/write and resource recovery PASS; user-heard acoustic output NOT HEARD; no root cause confirmed; no 5/10-minute stability acceptance; buttons+I2S press concurrency NOT RUN. Source: Analog Devices MAX98357A/MAX98357B datasheet (SD_MODE sections, pp. 15–17), Arduino ESP32 Core 3.3.11 ESP_I2S implementation and Arduino I2S documentation. `production_ready=false`.


## Follow-up acoustic test ? MAX VIN moved to ESP32 5 V (2026-12-22)

User updated only the amplifier supply route: MAX98357A breakout VIN now connects directly to the ESP32 5V pin; HW-131 is off. Shared GND, DIN GPIO18, BCLK GPIO8, LRC GPIO6, speaker across SPK+/SPK?; SD and GAIN remain unwired. User confirmed no abnormal heat, smell, reset or COM loss before the test. No wiring was changed during this run. The prior report line saying the MAX breakout was powered from 3V3 is superseded for this run; actual voltage at the breakout under load was not measured.

Native USB COM10 enumerated as `USB\VID_303A&PID_1001`, PnP OK / ProblemCode 0. At 115200 8N1, DTR/RTS off, the collector received status and health. Baseline: BOARD_ONLY, buttons OFF, I2S OFF; heap free/min/largest internal 344,736/331,800/286,708 B; PSRAM 8,388,608 B, free 8,385,952 B; internal temperature trend 26.6 ?C; I2S/init errors 0. Diagnostic uptime advanced continuously and no reset or COM loss was observed during the short capture.

I2S was initialized through the existing `enable i2s` then `confirm i2s` gate. Firmware reported 16 kHz PCM16 mono and amplitude_pcm=900. Both `tone 440 500` and `tone 880 500` returned TONE_START/TONE_DONE; `i2s_errors=0`, no init error. The user reported **no audible tone from either frequency**. Therefore serial/API transmission PASS, acoustic output NOT HEARD (functional audio FAIL for this trial), root cause remains unconfirmed.

During I2S active, free heap was 336,948 B (about 7,788 B lower); after disable it returned to 344,736 B. Minimum and largest internal block remained 331,800/286,708 B. PSRAM stayed 8 MiB/free 8,385,952 B, temperature telemetry stayed 26.6 ?C. `disable i2s` reported driver ended and pins returned to INPUT; status returned BOARD_ONLY. Monitoring was explicitly stopped. No current/voltage meter values were collected.

Evidence: raw receive `hardware/diagnostics/logs/20261222T091651144Z_r93usb_i2s_quick.bin` (3,412 B; SHA-256 `42D45151E5628E6AAE0DEF335DB82E242D3A800A88BA479BC6783701C77992EB`) with ASCII, hex, events and JSON adjacent. Stop/cleanup log `hardware/diagnostics/logs/20261222T091740047Z_r93usb_i2s_monitor_stop.txt` (SHA-256 `D94EB5EA828FDF94BA0B25CA484BAA3EE85280A452A0F3B232544CB56E9E20DE`). No build, flash, regression, GPIO, gTTS or legacy changes.

The unchanged wiring and source make this a one-variable supply-route trial versus the earlier 3V3-fed report. It still produced no audible output; software confirms both I2S slots are written, and legacy `AudioPlayer.h` plus `SD_WAV_I2S_Test.ino` use the same mono + `I2S_STD_SLOT_BOTH` setup. Channel-selection mismatch is therefore less likely, though not physically measured. The most actionable unresolved point is breakout `SD`/`SD_MODE`: the MAX98357A datasheet says low SD_MODE is shutdown; with SD left unwired, the breakout?s pull network/default is unknown. Do not connect SD to 5V or alter it until exact breakout circuitry is identified.

Status: I2S driver initialization/write PASS; resource cleanup PASS; acoustic output FAIL/NOT HEARD in both supply-route trials; buttons during tone NOT RUN in this follow-up; integrated stability 5/10 min BLOCKED; breakout SD_MODE state NOT VERIFIED; module VIN voltage/current NOT VERIFIED; calibrated temperature NOT VERIFIED. `production_ready=false`.

## Phase C: nhận dạng breakout và R9.6-USB — 2026-12-22

Ảnh người dùng: breakout MAX98357A tím, 7 chân; đọc được LRC/BCLK/DIN/SD/Vin, silk "vin 2.5-5.5V", "Default 9db Gain & (L+R)/2 out". Điện trở cạnh SD có vẻ mang mã 105 (1 MΩ; ảnh mờ, chưa đo). Silk và điện trở phù hợp với thiết kế tự bật khi SD để hở, nên giả thuyết SD_MODE shutdown yếu đi nhưng chưa loại trừ.

Giả thuyết mới: tone cũ biên độ 900/32768 (khoảng -31 dBFS) quá nhỏ. WAV gTTS đã kiểm có đỉnh 14874–18492. Dây loa vít trực tiếp, chưa kiểm độ tiếp xúc.

R9.6-USB = R9.5 + `tone <Hz> <ms> <amp ≤8000>` và `play <wav> <volume>`; âm thanh chạy task riêng, SD vẫn chỉ đọc. Build PASS; host 10 C++ và 47 Python PASS. Artifact `hardware/diagnostics/artifacts/IntegrationDiagnosticsR96_USB.bin`, 467904 B, SHA-256 `7DDA9D86BCD8BBC5A07E670AEC5AECAAA299F4024C697EB182E822112F457174`; payload `[0x10000,0x823C0)`, erase `[0x10000,0x83000)`. CHƯA FLASH.

Kế hoạch: SD nối 3V3 HW-131 (ép bật, kênh trái; firmware ghi cả hai slot), VIN 5V HW-131, GND chung, DIN18/BCLK8/LRC6.

## R9.6 đã flash trên board trần — 2026-12-22

App-only write và verify-flash PASS (digest matched), log `20261222T153732Z_r96_write_verify.txt`; runtime R9.6-USB PASS, log `20261222T153748977Z_r94_runtime.*`. Khi tháo hết ngoại vi, USB mở và phản hồi bình thường với cùng board. Điều này hướng nghi ngờ tới dây/ngoại vi/thứ tự nguồn, nhưng chưa xác định được phần nào. Nối lại từng nhóm và kiểm USB sau mỗi nhóm. Âm thanh NOT_RUN với loa.

## Loa kêu lần đầu — 2026-12-22

Người dùng xác nhận nghe được tone, tiếng hơi rè. Phát 1 kHz, 1 s, biên độ 900/2000/4000/8000, hai lượt; 8/8 `result=OK`, `i2s_errors=0`, USB ổn định. Log `20261222T154446554Z_r94_runtime.*`. Cấu hình theo người dùng: MAX98357A VIN 5V và SD 3V3 từ HW-131, GAIN hở, GND chung qua jumper rail; OLED/nút/HW-125 tháo rời.

Âm ra: PASS_USER_CONFIRMED. Chất lượng: rè, nguyên nhân NOT_VERIFIED (chưa rõ mức nào rè; nghi dây loa, loa trần rung, nguồn 5V hoặc jumper dài). So với lần không nghe thấy đã đổi cùng lúc SD_MODE, nguồn VIN, biên độ và dây nên không kết luận được yếu tố nào là nguyên nhân.

## WAV từ microSD — 2026-12-22

`/audio/letters/a.wav` phát trọn ở 40% và 80%, hai lượt, `result=OK`, `i2s_errors=0`, đọc SD lâu nhất 10,4 ms (log `20261222T154659844Z`, `20261222T154744950Z`). Người dùng nghe được, còn hơi rè; sẽ thay loa khác có đầu JST. Độ rõ lời nói chưa được xác nhận. Nguyên nhân rè NOT_VERIFIED.

Còn lại ở mức linh kiện: LED GPIO7; tất cả ngoại vi đồng thời; đủ 64 mask (đã thấy 31/64, log ngày 22-12); WiFi; rút/lắp thẻ khi chạy; nguồn độc lập và nhiệt.
