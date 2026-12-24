# Ma tráº­n kiá»ƒm thá»­ vÃ  nghiá»‡m thu

## GPIO Revision 9.2 â€” káº¿t quáº£ source/build hiá»‡n hÃ nh (2026-12-20)

| ID | Kiá»ƒm thá»­ | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|---|
| SW-GPIO-R92-MAP | ChÃ¢n trung tÃ¢m Ä‘Ãºng user mapping, 19 pin unique, GPIO cáº¥m loáº¡i trá»« | PASS | C++ compile-time/static host test; whitelist cho 39â€“42 Ä‘Æ°á»£c sá»­a sau lá»—i assertion ban Ä‘áº§u |
| SW-GPIO-R92-DIAGRAM | Wiring diagram/BOM | PASS | `test_gpio_revision.py` xÃ¡c nháº­n buttons/GND, OLED, SD, I2S logic pins, LED7 |
| BUILD-MASTER-R92 | Master Core 3.3.11, default.csv, DIO/OPI | PASS | 1,145,939/1,310,720 B app; 61,428 B RAM; bin 1,146,080 B |
| BUILD-DIAG-R92 | HardwareDiagnostics Core 3.3.11, default.csv, DIO/OPI | PASS | 1,012,871/1,310,720 B app; 48,364 B RAM; bin 1,013,024 B |
| SW-BOARD-PSRAM-NOREPEAT | `test board` avoids stress retest | PASS | Regression checks that board command only reports; explicit `test psram` retained |
| SW-HOST-R92 | Host regression | PASS | 10 C++ executables + 26 Python tests; 29 letters/6 lesson inventory; 73 audio paths |
| SW-BACKEND-R92 | Backend pytest | PASS | 7 passed, Starlette/httpx deprecation warning |
| PREFLIGHT-IMAGE-R92 | Artifact header/hash/size | PASS | esptool 5.3.1 image-info: ESP32-S3, 16 MB, DIO/80 MHz; image integrity valid |
| PREFLIGHT-BACKUP-R92 | Compiled partition + OTA metadata vs protected backup | PASS | 16 MiB size, partition table exact match; otadata seq=1 CRC-valid selects app0 |
| PREFLIGHT-LIVE-R92 | COM/chip/security/partition read immediately before upload | BLOCKED | COM9 absent; same CH340 enumerated COM7; user currently cannot enter ROM Download Mode; no serial query issued |
| SW-SD-GTTS-R92 | Staged gTTS SD package and all WAVs | PASS | `validate_sdcard.py --root sdcard_gtts_dev`: 0 problems; validator called with staged manifest: 73 WAVs, 0 problems; package remains development-only |
| HW-SOAK-600S | Stability Test soak | PASS retained | Earlier firmware: 599 heartbeats/600 s, no rerun |
| HW-COLD-BOOT-10 | Stability Test cold boot | PASS retained | 10/10 earlier firmware; no rerun |
| HW-PSRAM-OPI | OPI 8 MiB and bounded 64 KiB readback | PASS retained | Earlier valid diagnostic; no rerun, no anomaly |
| HW-BRAILLE-R92-INTEGRATION | Six dots read on new firmware | NOT_TESTED | Mapping same as previous user-confirmed basic test; needs R9.2 diagnostic |
| HW-FUNCTION-R92 | Study/Practice/Submit 15/16/17 | NOT_TESTED | Await diagnostic upload |
| HW-OLED-R92 | I2C scan/display 4/5 | NOT_TESTED | Await diagnostic upload |
| HW-SD-R92 | HW-125 9/10/11/12 | NOT_TESTED | Await diagnostic upload |
| HW-I2S-R92 | MAX98357A 18/8/6 | NOT_TESTED | Await diagnostic upload; begin low volume |
| HW-WAV-R92 | gTTS WAV from SPI SD | NOT_TESTED | Human pronunciation remains pending |
| HW-LED-R92 | Status LED GPIO7 | BLOCKED_CONFIRMATION | Need user confirmation wire moved from GPIO1 |
| HW-WIFI-R92 | Wi-Fi/reconnect | NOT_TESTED | Await diagnostic and approved local test credentials |
| HW-HTTPS-R92 | Backend HTTPS from Master | BLOCKED_DEPENDENCY | Needs provisioned CA/device auth and separate Master upload approval |
| HW-WARM-RESET | RST | NOT_VERIFIED | Existing test chronology ambiguous; deferred |

App-only preflight artifact: `HardwareDiagnostics.ino.bin`, 1,013,024 B, SHA-256 `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`; app0 `[0x10000,0x150000)`, expected write end `0x107520`, sector erase end exclusive `0x108000`. Compiled partition bytes 3072 and match verified backup table at 0x8000. Backup otadata seq=1 CRC-valid selects app0; prior bootloader DIO/80 MHz IDF 5.5.5 matches target; rollback is app0-only from verified backup. User approved this exact image subject to live preflight; current Download Mode unavailable, so no board write occurred.

## XÃ¡c minh má»›i nháº¥t â€” 2026-12-16

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| REC-UART-RAW | PASS | COM9 115200 8N1, 1960 byte raw + ASCII/hex/timestamp; SHA trong `FLASH_RECOVERY_ANALYSIS.md` |
| REC-CURRENT-BOOT-17S | PASS (cá»­a sá»• 17 giÃ¢y) | Boot DIO, `ESP32-S3 STABILITY TEST`, 17 `[ALIVE]`, khÃ´ng WDT trong cá»­a sá»•; khÃ´ng pháº£i test cháº¡y dÃ i |
| REC-RTCWDT-ROOT-CAUSE | BLOCKED | Log cÅ© cÃ³ image/entry khÃ¡c, lá»—i khÃ´ng tÃ¡i hiá»‡n trÃªn image hiá»‡n táº¡i; chá» má»‘c náº¡p vÃ  test dÃ i |
| REC-FULL-16M-BACKUP | PASS | 16.777.216 byte, SHA-256 `CC34D4827FD6863131427AA83911CF3B5E45D14BF4659BE1CFAC82C857B5AE2F` |
| REC-BACKUP-COVERAGE | PASS | 79 khá»‘i, khÃ´ng gap/overlap, manifest `VERIFIED`, 7 sector Ä‘á»c láº¡i khÃ¡c 0 byte |
| REC-APP-IMAGES | PASS (kiá»ƒm header) | Bootloader/app0 checksum+hash há»£p lá»‡; app1 khÃ´ng cÃ³ magic `0xE9` á»Ÿ Ä‘áº§u; chÆ°a nghiá»‡m thu chá»©c nÄƒng |
| REC-RAM-IMAGE | BLOCKED | `load-ram` cÃ³ trong esptool; chÆ°a cÃ³ RAM-linked image an toÃ n, Arduino image cÃ³ DROM/IROM |
| REC-RECOVERY-WRITE | NOT_TESTED | ChÆ°a cÃ³ image/offset/erase cuá»‘i Ä‘á»ƒ xin phÃ©p; khÃ´ng ghi flash |

LÆ°u Ã½: cÃ¡c dÃ²ng `P1-FULL-BACKUP`/`P1-COM9-FULL-BACKUP` á»Ÿ pháº§n lá»‹ch sá»­ bÃªn dÆ°á»›i ghi **láº§n thá»­ cÅ©**; tráº¡ng thÃ¡i hiá»‡n hÃ nh lÃ  `REC-FULL-16M-BACKUP` PASS. Káº¿t quáº£ host má»›i nháº¥t sau cÃ´ng cá»¥: `powershell -NoProfile -File tools/run_host_tests.ps1` PASS, 9 C++ + 23 Python.

## COM9 ROM/RTCWDT â€” 2026-12-16

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-COM10-MANUAL-READ | PASS | `read-mac`, `flash-id`, `get-security-info` exit 0 sau BOOT+RST, log `2026-12-16_com10_*_manual_boot.txt` |
| P1-FULL-BACKUP-OLD-ATTEMPT | FAIL (lá»‹ch sá»­) | Láº§n Ä‘á»c nguyÃªn khá»‘i trÆ°á»›c quy trÃ¬nh resume bá»‹ ngáº¯t; káº¿t quáº£ má»›i á»Ÿ REC-FULL-16M-BACKUP |
| P1-BOOTLOADER-HEADER | PASS (phÃ¢n tÃ­ch má»™t pháº§n) | 32 KiB Ä‘áº§u: 4 MB/DIO/80 MHz, checksum/hash há»£p lá»‡; chÆ°a giáº£i thÃ­ch watchdog |
| P1-COM9-MANUAL-READ | PASS | COM9 UART0 Ä‘á»c MAC/flash/security exit 0 sau BOOT+RST; cÃ¹ng MAC/16 MB nhÆ° COM10 |
| P1-COM9-256K | PASS | Äá»c 262144 byte á»Ÿ 460800 exit 0; SHA-256 trong bÃ¡o cÃ¡o pháº§n cá»©ng; 128 KiB Ä‘áº§u so COM10 khÃ¡c 0 byte |
| P1-COM9-FULL-BACKUP-OLD-ATTEMPT | FAIL (lá»‹ch sá»­) | Láº§n Ä‘á»c nguyÃªn khá»‘i treo á»Ÿ flasher stub; quy trÃ¬nh resume sau Ä‘Ã³ PASS |
| P1-COM9-FRESH-BOOT-LOG | PASS | Raw UART 1960 byte, boot hiá»‡n táº¡i 17 nhá»‹p á»•n Ä‘á»‹nh; xem REC-UART-RAW |


PhÃ©p thá»­ má»›i: COM9 no-reset read-mac **BLOCKED** (cá»•ng khÃ´ng hiá»‡n diá»‡n); COM10 no-reset read-mac **FAIL táº¡i tráº¡ng thÃ¡i káº¿t ná»‘i hiá»‡n táº¡i** (Write timeout khi chÆ°a xÃ¡c nháº­n Download Mode). ÄÃ¢y chÆ°a pháº£i káº¿t luáº­n lá»—i chip hoáº·c USB. Log `2026-12-16_com*_read_mac_attempt.txt`.

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-COM9-ROM-OUTPUT | PASS (quan sÃ¡t ngÆ°á»i dÃ¹ng) | `boot:0x3 (DOWNLOAD(USB/UART0))`, `waiting for download` sau BOOT+RST; log chÆ°a Ä‘Æ°á»£c cÃ´ng cá»¥ thu trá»±c tiáº¿p |
| P1-COM9-BIDIRECTIONAL | PASS | `read-mac`/`flash-id`/security-info sau BOOT+RST, COM9 UART0 hai chiá»u |
| P1-NORMAL-BOOT-WDT | FAIL (log lá»‹ch sá»­) | NgÆ°á»i dÃ¹ng tá»«ng tháº¥y `entry 0x403c8898` rá»“i `RTCWDT_RTC_RST`; image hiá»‡n táº¡i khÃ¡c vÃ  khÃ´ng tÃ¡i hiá»‡n trong 17 giÃ¢y |
| P1-FULL-FLASH-BACKUP | PASS | Xem REC-FULL-16M-BACKUP vÃ  REC-BACKUP-COVERAGE á»Ÿ trÃªn |
| P1-RECOVERY-WRITE | BLOCKED | Cáº§n phÃ¢n tÃ­ch backup, trÃ¬nh offset/erase, cháº¥p thuáº­n riÃªng |


## Phase 1 pre-flash má»›i nháº¥t â€” 2026-12-15

Há»“i quy host ngÃ y 2026-12-15: `powershell -NoProfile -File tools/run_host_tests.ps1` PASS (9 C++ + 20 Python). ÄÃ¢y khÃ´ng pháº£i nghiá»‡m thu pháº§n cá»©ng.

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-ISOLATION-USB-5 | PASS (USB enumeration only) | NgÆ°á»i dÃ¹ng thá»­ board tráº§n, breadboard trá»‘ng, GND trÃ¡i/pháº£i/cáº£ hai: USB hiá»‡n cáº£ 5; máº¡ch láº¯p Ä‘áº§y Ä‘á»§ váº«n lÃ m máº¥t USB, chÆ°a rÃµ nguyÃªn nhÃ¢n |
| P1-COM10-IDENTITY | PASS | PnP PresentOnly/Arduino CLI tháº¥y COM10 VID303A/PID1001, USB Serial/JTAG `OK` |
| P1-CHIP-MAC | PASS | esptool 5.3.1, ESP32-S3 rev v0.2, MAC trong log `2026-12-15_com10_chip_id.txt` |
| P1-FLASH | PASS | esptool flash-id 16 MB, quad 3,3 V; log `2026-12-15_com10_flash_id.txt` |
| P1-SECURITY | PASS (read-only) | Secure Boot/Flash Encryption Disabled; log `2026-12-15_com10_security_info.txt` |
| P1-PSRAM-RUNTIME | NOT_TESTED | ROM bÃ¡o embedded PSRAM 8 MB, chÆ°a cháº¡y firmware |
| P1-PARTITION-MATCH | FAIL | Raw partition 0x8000 khÃ¡c compiled `esp_sr_16` (62 byte khÃ¡c); app0 thá»±c 1280 KiB, build 3 MiB |
| P1-NVS-DIRECT-OVERLAP | PASS (phÃ¢n tÃ­ch Ä‘á»‹a chá»‰) | NVS thá»±c/build 0x9000â€“0xDFFF, image sectors khÃ´ng chá»“ng; chÆ°a báº£o Ä‘áº£m dá»¯ liá»‡u khÃ¡c khi Ä‘á»•i layout |
| P1-UPLOAD/BOARD_ONLY | BLOCKED | Dá»«ng theo gate layout khÃ´ng tÆ°Æ¡ng thÃ­ch; chÆ°a náº¡p hoáº·c cÃ³ Serial runtime |

## Nghi váº¥n cháº­p nguá»“n â€” sá»‘ Ä‘o ngÆ°á»i dÃ¹ng bÃ¡o

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-3V3-GND-OHM | FAIL (kiá»ƒm an toÃ n, cáº§n cÃ´ láº­p) | Board khÃ´ng cáº¥p nguá»“n; ngÆ°á»i dÃ¹ng bÃ¡o 0,9â€“1 Î© á»•n Ä‘á»‹nh giá»¯a 3V3/GND, que cháº¡m nhau khoáº£ng 0 Î©. ChÆ°a Ä‘o láº¡i board tráº§n, chÆ°a quy lá»—i cho board |
| P1-POWER/UPLOAD | BLOCKED | KhÃ´ng cáº¥p nguá»“n/náº¡p cho tá»›i khi loáº¡i trá»« cháº­p 3V3â€“GND; NVS/partition váº«n chÆ°a Ä‘á»c |

## Native USB sau BOOT thá»§ cÃ´ng â€” 2026-12-15

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-NATIVE-MANUAL-ENUM | FAIL (enumeration) | NgÆ°á»i dÃ¹ng BOOT + RESET; .NET/PnP PresentOnly/Arduino CLI váº«n khÃ´ng cÃ³ COM10/VID303A; log `2026-12-15_native_usb_after_manual_boot.txt` |
| P1-NATIVE-CHIP-ID | BLOCKED | KhÃ´ng gá»i esptool khi khÃ´ng cÃ³ serial port native hiá»‡n hÃ nh |
| P1-NVS-PRESERVATION | BLOCKED | Partition tháº­t chÆ°a Ä‘á»c; khÃ´ng cÃ³ cÆ¡ sá»Ÿ náº¡p an toÃ n |
| P1-DIAGNOSTIC-UPLOAD | BLOCKED | KhÃ´ng upload; artifact UART vÃ  USB CDC váº«n chá»‰ lÃ  build trÃªn mÃ¡y |

Äang chá» áº£nh/mÃ£ board vÃ  thÃ´ng tin Ä‘á»“ng há»“ Ä‘o DC Ä‘á»ƒ chá»n phÃ©p kiá»ƒm nguá»“n/USB tiáº¿p theo.

## Native USB checkpoint â€” 2026-12-15

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-NATIVE-ENUM | BLOCKED | NgÆ°á»i dÃ¹ng cáº¯m cá»•ng USB nhÆ°ng .NET/PnP PresentOnly/registry/Arduino CLI khÃ´ng tháº¥y COM10; PnP VID303A/PID1001 chá»‰ `Unknown`; 20 máº«u khÃ´ng tháº¥y thiáº¿t bá»‹ |
| P1-NATIVE-CDC-BUILD | PASS | FQBN 16M/OPI/`esp_sr_16` + `USBMode=hwcdc,CDCOnBoot=cdc`; 1.006.207/3.145.728 B app, 48.556 B RAM; SHA-256 `66E641181520E3D754F436C6731B194A103339724083B92DFEEFBD54BBA1B338` |
| P1-NATIVE-CHIP/FLASH/SECURITY | NOT_TESTED | KhÃ´ng má»Ÿ má»¥c COM10 PnP `Unknown`; chá» BOOT+RESET vÃ  cá»•ng thá»±c |
| P1-NATIVE-PARTITION/NVS | BLOCKED | ChÆ°a Ä‘á»c flash tháº­t; khÃ´ng thá»ƒ xÃ¡c minh an toÃ n NVS |
| P1-NATIVE-UPLOAD/BOARD_ONLY | BLOCKED | ChÆ°a Ä‘áº¡t gate pre-flash; khÃ´ng upload hoáº·c má»Ÿ ngoáº¡i vi |

Host regression sau build USB: `tools/run_host_tests.ps1` exit 0, 9 C++ + 20 Python PASS.

## COM9/ROM checkpoint â€” 2026-12-15

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-COM9-ENUM | PASS | .NET, PnP PresentOnly, registry, Win32_PnPEntity vÃ  Arduino CLI tháº¥y COM9; PnP OK/ProblemCode 0, driver usbser; Win32_SerialPort rá»—ng |
| P1-COM9-OPEN | PASS | esptool vÃ  System.IO.Ports má»Ÿ COM9 Ä‘Æ°á»£c; khÃ´ng cÃ³ báº±ng chá»©ng port bá»‹ á»©ng dá»¥ng khÃ¡c chiáº¿m |
| P1-CHIP-ID-AUTO | FAIL | esptool exit 2: `No serial data received` sau default-reset; log `2026-12-15_chip_id.txt` |
| P1-CHIP-ID-MANUAL | FAIL | NgÆ°á»i dÃ¹ng vÃ o BOOT+RESET, esptool no-reset exit 2 cÃ¹ng lá»—i; log `2026-12-15_chip_id_manual_boot.txt` |
| P1-RESET-SERIAL | FAIL (cÃ³ tÃ­n hiá»‡u) | Thu thá»¥ Ä‘á»™ng 115200 trong 90 giÃ¢y khi ngÆ°á»i dÃ¹ng nháº¥n RESET: 0 byte; khÃ´ng suy ra chip há»ng |
| P1-FLASH-PARTITION | BLOCKED | KhÃ´ng thá»ƒ Ä‘á»c khi ROM chÆ°a tráº£ lá»i; chÆ°a chá»©ng minh giá»¯ NVS |
| P1-DIAG-UPLOAD | BLOCKED | Äiá»u kiá»‡n pre-flash chÆ°a Ä‘áº¡t; khÃ´ng náº¡p hoáº·c má»Ÿ ngoáº¡i vi |

CÃ¡c káº¿t quáº£ FAIL lÃ  phÃ©p giao tiáº¿p cháº©n Ä‘oÃ¡n, khÃ´ng pháº£i xÃ¡c nháº­n firmware diagnostic lá»—i.

## Checkpoint pháº§n cá»©ng má»›i nháº¥t â€” 2026-12-14

Host regression sau cáº­p nháº­t tÃ i liá»‡u: `powershell -NoProfile -File tools/run_host_tests.ps1` exit 0, 9 C++ + 20 Python PASS; khÃ´ng thay tháº¿ thá»­ board.

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng |
|---|---|---|
| P1-SAFETY-USER | PASS (xÃ¡c nháº­n ngÆ°á»i dÃ¹ng) | USB rÃºt khi Ä‘á»•i dÃ¢y, HW-131 táº¯t, ngoáº¡i vi/tÃ­n hiá»‡u SPI khÃ´ng cáº¥p nguá»“n Ä‘Ã£ cÃ´ láº­p, khÃ´ng ná»‘i hai rail 5V; chÆ°a cÃ³ phÃ©p Ä‘o Ä‘iá»‡n Ä‘á»™c láº­p |
| P1-ARTIFACT | PASS | Diagnostic binary SHA-256 `A2856AAE63BF7BD30F16F682918CBBC308B509099646DC3856BAF7FF2CED980E`; FQBN 16M/OPI/`esp_sr_16`, source cÅ© hÆ¡n artifact |
| P1-COM9-LIVE | BLOCKED | GetPortNames/Arduino CLI chá»‰ tháº¥y COM3â€“COM6; PnP COM9 `Unknown`; log `hardware/diagnostics/logs/2026-12-14_preflash_port_check.txt` |
| P1-CHIP-FLASH | NOT_TESTED | KhÃ´ng má»Ÿ COM9 khi cá»•ng váº¯ng máº·t |
| P1-PARTITION-REAL | NOT_TESTED | CSV/bin biÃªn dá»‹ch kiá»ƒm Ä‘Æ°á»£c, partition trÃªn board chÆ°a Ä‘á»c; chÆ°a thá»ƒ báº£o Ä‘áº£m NVS |
| P1-UPLOAD-BOARD | NOT_TESTED | KhÃ´ng náº¡p/cháº¡y diagnostic, khÃ´ng cÃ³ Serial/heap/PSRAM/reset reason tháº­t |

KhÃ´ng dÃ¹ng cÃ¡c dÃ²ng lá»‹ch sá»­ bÃªn dÆ°á»›i lÃ m báº±ng chá»©ng chip hoáº·c board Ä‘Ã£ PASS.

## Console BOARD_ONLY â€” 2026-12-14

**Run cuá»‘i:** diagnostic build PASS 1.011.143/3.145.728 B, RAM 48.364 B; master build PASS 1.145.859/3.145.728 B, RAM 61.428 B; `tools/run_host_tests.ps1` PASS 9 C++ + 20 Python (2 test console má»›i). CÃ¡c phÃ©p thá»­ board thá»±c á»Ÿ báº£ng dÆ°á»›i váº«n NOT_TESTED/BLOCKED.

| ID | Káº¿t quáº£ | Báº±ng chá»©ng |
|---|---|---|
| DIAG-ONDEMAND-BUILD | PASS | Arduino Core 3.3.11, FQBN 16M/OPI/`esp_sr_16`; build Ä‘áº§u 1.011.019/3.145.728 B flash, 48.364 B RAM; sá»‘ build cuá»‘i ghi trong bÃ¡o cÃ¡o pháº§n cá»©ng |
| DIAG-BOOT-POLICY | PASS (kiá»ƒm source/host) | `setup()` chá»‰ Serial vÃ  bÃ¡o cÃ¡o board; test Python kiá»ƒm khÃ´ng gá»i khá»Ÿi táº¡o ngoáº¡i vi trong setup; chÆ°a cháº¡y board |
| DIAG-BOARD-SERIAL | NOT_TESTED | ChÆ°a chip-id, upload hoáº·c thu Serial tháº­t |
| DIAG-CONFIRM-GATE | NOT_TESTED | Build vÃ  kiá»ƒm source PASS; thao tÃ¡c Serial tháº­t cáº§n board an toÃ n |
| DIAG-DEINIT-PERIPHERALS | NOT_TESTED | ÄÆ°á»ng Ä‘Ã³ng Ä‘Ã£ build; cáº§n Ä‘o trÃªn OLED/SD/I2S/LED thá»±c |
| DIAG-POWER-ISOLATION | BLOCKED | Module váº«n ná»‘i, chÆ°a xÃ¡c minh nguá»“n, logic, back-power vÃ  rail 5V |

CÃ¡c hÃ ng lá»‹ch sá»­ bÃªn dÆ°á»›i ghi má»‘c sketch cÅ©, khÃ´ng Ä‘áº¡i diá»‡n build console má»›i.

**Phase pháº§n cá»©ng 2026-12-14:** BOARD_ONLY `BLOCKED`: ngÆ°á»i dÃ¹ng xÃ¡c nháº­n USB-only/HW-131 ngáº¯t/COM9 lÃ  ESP32, nhÆ°ng cÃ¡c module cÃ²n ná»‘i mÃ  dÃ¢y/má»©c nguá»“n/GND chÆ°a Ä‘Æ°á»£c kiá»ƒm/cÃ´ láº­p. ChÆ°a cháº¡y chip-id/upload, chÆ°a cÃ³ Serial log; chip/PSRAM/heap/reset reason `NOT_TESTED`. Core/FQBN/artifact Revision 6 kiá»ƒm trÃªn PC, khÃ´ng suy ra board PASS. Xem `HARDWARE_VALIDATION_REPORT.md`.

## Revision 6 â€” 2026-12-12

| ID | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / cháº·n |
|---|---|---|
| GPIO6-SOURCE | PASS | `BrailleConfig.h` Revision 6, compile-time trÃ¹ng vÃ  pin cáº¥m; build master/diagnostic PASS |
| GPIO6-WIRING | BLOCKED | DÃ¢y SD, thá»© tá»± ampli, nÃºt chá»©c nÄƒng/LED vÃ  GND hai bÃ n ngoÃ i cáº§n xÃ¡c nháº­n |
| DIAG6-BUILD | PASS | Arduino Core 3.3.11: 525904/3145728 byte flash, 30560 byte RAM; board chÆ°a cháº¡y |
| MASTER6-BUILD | PASS | Arduino Core 3.3.11: 1145859/3145728 byte flash, 61428 byte RAM; board chÆ°a cháº¡y |
| BOARD6-ESP32 | NOT_TESTED | ChÆ°a cÃ³ boot log chip/flash/PSRAM/heap/reset |
| BOARD6-BUTTONS | NOT_TESTED | ChÆ°a thá»­ 9 nÃºt/64 mask/GND hai bÃ n ngoÃ i |
| BOARD6-OLED-SD-AUDIO | NOT_TESTED | ChÆ°a thá»­ I2C/SPI/I2S/loa tháº­t |
| BOARD6-LED | NOT_INSTALLED | Chá» xÃ¡c nháº­n LED Ä‘Ã£ láº¯p hay chÆ°a |
| BOARD6-MIC | NOT_INSTALLED | Microphone chÆ°a Ä‘áº¥u, profile máº·c Ä‘á»‹nh khÃ´ng khá»Ÿi táº¡o RX |
| GTTS-HUMAN-RIGHTS | HUMAN_REVIEW_PENDING | 29 chá»¯/44 lá»i vÃ  quyá»n sá»­ dá»¥ng/phÃ¢n phá»‘i chÆ°a duyá»‡t |

CÃ¡c hÃ ng cÅ© bÃªn dÆ°á»›i lÃ  lá»‹ch sá»­ 2026-12-10, khÃ´ng dÃ¹ng GPIO cÅ© lÃ m báº±ng chá»©ng Revision 6.

**Cáº­p nháº­t bÃ n giao 2026-12-10:** build firmware 1.145.791/3.145.728 B, RAM toÃ n cá»¥c 61.428 B; 9 C++ + 18 Python + 7 backend pytest PASS. gTTS staging ká»¹ thuáº­t PASS 73/73, human review NOT RUN; active Piper pronunciation FAIL theo pháº£n há»“i ngÆ°á»i dÃ¹ng. SD `production_ready=false`. Sá»‘ tin chÆ°a Ä‘á»c chá»‰ cÃ³ host parser/build; board NOT RUN. Xem `SESSION_HANDOFF.md` cho lá»‡nh vÃ  pháº¡m vi chÃ­nh xÃ¡c.

Tráº¡ng thÃ¡i: PASS, FAIL, NOT RUN, BLOCKED, BLOCKED_HARDWARE, DEFERRED, MOCK ONLY, REMOVED. PASS host chá»‰ xÃ¡c nháº­n logic thuáº§n C++, khÃ´ng xÃ¡c nháº­n pháº§n cá»©ng.

| ID | Ná»™i dung | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / lÃ½ do |
|---|---|---|---|
| KT-01/02 | 9 nÃºt, debounce, khÃ´ng ghost khi boot | NOT RUN | Host test logic riÃªng PASS; chÆ°a test 9Ã—20 trÃªn board |
| KT-03..12 | 29 chá»¯, 6 bÃ i, há»c/luyá»‡n, NVS | BLOCKED | Engine host PASS; mapping SOURCE_VERIFIED nhÆ°ng chÆ°a INSTRUCTOR_APPROVED, chÆ°a test board |
| KT-13/14 | 5 WAV, lá»—i SD/tá»‡p | NOT RUN | 73 WAV qua validator; 5 file liÃªn tiáº¿p/SD/loa tháº­t chÆ°a thá»­ |
| KT-15 | Chuyá»ƒn mode, 30 phÃºt | NOT RUN | Host test chuyá»ƒn HOME/STUDY/MESSAGE PASS; 30 phÃºt chÆ°a cháº¡y |
| KT-16 | Máº¥t Wi-Fi, há»c offline | NOT RUN | Core Há»c/Luyá»‡n khÃ´ng chá» Wi-Fi vÃ  build PASS; máº¥t máº¡ng trÃªn board chÆ°a thá»­ |
| KT-17/18 | Zalo hai chiá»u, retry/dedup | BLOCKED | Backend mock cÃ³ queue/dedup host PASS; OA tháº­t thiáº¿u adapter, webhook validator vÃ  credentials |
| KT-19 | Bá»™ soáº¡n chá»¯ Viá»‡t cÃ³ dáº¥u | BLOCKED | Chá» codec Ä‘Æ°á»£c duyá»‡t |
| KT-20/21 | Gá»i thoáº¡i vÃ  giÃ¡n Ä‘oáº¡n gá»i | REMOVED | Chá»©c nÄƒng gá»i bá»‹ loáº¡i khá»i v2 |
| KT-22 | Wake word 18/20 | NOT RUN | Thiáº¿u model vÃ  pháº§n cá»©ng thá»­ |
| KT-23 | Lá»‡nh vÃ  xÃ¡c nháº­n gá»­i, khÃ´ng bypass PIN | NOT RUN | Má»‡nh Ä‘á» gá»i Ä‘Ã£ loáº¡i |
| KT-24/25 | PIN, lockout reboot, tá»± khÃ³a, backend auth | NOT RUN | Backend Bearer auth test PASS; PIN/NVS/auto-lock chÆ°a test board |
| KT-26/27 | AI spelling vÃ  timeout | NOT RUN | ChÆ°a triá»ƒn khai |
| KT-28 | Secret leakage vÃ  Ä‘á»•i PIN | NOT RUN | Äá»•i PIN chÆ°a triá»ƒn khai |
| KT-29 | Menu 9 nÃºt vÃ  soáº¡n tin | NOT RUN | Má»‡nh Ä‘á» gá»i Ä‘Ã£ loáº¡i |
| KT-30 | INMP441 RX/PCM | NOT RUN | ChÆ°a triá»ƒn khai |
| KT-31 | Loa/mic cho cuá»™c gá»i | REMOVED | Chá»©c nÄƒng gá»i bá»‹ loáº¡i khá»i v2 |
| KT-32 | GPIO/nguá»“n tháº­t, 30 phÃºt | NOT RUN | Má»‡nh Ä‘á» gá»i khÃ´ng Ã¡p dá»¥ng; chÆ°a cÃ³ board |
| KT-GESTURE | single/double/long/chord khÃ´ng xung Ä‘á»™t | PASS | Host C++ compile/run exit 0 |
| KT-BUILD | Firmware no-mic biÃªn dá»‹ch cho ESP32-S3 N16R8 báº±ng Arduino IDE | PASS | arduino-cli 1.5.1, core 3.3.11; 16M/OPI PSRAM/esp_sr_16; 1143787/3145728 B app partition (36,4%), 61332 B global RAM; board NOT RUN |
| KT-HTTPS-WORKER | CA PEM, valid clock, timeout, read-only health task | PASS | Arduino build vÃ  code review; káº¿t ná»‘i/TLS/stack runtime NOT RUN |
| KT-INVENTORY | 29 chá»¯ Viá»‡t chia 6 bÃ i | PASS | `tools/validate_lessons.py`; SOURCE_VERIFIED tá»« PDF, giÃ¡o viÃªn chÆ°a duyá»‡t |
| KT-OLED | MODE, Wi-Fi, progress, unread, dirty render | NOT RUN | DisplayManager build PASS; chÆ°a thá»­ OLED tháº­t |
| KT-POWER | LED/OLED idle, wake khÃ´ng nháº­p | NOT RUN | ChÆ°a thá»­ hardware |
| KT-PIN | offline, sai 5 láº§n, reboot lockout, NVS lá»—i | NOT RUN | pin_record má»™t blob build PASS; chÆ°a thá»­ NVS tháº­t, KDF runtime |
| KT-STANDALONE | boot khÃ´ng laptop, nguá»“n pin 30 phÃºt | NOT RUN | ChÆ°a cÃ³ firmware hoÃ n chá»‰nh/board |
| KT-ZALO | token háº¿t háº¡n, webhook trÃ¹ng, retry UNKNOWN | BLOCKED | ChÆ°a cÃ³ adapter/credentials |
| KT-MEMORY | heap/stack, leak, 30 phÃºt | NOT RUN | ChÆ°a cÃ³ board |
| KT-INPUT-64 | Snapshot táº¥t cáº£ 64 mask; tháº£ cháº¥m trong debounce; chord khÃ´ng gÃ¢y double | PASS | `tests/input_state_test.cpp` host, fixture raw bitmask |
| KT-MODE-DOUBLE | Hai chord giá»¯ HOME; double mask 0 vÃ o MESSAGE vÃ  double tiáº¿p quay HOME | PASS | InputManagerâ†’StateMachine pipeline test host; board NOT RUN |
| KT-STUDY-ENGINE | Tiáº¿n khi Ä‘Ãºng, khÃ´ng tiáº¿n khi save/audio fail, resume/replay/final lesson | PASS | `tests/offline_learning_test.cpp` host fixture giáº£, khÃ´ng xÃ¡c minh mapping Viá»‡t |
| KT-PRACTICE-ENGINE | Sai 1/2/3, giá»¯ cÃ¢u tá»›i khi Ä‘Ãºng, stats | PASS | `tests/offline_learning_test.cpp` host fixture giáº£ |
| KT-AUDIO-CATALOG | 73 Ä‘Æ°á»ng dáº«n, WAV PCM16 mono/16 kHz validator vÃ  normalize | PASS | Python unittest 6/6; 73 WAV tháº­t qua format/silence/clipping validator |
| KT-AUDIO-ASSETS | Äá»§ WAV tiáº¿ng Viá»‡t vÃ  phÃ¡t 5 tá»‡p liÃªn tiáº¿p | NOT RUN | 73/73 file tá»“n táº¡i vÃ  format PASS; ngÆ°á»i chÆ°a nghe duyá»‡t, loa/5 file liÃªn tiáº¿p chÆ°a thá»­ |
| KT-AUDIO-TAIL | WAV PCM16 mono 16 kHz cÃ³ Ä‘Ãºng 8.000 máº«u zero cuá»‘i; chuáº©n hÃ³a láº·p khÃ´ng cá»™ng dá»“n | PASS | 73/73 WAV má»›i, Python regression short/silent/invalid/existing silence; tai nghe vÃ  MAX98357A NOT RUN |
| KT-ALPHABET-SEGMENT | 29 chá»¯ NFC, khÃ´ng tiá»n tá»‘ Chá»¯, cháº¥m nguá»“n, 600 ms giá»¯a chá»¯/hÆ°á»›ng dáº«n, 350 ms giá»¯a cháº¥m, 500 ms cuá»‘i | PASS | `validate_alphabet_audio.py` 29/29, 0 lá»—i; benchmark 104 máº«u + 5 nhÃ³m; phÃ¡t Ã¢m ngÆ°á»i nghe PENDING |
| KT-ALPHABET-LISTEN | PhÃ¢n biá»‡t A/Ä‚/Ã‚, E/ÃŠ, O/Ã”/Æ , U/Æ¯, D/Ä | NOT RUN | `ALPHABET_PRONUNCIATION_REVIEW.md` 29 hÃ ng chÆ°a Ä‘iá»n; Google Translate chá»‰ tham chiáº¿u nghe |
| KT-PROVISION-POLICY | PIN rá»“i SETTINGS má»›i má»Ÿ 60 s, URL HTTPS, token/id bounded, auto-lock Ä‘Ã³ng | PASS | `provisioning_policy_test.cpp` host + firmware build; USB/NVS board NOT RUN |
| KT-PROVISION-HARDWARE | NVS lÆ°u Wi-Fi/backend/CA, USB khÃ´ng echo secret, hoáº¡t Ä‘á»™ng sau reboot | NOT RUN | ChÆ°a flash; NVS/Serial chÆ°a mÃ£ hÃ³a, chÆ°a Ä‘áº¡t production hardening |
| KT-AUDIO-CANCEL | Há»§y Æ°u tiÃªn/khÃ³a PIN xÃ³a TX Ä‘ang chá», phÃ¡t háº¿t Ä‘uÃ´i trong luá»“ng bÃ¬nh thÆ°á»ng | NOT RUN | Code review vÃ  build PASS; chÆ°a Ä‘o DMA/I2S trÃªn board, khÃ´ng suy tá»« build thÃ nh acceptance |
| KT-DIAG-BUILD | Sketch cháº©n Ä‘oÃ¡n 9 nÃºt/OLED/SD/PSRAM/Wi-Fi/KDF vÃ  mic | PASS | Arduino IDE HardwareDiagnostics 520480/30456; mic sketch build trÆ°á»›c Ä‘Ã³ 390500/23016, hardware NOT RUN |
| KT-AUTOLOCK-AUDIO | Audio khÃ´ng kÃ©o dÃ i phiÃªn quÃ¡ 120 s | PASS | Host state test; hardware NOT RUN |
| KT-AUTOLOCK-BOUNDARY | Empty Submit Ä‘ang chá» khÃ´ng lá»t vÃ o PIN khi auto-lock | PASS | Host suppression regression vÃ  Arduino IDE build; board NOT RUN |
| KT-WIFI-POLICY | Backoff 1â€“60 s vÃ  wrap `millis()` | PASS | `tests/reconnect_policy_test.cpp` host; Wi-Fi board NOT RUN |
| KT-WIFI-HARDWARE | Káº¿t ná»‘i 2,4 GHz, máº¥t máº¡ng vÃ  reconnect | NOT RUN | `WiFiManager` build PASS, chÆ°a cÃ³ profile production/board test |
| KT-BACKEND-FOUNDATION | Auth, allowlist, idempotency, inbox cursor/ACK, dedup, UNKNOWN | PASS | 7 FastAPI TestClient tests; Compose config PASS; provider MOCK ONLY |
| KT-BACKEND-CONTACTS | Danh sÃ¡ch contact báº­t vÃ  sá»‘ tin chÆ°a Ä‘á»c, yÃªu cáº§u device auth | PASS | Pytest `test_device_contact_list_and_unread_count`; firmware chÆ°a gá»i API |
| KT-BACKEND-MOCK | MockZaloProvider send/receive | MOCK ONLY | Mock result `MOCK_ACCEPTED`; khÃ´ng gá»i OA tháº­t |
| KT-ZALO-WEBHOOK-LIVE | Chá»¯ kÃ½ webhook, refresh token, gá»­i tháº­t | BLOCKED | Route tháº­t 503; thiáº¿u contract ká»¹ thuáº­t/credentials/approval |
| KT-PROFILE-NOMIC | Boot profile khÃ´ng khá»Ÿi táº¡o I2S RX/microphone | PASS | Build production + host capability flags; runtime boot khÃ´ng microphone NOT RUN |
| KT-PROFILE-FULL | Profile dá»± phÃ²ng váº«n build, mic features disabled | PASS | `build_arduino.ps1 -Profile FullWithMic` 1011343/50036 sau thay Ä‘á»•i cuá»‘i; hardware NOT RUN |
| KT-BRAILLE-SOURCE | 29 chá»¯, 5 dáº¥u, cháº¥m/mask/Unicode vÃ  source gate | PASS | Äá»‘i chiáº¿u PDF chÃ­nh thá»©c trang 4, validator vÃ  golden host; INSTRUCTOR_APPROVED NOT RUN |
| KT-SD-PACKAGE | Manifest, path, size, SHA256, JSON giá»›i háº¡n, 73 WAV | PASS | 86 má»¥c kÃª khai; `validate_sdcard.py` 0 lá»—i; Ä‘á»c tháº» ESP32 NOT RUN |
| KT-MESSAGE-DRAFT | 9 nÃºt soáº¡n/xÃ³a/space/menu, khÃ´ng gá»­i thiáº¿u review | PASS | `tests/message_composer_test.cpp` host; contact/NVS/TTS/HTTPS chÆ°a cÃ³ |
| KT-MIC-VOICE | INMP441, wake word, STT, voice commands | BLOCKED_HARDWARE | KhÃ´ng cÃ³ INMP441; máº·c Ä‘á»‹nh disabled, pháº§n má»m P5 DEFERRED |

Má»¥c tiÃªu tá»« Ä‘á» cÆ°Æ¡ng (9Ã—20 nÃºt, 29 chá»¯, 3 lÆ°á»£t há»c/luyá»‡n, 5 láº§n recovery, 5 WAV, 30 phÃºt, 20 tin, wake 18/20, AI 16/20) chÆ°a Ä‘Æ°á»£c nghiá»‡m thu. KhÃ´ng dÃ¹ng PASS host Ä‘á»ƒ suy ra cÃ¡c má»¥c tiÃªu nÃ y.

## Bá»• sung thá»­ nghiá»‡m phÃ¡t Ã¢m vÃ  Ä‘á»“ng bá»™ inbox â€” 2026-12-10

| ID | Ná»™i dung | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / lÃ½ do |
|---|---|---|---|
| KT-ALPHABET-RAW | 29 WAV thÃ´ vÃ  má»i cÃ´ng Ä‘oáº¡n cÃ³ checksum/thá»i lÆ°á»£ng, khÃ´ng thay gÃ³i active | PASS | `tools/diagnose_alphabet.py`, `tests/test_pronunciation_gate.py`; 23/29 thÃ´ <0,20 s, khÃ´ng pháº£i nghiá»‡m thu phÃ¡t Ã¢m |
| KT-ALPHABET-PRONUNCIATION | TÃªn chá»¯ Ä‘á»§ Ã¢m, Ä‘Ãºng dáº¥u, rÃµ vÃ  phÃ¢n biá»‡t nhÃ³m tÆ°Æ¡ng tá»± | FAIL | NgÆ°á»i dÃ¹ng Ä‘Ã£ nghe báº£n triá»ƒn khai vÃ  bÃ¡o Ã¢m nhÆ° tiáº¿ng thá»Ÿ; 133 á»©ng viÃªn má»›i `HUMAN_REVIEW_PENDING` |
| KT-ALPHABET-PROMOTION | KhÃ´ng táº¡o WAV dáº¡y má»›i cho chá»¯ chÆ°a nghe duyá»‡t | PASS | Host test `test_teaching_requires_human_approval_before_writing`; chÆ°a triá»ƒn khai thay tháº¿ |
| KT-GTTS-BENCHMARK | 29 chá»¯ Ã— 4 biáº¿n thá»ƒ, MP3 thÃ´/WAV giáº£i mÃ£, playlist nhÃ³m | PASS | 116 MP3 chá»¯, 24 playlist, 29 manifest; phÃ¡t Ã¢m váº«n HUMAN_REVIEW_PENDING |
| KT-GTTS-STAGE | 73 WAV staging, 600 ms ná»™i bá»™ á»Ÿ lá»i dáº¡y, 500 ms zero cuá»‘i, checksum | PASS | `python tools/validate_gtts_stage.py`: 73 WAV, 0 lá»—i; chÆ°a nghe/hardware |
| KT-GTTS-HUMAN | NgÆ°á»i nghe duyá»‡t tá»«ng chá»¯ vÃ  lá»i nháº¯c; phÃ¢n biá»‡t dáº¥u | NOT RUN | `docs/ALPHABET_PRONUNCIATION_REVIEW.md`; chÆ°a cÃ³ ngÆ°á»i/ngÃ y chá»n máº«u |
| KT-GTTS-RIGHTS | Quyá»n sá»­ dá»¥ng/phÃ¢n phá»‘i Ã¢m tá»« dá»‹ch vá»¥ khÃ´ng chÃ­nh thá»©c | BLOCKED | ChÆ°a xÃ¡c minh Ä‘iá»u khoáº£n hiá»‡n hÃ nh; chá»‰ táº¡o thá»­ ná»™i bá»™, chÆ°a phÃ¡t hÃ nh |
| KT-UNREAD-PARSER | Giá»›i háº¡n 128 byte, tá»« chá»‘i body láº¡/trÃ n sá»‘/giÃ¡ trá»‹ Ã¢m | PASS | `tests/network_response_test.cpp` host |
| KT-UNREAD-DEVICE | HTTPS Bearer, sá»‘ Ä‘áº¿m OLED sau PIN, xÃ³a khi khÃ³a | NOT RUN | Firmware Arduino IDE build PASS; chÆ°a flash/test TLS vÃ  mÃ n hÃ¬nh tháº­t |

Latest verified checkpoint: docs/COLD_BOOT_RESULTS_2026-12-17.md. It records cold boot 10/10 PASS, warm reset NOT_VERIFIED, diagnostic app-only write bounds, PSRAM runtime status, and the pending upload approval gate.

| ID | Test | Status | Evidence |
|---|---|---|---|
| DIAG-PREFLIGHT-OFFLINE | Artifact/partition/OTA/rollback checks | PASS | COM9 PnP OK; exact artifact hash/size; 3072-byte partition compare PASS; OTA seq1 selects app0; app0 rollback matches verified backup. |
| DIAG-ROM-PREFLIGHT | Chip/flash/security query on COM9 ROM | BLOCKED_OPERATOR_ACTION | Waiting for manual Download Mode; no esptool write issued. |
| DIAG-APP0-WRITE | Authorized app-only write | APPROVED, NOT STARTED | Awaiting ROM chip-id/flash-id/security preflight. |

## Cáº­p nháº­t test pháº§n cá»©ng â€” 2026-12-17

| ID | Ca kiá»ƒm thá»­ | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / giá»›i háº¡n |
|---|---|---|---|
| HW-STABILITY-SOAK-600 | Stability Test 600 giÃ¢y | PASS | Káº¿t quáº£ cÅ©: 599 heartbeat; khÃ´ng cháº¡y láº¡i. |
| HW-COLD-BOOT-STABILITY | Stability Test, 10 cold boot | PASS | 10/10; Ã¡p dá»¥ng cho firmware Stability Test cÅ©. |
| HW-WARM-RESET | Reset báº±ng RST/EN | NOT_VERIFIED | Ã‚m bÃ¡o Windows khÃ´ng pháº£i báº±ng chá»©ng reset. |
| HW-DIAG-APP0-WRITE | Náº¡p diagnostic app0 | PASS | ÄÃ£ Ä‘Æ°á»£c phÃª duyá»‡t; offset 0x10000, erase [0x10000,0x108000). |
| HW-DIAG-READBACK | Readback app0/partition/otadata | PASS | Hash app0 khá»›p; partition vÃ  OTA metadata khÃ´ng Ä‘á»•i. |
| HW-DIAG-BOARD-BOOT | BOARD_ONLY startup | PASS | UART xÃ¡c nháº­n khá»Ÿi Ä‘á»™ng; khÃ´ng tá»± cáº¥u hÃ¬nh application pins. |
| HW-DIAG-PSRAM | OPI nháº­n diá»‡n vÃ  bounded memory test | PASS | 8 MiB; 64 KiB/16 khá»‘i, 0 lá»—i. ChÆ°a pháº£i endurance test. |
| HW-DIAG-COMMANDS | help/status/test board | PASS | Pháº£n há»“i Ä‘áº§y Ä‘á»§. |
| HW-DIAG-CORE-DUMP-WARNING | Core dump startup check | FAIL | Warning sai kÃ­ch thÆ°á»›c 1179011410; app váº«n cháº¡y, nguyÃªn nhÃ¢n chÆ°a rÃµ. |
| HW-LED | LED GPIO15 | PASS | NgÆ°á»i dÃ¹ng quan sÃ¡t nháº¥p nhÃ¡y Ä‘á»u; dá»«ng báº±ng stop. |
| HW-BUTTONS-BASIC | SÃ¡u nÃºt Braille press/release | PASS (user-confirmed) | NgÆ°á»i dÃ¹ng xÃ¡c nháº­n hoáº¡t Ä‘á»™ng sau khi ná»‘i GND chung. Láº§n xÃ¡c nháº­n thÃ nh cÃ´ng khÃ´ng cÃ³ raw serial log. |
| HW-BUTTONS-64-MASK | Äá»§ 64 tá»• há»£p Braille | NOT_TESTED | ChÆ°a cÃ³ báº±ng chá»©ng hoÃ n táº¥t bá»™ 64 mask. |
| HW-FUNCTION-BUTTONS | Study/Practice/Submit | NOT_TESTED | ChÆ°a thá»­. |
| HW-OLED | I2C scan/display | NOT_TESTED | ChÆ°a thá»­. |
| HW-SD | HW-125 mount/read/throughput | NOT_TESTED | ChÆ°a thá»­. |
| HW-I2S-TONE | MAX98357A tone | NOT_TESTED | ChÆ°a thá»­. |
| HW-GTTS-WAV | WAV tá»« microSD | NOT_TESTED | ChÆ°a thá»­; staging chÆ°a promote. |
| HW-WIFI | Wi-Fi diagnostic | NOT_TESTED | ChÆ°a thá»­. |

production_ready=false.

## GPIO Revision 6 source audit â€” 2026-12-17

| ID | Test | Status | Evidence |
|---|---|---|---|
| HW-GPIO-REV6-SOURCE | So sÃ¡nh firmware config vá»›i Revision 6 | PASS | firmware/BrailleConfig.h khá»›p; khÃ´ng thay pin. |
| HW-FUNCTION-BUTTONS | Study GPIO6, Practice GPIO7, Submit GPIO8 | NOT_TESTED | Chá» Ä‘áº¥u dÃ¢y/xÃ¡c nháº­n rá»“i má»›i cháº¡y diagnostic. |
| HW-BRAILLE-64-MASK | Sweep Ä‘á»§ 64 mask | NOT_TESTED | Äá»ƒ láº¡i cho kiá»ƒm thá»­ tÃ­ch há»£p; khÃ´ng láº·p test nÃºt cÆ¡ báº£n Ä‘Ã£ PASS theo xÃ¡c nháº­n ngÆ°á»i dÃ¹ng. |
## GPIO Revision 9 checkpoint â€” 2026-12-20

Current wiring and centralized configuration: D1â€“D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRCâ†’GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1â†’GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.


| ID | Ca kiá»ƒm thá»­ Revision 9 | Tráº¡ng thÃ¡i | Ghi chÃº |
|---|---|---|---|
| SW-GPIO-R9-MAP | Pin mapping + khÃ´ng trÃ¹ng + GPIO range | PASS | C++ static assertions vÃ  host suite |
| SW-GPIO-R9-WOKWI | Button contacts/GND vÃ  peripheral wiring | PASS | Python 2 tests + JSON parse |
| BUILD-MASTER-R9 | Master firmware | PASS | 1,145,883 B app / 61,428 B RAM |
| BUILD-DIAG-R9 | HardwareDiagnostics, default.csv/DIO/OPI | PASS | 1,012,951 B app / 48,364 B RAM; chÆ°a náº¡p |
| HW-FUNCTION-R9 | Study/Practice/Submit 15/16/17 | NOT_TESTED | Firmware Ä‘ang cÃ i lÃ  R6 |
| HW-64-MASK-R9 | Braille masks 0â€“63 | NOT_TESTED | HoÃ£n Ä‘áº¿n integration |
| HW-OLED-R9 | OLED scan + display | NOT_TESTED | Chá» diagnostic R9 |
| HW-SD-R9 | HW-125 mount/read/throughput | NOT_TESTED | Chá» diagnostic R9 |
| HW-MAX-R9 | I2S tone qua LRC GPIO3 | BLOCKED_RISK_REVIEW | Khuyáº¿n nghá»‹ chuyá»ƒn LRC sang GPIO6 trÆ°á»›c khi báº­t ampli |
| HW-WAV-R9 | WAV gTTS tá»« microSD | NOT_TESTED | Sau SD vÃ  tone |
| HW-WIFI-R9 | Wi-Fi/reconnect | NOT_TESTED | ChÆ°a cháº¡y trÃªn R9 diagnostic |
| HW-HTTPS-R9 | TLS/backend tá»« master | BLOCKED_DEPENDENCY | Cáº§n provisioning vÃ  Master Ä‘Æ°á»£c duyá»‡t náº¡p |
| HW-BOARD-RGB38 | Kiá»ƒm Dot1/RGB conflict | NOT_VERIFIED | Cáº§n xÃ¡c minh board revision |
| HW-POWER-HW131 | Rail/power-path vÃ  GND | NOT_VERIFIED | Cáº§n Ä‘o DC V; trÃ¡nh USB VBUS song song |

## Bá»• sung checkpoint COM7 â€” 2026-12-21

| Test | Káº¿t quáº£ | Báº±ng chá»©ng / giá»›i háº¡n |
|---|---|---|
| COM7_ENUM | PASS (cá»•ng) | NgÆ°á»i dÃ¹ng xÃ¡c nháº­n má»Ÿ SerialPort 60/60; kiá»ƒm tra hiá»‡n táº¡i CH340 ID `USB\\VID_1A86&PID_55D3\\5B3E035953`, PnP OK, ProblemCode 0. KhÃ´ng Ä‘á»“ng nghÄ©a ESP32 tráº£ lá»i. |
| COM7_HELP_STATUS_RX | FAIL | Gá»­i `help` vÃ  `status` á»Ÿ 115200 8N1, DTR/RTS off; RX 0 byte. ChÆ°a xÃ¡c nháº­n giao tiáº¿p hai chiá»u. |
| COM7_RST_CAPTURE | NOT_VERIFIED | Sau nháº¥n/tháº£ RST, capture 30 s cÃ³ 0 byte; SerialPort.Close nÃ©m lá»—i driver. KhÃ´ng ROM banner, reset reason hay uptime Ä‘á»ƒ chá»©ng minh reset. |
| R9.2_BUILD / REGRESSION | PASS (giá»¯ káº¿t quáº£) | Build artifacts khÃ´ng Ä‘á»•i; host regression cháº¡y sau vÃ¡ collector: 10 C++ + 26 Python PASS. Backend 7 PASS lÃ  baseline trÆ°á»›c Ä‘Ã³, khÃ´ng cháº¡y láº¡i. |
| R9.2_LIVE_PREFLIGHT | BLOCKED | ChÆ°a cÃ³ Download Mode/serial response Ä‘á»ƒ xÃ¡c minh chip, partition vÃ  OTA metadata trá»±c tiáº¿p. |
| R9.2_DIAG_UPLOAD | NOT RUN | ChÆ°a náº¡p; cáº§n live preflight vÃ  phÃª duyá»‡t Ä‘Ãºng artifact sau preflight. |
| R9.2_PERIPHERALS | NOT TESTED | KhÃ´ng phÃ¡t lá»‡nh test khi chÆ°a xÃ¡c nháº­n firmware mapping má»›i Ä‘ang cháº¡y. |
| production_ready | FAIL / false | ChÆ°a nghiá»‡m thu tÃ­ch há»£p thá»±c táº¿. |

| COM7_PNP_RECHECK | PASS (enumeration only) | CH340 VID/PID 1A86:55D3, PnP OK, ProblemCode 0. |
| ESPTOOL_COM7_CHIP_MAC_FLASH_SECURITY | FAIL | Four esptool v5.3.1 read-only attempts failed opening COM7 with WinError 31 / PermissionError 13; no chip protocol result. |
| DOWNLOAD_MODE_COM7 | NOT_VERIFIED | RGB white does not prove ROM Download Mode; no ROM output/handshake. |
| R9.2_LIVE_PREFLIGHT | BLOCKED | No live identity, flash ID, security, partition or OTA read. |
| R9.2_FLASH_WRITE | NOT RUN | No write/erase/reset command. |

| COM7_PNP_DRIVER | PASS (PnP only) | CDC IDs, Microsoft usbser v10.0.26100.2454, ProblemCode 0; see host diagnostic log. |
| COM7_PASSIVE_OPEN | FAIL | .NET SerialPort.Open failed ERROR_GEN_FAILURE, DTR/RTS off, no bytes sent. |
| COM7_PROCESS_OWNER | NOT_VERIFIED | No common terminal process found; kernel-handle ownership not conclusively queried. |
| COM7_EVENT_REVIEW | PARTIAL | Event 225 references old PowerShell ejection block; no current process. |
| NATIVE_USB_ALTERNATIVE | NOT_TESTED_CURRENT | Historical bare-board enumerate only; current VID 303A/open stability not checked. |
## Live preflight R9.2 â€” 2026-12-21

| Test | Káº¿t quáº£ | Báº±ng chá»©ng |
|---|---|---|
| COM7_PNP_ID | PASS | CH340-class USB serial device, VID/PID 1A86:55D3, PnP OK. |
| ESP32_ROM_DOWNLOAD | PASS | User-provided UART banner explicitly says DOWNLOAD(USB/UART0); esptool no-reset connected. |
| ESP32_CHIP_MAC | PASS | ESP32-S3 QFN56 rev0.2, MAC recorded in private project evidence. |
| ESP32_FLASH_ID | PASS | ID 0x68/0x4018, physical 16 MiB. |
| ESP32_SECURITY_INFO | PASS | Secure Boot/Flash Encryption disabled; flags 0. |
| LIVE_BOOTLOADER_INFO | PASS | 32 KiB read, checksum/hash valid, DIO 80 MHz, IDF 5.5.5; matches protected backup. |
| LIVE_PARTITION_TABLE | PASS | 3072 B; exact byte match compiled default.csv and protected backup. |
| LIVE_OTADATA | PASS | 8192 B; exact backup match; seq1 CRC-valid selects app0, seq0 erased fallback. |
| R92_ARTIFACT_HASH | PASS | 1,013,024 B; SHA256 B94D6Eâ€¦5FAAEC; image-info valid DIO/80MHz/16MB/IDF5.5.5. |
| R92_APP_ONLY_WRITE | PENDING_APPROVAL | Proposed data [0x10000,0x107520), sector envelope [0x10000,0x108000); no write yet. |
| R92_RUNTIME / PERIPHERALS | NOT RUN | Await app-only approval and then board-only boot. |
| production_ready | FAIL / false | Physical integration acceptance incomplete. |

| R92_APP_ONLY_WRITE | PASS | Authorized app-only write, COM7, 0x10000; observed erase envelope [0x10000,0x108000). |
| R92_WRITE_HASH_VERIFY | PASS | Esptool write verification and independent verify-flash digest matched; no reset. |
| R92_BOARD_ONLY_BOOT | NOT RUN / WAITING_OPERATOR | Board remains in ROM Download Mode until manual RST without BOOT. |
| R92_PERIPHERALS | NOT TESTED | Must verify BOARD_ONLY boot first. |

| R92_POST_WRITE_UART_CAPTURE | NOT VERIFIED | Passive 60 s capture after verify-flash received 0 bytes; RST action was not confirmed during capture. |

| R92_COLD_BOOT_1 | PASS | USB absent 21.8 s; re-enumerated/reopened COM7; ROM SPI_FAST_FLASH_BOOT and R9.2 app captured. |
| R92_BOARD_ONLY_STARTUP | PASS | STATE BOARD_ONLY, GPIO Revision 9.2, startup policy says pins not configured in setup; no peripheral init output. |
| R92_FLASH_INFO | PASS | Runtime reports 16,777,216 bytes. |
| R92_PSRAM_INFO | PASS | OPI build, detected, 8,388,608 B total, 8,384,788 B free; no stress test rerun. |
| R92_HEAP_RESET_STATUS | PASS | Heap free 309,900; min 304,632; largest internal 249,844; reset reason 1 (power-on). No further reset in ~15 s observation. |
| R92_HELP_STATUS | PASS | Collector sent `help` and `status`; expected command list and ACTIVE/PENDING/heap/PSRAM responses recorded. |
| R92_RUNTIME_LONG_STABILITY | NOT RUN | One cold boot and brief observation only. |

## R9.3 integration diagnostic â€” 2026-12-21

| Ca kiá»ƒm thá»­ | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / giá»›i háº¡n |
|---|---|---|
| GPIO source | PASS | Source dÃ¹ng nÃºt chá»©c nÄƒng 15/16/17; dÃ¢y thá»±c táº¿ 47/48/45 Ä‘Ã£ xÃ¡c nháº­n nÃªn physical gate BLOCKED. |
| R9.3 build/image | PASS | 349,968 B, DIO/80 MHz/16 MB, OPI; image-info hash há»£p lá»‡. |
| Host regression | PASS | 10 C++ executables, 30 Python tests; lesson/audio inventory PASS. |
| Integration UART collector | PASS (tool) | PowerShell parse PASS; health/reset/brownout/watchdog/panic summary cÃ³ trong JSON; chÆ°a cháº¡y board R9.3. |
| Buttons + I2S hardware | NOT RUN | R9.3 chÆ°a náº¡p vÃ  mapping nÃºt khÃ´ng khá»›p. |
| Nhiá»‡t/Ä‘iá»‡n Ã¡p/dÃ²ng | NOT VERIFIED | KhÃ´ng cÃ³ phÃ©p Ä‘o; khÃ´ng tÃ¡i hiá»‡n full-load nÃ³ng. |
| Flash R9.3 | BLOCKED | Chá» mapping, safety gate, live preflight vÃ  phÃª duyá»‡t riÃªng. |

## R9.3 preflight láº§n tiáº¿p â€” 2026-12-21

| Háº¡ng má»¥c | Tráº¡ng thÃ¡i | Ghi chÃº |
|---|---|---|
| Artifact size/SHA/image-info | PASS | 349,968 B; hash ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF; DIO/80 MHz/16 MB. |
| Partition snapshot vs default.csv | PASS (offline) | 3,072 B exact byte match vá»›i snapshot lá»‹ch sá»­. |
| App0 write/erase bounds | PASS (offline) | Data end 0x65710; sector end 0x66000; trong app0. |
| Current ESP32 COM enumeration | BLOCKED | Chá»‰ COM3â€“6 Bluetooth; ESP32/CH340 khÃ´ng present. |
| Live security/partition/OTA read | NOT RUN | ChÆ°a thá»ƒ má»Ÿ cá»•ng Ä‘Ãºng thiáº¿t bá»‹. |
| R9.3 flash | NOT RUN | Chá» live preflight, safety gate vÃ  phÃª duyá»‡t artifact. |
| Wiring 15/16/17 | NOT VERIFIED | NgÆ°á»i dÃ¹ng chá»n chuyá»ƒn; chÆ°a xÃ¡c nháº­n chuyá»ƒn dÃ¢y xong. |

## USB enumeration isolation â€” 2026-12-21

| Ca kiá»ƒm thá»­ | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / giá»›i háº¡n |
|---|---|---|
| Passive host enumeration | PASS (tool) | COM3â€“COM6 Bluetooth PnP OK; khÃ´ng cÃ³ CH340/Espressif present. |
| Board-only USB baseline | NOT RUN | ChÆ°a xÃ¡c nháº­n cáº¥u hÃ¬nh váº­t lÃ½ khi enumeration; cáº§n operator Ä‘Æ°a board vá» tráº¡ng thÃ¡i an toÃ n. |
| USB with breadboard GND | NOT RUN | ChÆ°a thá»­. |
| USB with six Braille buttons | NOT RUN | ChÆ°a thá»­. |
| USB with Study/Practice/Submit GPIO15/16/17 | NOT RUN | ChÆ°a xÃ¡c nháº­n rewiring hoáº·c thá»­. |
| USB with MAX98357A | NOT RUN | ChÆ°a thá»­; khÃ´ng kÃ­ch hoáº¡t táº£i. |
| COM open/status across stages | NOT RUN | KhÃ´ng má»Ÿ Serial, khÃ´ng reset. |
| Thermal/power measurements | NOT VERIFIED | KhÃ´ng Ä‘o V/I/nhiá»‡t Ä‘á»™; khÃ´ng suy diá»…n lá»—i linh kiá»‡n. |

## COM7 live preflight attempt â€” 2026-12-21

| Ca kiá»ƒm thá»­ | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / giá»›i háº¡n |
|---|---|---|
| COM7 PnP identity | PASS | USB Serial Device, CH340 VID 1A86 PID 55D3, PnP OK. |
| SerialPort.Open 115200 8N1, DTR/RTS off | PASS (má»™t láº§n má»Ÿ) | Open tráº£ vá»; khÃ´ng chá»©ng minh giao tiáº¿p hai chiá»u. |
| `help`/`status` response | NOT VERIFIED | Close nÃ©m IOException; raw buffer khÃ´ng Ä‘Æ°á»£c lÆ°u. |
| COM close/transport stability | FAIL (attempt) | Windows IOException: â€œA device attached to the system is not functioningâ€; sau Ä‘Ã³ PnP váº«n OK. ÄÃ¢y lÃ  lá»—i thao tÃ¡c truyá»n/Ä‘Ã³ng, chÆ°a xÃ¡c Ä‘á»‹nh nguyÃªn nhÃ¢n váº­t lÃ½. |
| Live ROM chip/security/partition/OTA | NOT RUN | Dá»«ng trÆ°á»›c Download Mode/esptool do serial I/O failure. |
| R9.3 artifact hash/size | PASS | 349,968 B; SHA-256 ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF. |
| Flash write | NOT RUN | KhÃ´ng erase/ghi vÃ¹ng nÃ o. |

| COM7 bare-board retry | BLOCKED | PnP OK/ProblemCode 0, but SerialPort.Open failed; zero RX, help/status not sent. Driver Microsoft usbser 10.0.26100.2454. ROM/security/partition/OTA not run. |
## R9.3 live preflight on Native USB COM10 â€” 2026-12-21

| Ca kiá»ƒm thá»­ | Tráº¡ng thÃ¡i | Báº±ng chá»©ng / giá»›i háº¡n |
|---|---|---|
| COM10 enumeration/identity | PASS | Espressif USB-Serial/JTAG VID 303A PID 1001; PnP ProblemCode 0. |
| ROM communication | PASS | esptool 5.3.1, 115200, no-reset, bounded one connect attempt. |
| Chip/flash/security | PASS | ESP32-S3 rev 0.2, 16 MiB flash; Secure Boot/Flash Encryption disabled. |
| Live partition table | PASS | First 3072 B exact match compiled default.csv + prior board snapshot. |
| Live OTA slot | PASS | CRC-valid seq=1 maps to app0; alternate entry uninitialized. |
| R9.3 artifact/hash/image-info | PASS | 349,968 B, expected SHA-256, valid ESP32-S3 DIO/80 MHz/16 MB image. |
| App-only bounds | PASS | payload `[0x10000,0x65710)`; sectors `[0x10000,0x66000)` wholly inside app0. |
| R9.3 write/readback | NOT RUN | Waiting for exact user approval. |
| R9.3 BOARD_ONLY boot | NOT RUN | Pending write approval and readback. |
| R9.3 app-only write | PASS | COM10, app0 0x10000; esptool bÃ¡o sector envelope [0x10000,0x66000), 349,968 B, write hash verified. |
| R9.3 independent verify-flash | PASS | Digest matched vá»›i artifact R9.3. |
| Extra full payload readback | BLOCKED | Serial read stopped `No more data to read`; no complete file/hash. Do not repeat now. |
| R9.3 BOARD_ONLY boot | NOT RUN / WAITING_OPERATOR | Board giá»¯ Download Mode; chá» RST thá»§ cÃ´ng. |
| R9.3 peripheral integration | NOT RUN | Chá»‰ sau BOARD_ONLY boot xÃ¡c nháº­n. |
| R9.3 application Serial route | PASS (static build inspection) | ARDUINO_USB_CDC_ON_BOOT=0; Arduino Core 3.3.11 maps Serial to UART0. COM10 empty application output is inconclusive. |

## R9.3-USB build milestone â€” 2026-12-22

| Test | Status | Evidence |
|---|---|---|
| Build Core 3.3.11 | PASS | FQBN uses FlashSize=16M, PSRAM=opi, default, DIO, 80 MHz, USBMode=hwcdc, CDCOnBoot=cdc. |
| CDC compiler defines | PASS | ARDUINO_USB_MODE=1, ARDUINO_USB_CDC_ON_BOOT=1. |
| OPI and partition | PASS | OPI SDK mode; 3,072 B partition byte-match existing default.csv. |
| Image info | PASS | ESP32-S3 DIO/80MHz/16MB, checksum and validation hash valid. |
| Artifact integrity | PASS | 366,272 B, SHA-256 9B364F682AF87E0213FFDB5404342CF2A25E50FAA355DADE8B765A3827D1EF7C. |
| Source parity | PASS | R9.3-USB equals UART R9.3 except diagnostic banner suffix. |
| Host regressions | PASS | 10 C++ executables, 32 Python tests, content inventories valid. |
| COM10 live ROM chip query | PASS | ESP32-S3 rev0.2; no-reset; remains in bootloader. |
| R9.3-USB flash | NOT RUN | Awaiting artifact-specific write approval. |
| R9.3-USB BOARD_ONLY CDC runtime | NOT RUN | Must verify after approved app-only write. |
| 9 buttons + I2S integration | NOT RUN | Post-boot physical stage only. |
| R9.3-USB current chip-id/no-reset | PASS | COM10 Native USB; ESP32-S3 rev 0.2. |
| R9.3-USB flash-id | PASS (stub) | A no-stub ROM attempt returned Bad data length; bounded RAM-stub query read 16 MiB. |
| R9.3-USB security | PASS | Secure Boot and Flash Encryption disabled; flags zero. |
| R9.3-USB live partition/OTA | PASS (reused live read) | Same device; only app0 changed since read; valid seq=1 selects app0. |
| R9.3-USB app-only write | NOT RUN | Awaiting approval for USB artifact hash and new sector envelope. |
| R9.3-USB fresh partition/OTA readback | PASS | COM10 after build; live partition byte-match; valid OTA seq=1 selects app0. |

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


| Test | Latest result | Evidence / limit |
|---|---|---|
| MAX98357A short tone, VIN from ESP32 5V | I2S API PASS; acoustic FAIL/NOT HEARD | COM10 log `20261222T091651144Z_r93usb_i2s_quick.bin`, 440/880 Hz ? 500 ms, amplitude 900, `TONE_DONE` twice, 0 I2S errors. User heard neither tone. No voltage/current meter reading. |
| I2S cleanup after 5V-fed trial | PASS | Driver disabled, pins INPUT, status BOARD_ONLY; heap returned to baseline. |
| MAX SD_MODE / breakout default | NOT_VERIFIED | SD pin unwired; exact board pull network/model unknown. Do not connect to 5V. |
| Button input concurrent with audible I2S | NOT_RUN | Audio was not heard; no concurrency acceptance. |


| Test | Result | Evidence / bounds |
|---|---|---|
| R9.4-USB build/image validation | PASS | Core 3.3.11, CDC Native USB, DIO/80 MHz, 16 MiB, OPI; binary 359,424 B, SHA-256 `BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744`; app0 payload `[0x10000,0x67C00)`, erase `[0x10000,0x68000)`. |
| R9.4 default partition comparison | PASS (offline) | 3,072 B compiled partition SHA matched R9.3-USB default.csv build. Live preflight pending. |
| R9.4 host regression | PASS | 10 C++ executables, 37 Python tests; lesson inventory and 73 audio paths pass. |
| OLED I2C scan/display/controller | NOT_RUN | R9.4 not flashed; controller unknown. Scan must precede explicit SSD1306/SH1106 selection. |
| Nine buttons + OLED live update | NOT_RUN | R9.4 not flashed. |
| Acoustic speaker output | DEFERRED / NOT_PASSED | User heard no tones in 5V-fed run. I2S init and resource cleanup retain PASS; no speaker investigation in OLED phase. |

## Live preflight R9.4-USB — 2026-12-22

| Test | Result | Evidence / limit |
|---|---|---|
| Native USB COM10 enumeration | PASS | VID/PID 303A:1001, PnP OK, ProblemCode 0. |
| ROM communication | PASS | esptool 5.3.1, 115200 baud, `--before no-reset --after no-reset`; no reset issued. |
| Chip / flash / security | PASS | ESP32-S3 rev 0.2; flash 16 MiB; Secure Boot and Flash Encryption disabled. Chip info reports 8 MiB embedded PSRAM; runtime test not repeated. |
| Partition table | PASS | Live table at 0x8000, 3072 B, byte-identical to compiled default.csv; SHA-256 `148B959CBFF1C38AA8E1D5C0BA9D612C54997B945E56A63F41223EEF650653A1`. |
| OTA metadata | PASS | Read only at 0xE000, 8192 B; entry 0 seq=1 with valid CRC selects app0; entry 1 uninitialized. NVS was not read. |
| R9.4 binary | PASS | 359,424 B; SHA-256 `BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744`; payload `[0x10000,0x67C00)`, sector erase `[0x10000,0x68000)`. |
| R9.4 write / verify / runtime | NOT_RUN | No flash write has been authorized or performed. OLED/controller and buttons+OLED remain NOT_RUN. |

## Trạng thái R9.4-USB — 22-12-2026

R9.4 là diagnostic Native USB riêng cho OLED và 9 nút; Master, legacy và gTTS không đổi. BOARD_ONLY startup; I2C scan 100 kHz theo lệnh, kiểm tra ACK 0x3C/0x3D; controller không đoán theo địa chỉ mà phải chọn SSD1306/SH1106. Nút và OLED có thể chạy đồng thời với debounce 35 ms, live mode/mask/event/uptime.

Build Core 3.3.11 PASS: sketch 359.272 byte, RAM toàn cục 24.576 byte. Artifact 359.424 byte, SHA-256 BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744. Payload [0x10000,0x67C00), sector erase [0x10000,0x68000), bên trong app0. Regression PASS: 10 C++ executable, 37 Python tests, lesson/audio inventory PASS. COM10 Native USB enumeration PASS (303A:1001, PnP OK/0); đây chưa phải ROM/live preflight. R9.4 chưa flash; live chip/partition/OTA, OLED và tích hợp nút NOT_RUN. Loa DEFERRED/NOT_PASSED; I2S init và resource recovery lịch sử PASS. production_ready=false.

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

## R9.4 sau nạp — 2026-12-22

| Test | Kết quả | Bằng chứng / giới hạn |
|---|---|---|
| App-only write R9.4 | PASS | COM10, app0 0x10000; erase `[0x10000,0x68000)`; esptool báo data hash verified. |
| Independent verify-flash | PASS | 359424 B tại 0x10000, digest matched. |
| R9.4 runtime | PASS | Native USB collector thấy banner R9.4-USB, GPIO_REV=9.2, BOARD_ONLY, help/status/pins/health. |
| I2C discovery | FAIL / no ACK | Scan hoàn tất; status thấy `i2c_scanned=YES`, `oled_address=0x00`, `i2c_errors=224`. Không khởi tạo display driver. Cần kiểm tra dây/nguồn trước khi scan lại. |
| OLED display / controller | NOT_RUN | Chưa có ACK; controller chưa xác định. |
| Nút + OLED / 5 phút / recovery | NOT_RUN | Buttons OFF do dừng tại lỗi bus. |
| Audio | DEFERRED / NOT_PASSED | Không kích hoạt I2S theo phạm vi hiện tại. |
## R9.4 OLED recheck sau nối GND — 2026-12-22

| Test | Kết quả | Bằng chứng / giới hạn |
|---|---|---|
| Native USB / CLI | PASS | COM10 VID/PID 303A:1001, PnP 0; help/status/pins/health phản hồi. |
| I2C scan 100 kHz sau bổ sung GND | FAIL / bus chưa giao tiếp | `devices=0`, `0x3C=NO`, `0x3D=NO`; health `i2c_errors=112`, `init_errors=0`. Bộ đếm là mã Wire khác address NACK; firmware không lưu mã riêng để kết luận timeout cụ thể. |
| OLED controller/display | NOT_RUN | Không ACK; không khởi tạo driver. |
| Buttons + OLED, stability/recovery | NOT_RUN | Đã giữ buttons OFF. |

## Phân lập OLED — 2026-12-22

| Test | Kết quả | Bằng chứng / giới hạn |
|---|---|---|
| Phân loại i2c_errors=112 | PASS (phân tích) | TIMEOUT, theo source Core 3.3.11/IDF 5.5.5 và log; không phải đo trực tiếp mã raw. |
| Bài B: OLED cấp trực tiếp từ ESP32 | PASS | 0x3C ACK, `i2c_errors=0`, log `20261222T122837373Z`. |
| Bài A | NOT_RUN | Không còn cần thiết sau bài B. |
| OLED hiển thị, driver SSD1306, nguồn ESP32 | PASS_USER_CONFIRMED | Người dùng thấy các trang và mode luân phiên. |
| Bài C lần 1: HW-131 chưa bật | FAIL (đã giải thích) | TIMEOUT 112/112, log `20261222T123857047Z`. |
| Bài C lần 2: OLED cấp từ HW-131 đã bật, GND chung | PASS | 0x3C ACK, log `20261222T124635001Z`. |
| Bài D: VIN từ ESP32, giữ rail GND | NOT_RUN | Không còn cần thiết. |
| OLED recovery, 3 chu kỳ | PASS | Heap không đổi, log `20261222T124651006Z`. |
| Chín nút + OLED, chức năng | PASS_USER_CONFIRMED | 68 event, 21 mask, log `20261222T125049580Z`. |
| Chín nút + OLED, 5 phút | PASS | R9.5, 300,7 s, log `20261222T144808481Z`; lần trước dừng do người dùng rút USB. |
| R9.5-USB build/write/verify/boot | PASS | App-only, log `20261222T140105Z_r95_write_verify.txt`. |
| microSD: mount, manifest, SHA-256 | PASS | 88/88 file, 73 WAV, log `20261222T150024405Z`. |
| microSD recovery, 3 chu kỳ | PASS | Heap không đổi, log `20261222T150115818Z`. |
| Nhấn nút khi đang đọc SD | PASS | 122 event, 88/88 file, log `20261222T150410189Z`. |
| R9.6-USB build/write/verify/boot | PASS | App-only, log `20261222T153732Z_r96_write_verify.txt`; loa NOT_RUN. |
| Loa: tone 1 kHz, 4 mức | PASS_USER_CONFIRMED | Có tiếng, hơi rè; log `20261222T154446554Z`. |
| WAV từ SD ra loa | PASS_USER_CONFIRMED | Nghe được; log `20261222T154744950Z`. |
| Chất lượng âm | NOT_PASSED | Hơi rè; chờ thay loa. |
| Tất cả ngoại vi đồng thời, 5 phút | PASS (log) | 36/36 WAV, 98 event, 0 lỗi, log `20261222T160104300Z`; nhiệt ngoài chờ người dùng. |
| 64 mask | INCOMPLETE | 37/64. |

## Master Firmware trên board (2026-12-22)

| Hạng mục | Trạng thái | Ghi chú |
|---|---|---|
| Nạp app0 + verify | PASS | `20261222T162801Z_master_write_verify.txt` |
| Boot, OLED/SD/catalog | PASS (log) | `20261222T162801Z_master_boot.txt` |
| LED, PIN, Study, Practice, Message, Wi-Fi | NOT_RUN | |

### Cập nhật Master trên board (2026-12-23)

| Hạng mục | Trạng thái | Ghi chú |
|---|---|---|
| Đặt PIN, đăng nhập lại sau khi nạp | PASS | Log `20261222T172417Z`, `20261222T210216Z` |
| Tự khóa sau 2 phút | PASS (log) | `20261222T210216Z_master_study_test.txt` |
| Study Bài 1 | PASS_USER_CONFIRMED | Người dùng báo đã xong Bài 1 |
| Practice với chữ đã học, lưu tiến độ qua mất điện, Message, Wi-Fi | NOT_RUN | |
| 11 câu gTTS chuyển chế độ | NOT_RUN | Chờ duyệt chép thẻ và nạp |

Cập nhật 2026-12-23: tiến độ học còn nguyên (Progress 5) sau khi tắt nguồn lắp thẻ và nạp `51882BC5...`: PASS_USER_CONFIRMED. Người dùng chưa thấy ERROR.

Đổi PIN trên board: PASS_USER_CONFIRMED (loa đọc "Đã đổi mã PIN"; log `20261222T213202Z_master_feature_test.txt` có đúng 2 lần xử lý PIN trong SETTINGS). Đăng nhập lại bằng mã mới: chờ xác nhận.

Quên PIN trên board: PASS (người dùng xác nhận Progress vẫn 5; log `20261222T215931Z_master_reset_test.txt`: 1 lần RTC_SW_CPU_RST, PIN bị xóa rồi đặt lại, 0 lỗi). Practice chỉ đọc tên chữ: không có trong log này, chờ xác nhận. Wi-Fi: đang nhập cấu hình.

Cập nhật 2026-12-23 (Master `2712273C`): backend mock qua HTTPS trong LAN, số tin chưa đọc 0→1→2: PASS (log board). Hiển thị OLED: chờ người dùng xác nhận. Máy chủ mất kết nối rồi phục hồi: NOT_RUN. Tin Zalo thật: NOT_RUN.
