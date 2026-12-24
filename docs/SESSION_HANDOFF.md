# BÃ n giao phiÃªn Codex â€” BrailleBuddy VN IoT v2

## Checkpoint má»›i nháº¥t â€” GPIO Revision 9.2 (2026-12-20)

**Äá»c pháº§n nÃ y trÆ°á»›c; cÃ¡c má»¥c lá»‹ch sá»­ bÃªn dÆ°á»›i cÃ³ mapping vÃ  tráº¡ng thÃ¡i cÅ©, khÃ´ng Ã¡p dá»¥ng cho dÃ¢y hiá»‡n táº¡i.** User Ä‘Ã£ thay R9/9.1 báº±ng R9.2: D1â€“D6 `39,40,41,42,2,1`; Study/Practice/Submit `15,16,17`; OLED SDA/SCL `4,5`; SD CS/SCK/MOSI/MISO `9,10,11,12`; MAX98357A DOUT/BCLK/LRCK `18,8,6`; LED `7`. NÃºt `INPUT_PULLUP`, active LOW, GND chung. KhÃ´ng dÃ¹ng GPIO3, 35â€“38, 45, 48; INMP441 bá»‹ loáº¡i. Khi USB mÃ¡y tÃ­nh cáº¥p nguá»“n, HW-131 pháº£i rá»i Ä‘Æ°á»ng +5V ESP32; ngáº¯t má»i nguá»“n trÆ°á»›c khi Ä‘á»•i dÃ¢y.

Source, diagnostic, Master, GPIO host checks, BOM, wiring guide vÃ  Wokwi diagram Ä‘Ã£ Ä‘á»“ng bá»™. Sá»­a whitelist cáº§n cho phÃ©p GPIO39â€“42; láº§n build trÆ°á»›c khi sá»­a fail static assertion, sau Ä‘Ã³ build thÃ nh cÃ´ng. Master: Arduino Core 3.3.11 / default.csv / DIO / OPI / 16M, 1,145,939 B app, 61,428 B RAM; bin 1,146,080 B, SHA256 `66809F0F1EFD02465D47949F9A3A72D020644461A6127DA55194A674BF80C908`. Diagnostic: 1,012,871 B app, 48,364 B RAM; bin 1,013,024 B, SHA256 `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`. Partition table 3072 B equals verified flash backup table at 0x8000. app0 `[0x10000,0x150000)`; diagnostic bytes `[0x10000,0x107520)`, sector erase envelope `[0x10000,0x108000)`. Backup otadata seq=1 CRC-valid selects ota_0/app0; seq=0 is erased fallback. Prior bootloader evidence DIO/80 MHz IDF 5.5.5 matches build target, subject to live preflight. Rollback scope: restore app0 `[0x10000,0x150000)` from the protected backup after hash verification. OTA metadata/NVS/bootloader/partition/eFuse remain outside proposed write.

Regression: `tools/run_host_tests.ps1` PASS: 10 C++ executables, 26 Python tests, lesson inventory 29 letters/6 lessons, audio path inventory 73/73; backend pytest 7 PASS with one Starlette/httpx deprecation warning. No firmware was flashed; current board firmware remains old diagnostic R6. Do not use its peripheral commands with R9.2 wiring.

OPI proof: resolved FQBN reports `build.memory_type=dio_opi`; actual compile database uses the Core `dio_opi/include`; selected `sdkconfig.h` defines `CONFIG_SPIRAM_MODE_OCT 1`. Build scripts now validate those compiler inputs because a standalone copied `sdkconfig` in the output folder reports QUAD and is not the selected SDK header.

Retained hardware evidence: old Stability Test soak 600 seconds PASS; cold boot 10/10 PASS; OPI PSRAM 8 MiB and 64 KiB readback PASS. Do not repeat without an anomaly. Warm reset NOT_VERIFIED. LED GPIO15 prior PASS does not apply to LED7; require explicit user confirmation LED was moved before LED test. Six Braille buttons were user-confirmed on the same D1â€“D6 map; verify R9.2 integrated input but do not repeat GND troubleshooting. Function keys, OLED, SD, I2S, WAV, LED7, Wi-Fi/HTTPS, and full 64-mask integration are NOT_TESTED. Audio remains gTTS staging / human review pending and production_ready=false.

**Next gate:** user approved the exact R9.2 diagnostic artifact conditionally; user currently says they cannot enter download mode. COM9 is absent at last enumeration; the matching CH340 identity appeared as COM7, so re-enumerate and use the currently assigned port. Do not write until safe USB-only power is confirmed and live chip/flash/partition/OTA/security checks pass. Then only app0 at 0x10000; no merged image. Never write bootloader, partition, OTA metadata, NVS, eFuse. Capture serial and proceed incremental peripherals; no Master upload until separately approved. See `NEXT_STEPS.md` and `HARDWARE_TEST_GUIDE.md`.

## Checkpoint chá»‰ Ä‘á»c má»›i nháº¥t â€” 2026-12-16

Backup full flash qua COM9 **VERIFIED**: `%LOCALAPPDATA%\BrailleBuddyVN\flash-backups\2026-12-16-resumable\esp32s3_full_16mb.bin`, 16.777.216 byte, SHA-256 `CC34D4827FD6863131427AA83911CF3B5E45D14BF4659BE1CFAC82C857B5AE2F`, manifest 79 khá»‘i/108 lÆ°á»£t (22 fail trÆ°á»›c fallback), 7 sector Ä‘á»c láº¡i khá»›p. File nháº¡y cáº£m á»Ÿ LocalAppData ngoÃ i OneDrive/repo. DÃ¹ng `tools/backup_flash_readonly.ps1` Ä‘á»ƒ resume; code cÃ³ kiá»ƒm hash/chip MAC/coverage. Raw UART á»Ÿ `%LOCALAPPDATA%\BrailleBuddyVN\uart-captures\20261216T093648416Z_COM9_115200.*`, 1960 byte; boot hiá»‡n táº¡i `ESP32-S3 STABILITY TEST` cháº¡y 17 giÃ¢y khÃ´ng reset. Log RTCWDT cÅ© cÃ³ entry khÃ¡c, chÆ°a xÃ¡c Ä‘á»‹nh nguyÃªn nhÃ¢n; chá» ngÆ°á»i dÃ¹ng cho biáº¿t má»‘c náº¡p sketch. Bootloader/app0 há»£p lá»‡ DIO/80 MHz/4 MB, partition Ä‘Ãºng `default.csv`, app1 khÃ´ng cÃ³ image header. Xem `FLASH_RECOVERY_ANALYSIS.md` vÃ  `RAM_DIAGNOSTIC_FEASIBILITY.md`. **ChÆ°a ghi flash/NVS/eFuse, chÆ°a náº¡p master; `production_ready=false`.** Host 9 C++ + 23 Python PASS.

## Äiá»ƒm má»›i 2026-12-16: ROM UART0 vÃ  watchdog

Manual Download Mode trÃªn COM10 Ä‘Ã£ thÃ nh cÃ´ng: `read-mac`, `flash-id`, `get-security-info` exit 0, log `hardware/diagnostics/logs/2026-12-16_com10_*_manual_boot.txt`. Full 16 MB backup chÆ°a xong: Ä‘á»c dÃ i ngáº¯t, chia 64 KiB dá»«ng táº¡i 0x20000; chá»‰ cÃ³ hai khá»‘i Ä‘áº§u vÃ  vÃ i probe á»Ÿ `%LOCALAPPDATA%\BrailleBuddyVN\flash-backups`. KhÃ´ng dÃ¹ng chÃºng nhÆ° backup Ä‘áº§y Ä‘á»§. Bootloader 0x0 cÃ³ header 4 MB/DIO/80 MHz, checksum/hash há»£p lá»‡, IDF 5.5.5; flash tháº­t 16 MB. ChÆ°a quy nguyÃªn nhÃ¢n RTCWDT. Äang chá» ngÆ°á»i dÃ¹ng chuyá»ƒn má»™t cÃ¡p sang cá»•ng COM rá»“i BOOT+RST Ä‘á»ƒ thá»­ COM9; khÃ´ng ghi flash hoáº·c Ä‘á»•i partition.

COM9 Ä‘Ã£ Ä‘Æ°á»£c thá»­: manual BOOT+RST, read-mac/flash-id/security Ä‘á»u PASS; UART0 hai chiá»u hoáº¡t Ä‘á»™ng. Äá»c 256 KiB Ä‘áº§u qua COM9 PASS vÃ  128 KiB Ä‘áº§u khá»›p COM10; full backup 16 MB qua COM9 váº«n khÃ´ng xong vÃ¬ láº§n tiáº¿p theo khÃ´ng Ä‘á»“ng bá»™/stub treo. KhÃ´ng cÃ³ hash toÃ n flash. NgÆ°á»i dÃ¹ng Ä‘á»c nhÃ£n `S3-N16R8`, chÆ°a cháº¯c WROOM-1/WROOM-2. Chá» thu boot log thÆ°á»ng má»›i qua COM9 vÃ  chá»n cÃ¡ch backup á»•n Ä‘á»‹nh; khÃ´ng ghi flash.

Thá»­ thu Serial COM9 30 giÃ¢y Ä‘Æ°á»£c 322 byte nhÆ°ng `ReadExisting()` biáº¿n thÃ nh toÃ n dáº¥u `?`; khÃ´ng pháº£i log boot dÃ¹ng Ä‘Æ°á»£c vÃ  chÆ°a cÃ³ xÃ¡c nháº­n RST trong cá»­a sá»•. Láº§n sau lÆ°u byte thÃ´, Ä‘á»“ng bá»™ thá»i Ä‘iá»ƒm RESET. Host tests má»›i nháº¥t 9 C++ + 20 Python PASS. `production_ready=false`.

Báº£ng phÃ¢n vÃ¹ng chip khá»›p `default.csv` Core 3.3.11 **byte-for-byte** trÃªn 3072 byte; `esp_sr_16` váº«n khÃ´ng khá»›p. Core 3.3.11 chá»‰ cÃ³ bootloader S3 DIO 80 MHz prebuilt, khÃ´ng cÃ³ DIO 40 MHz. ChÆ°a xÃ¡c nháº­n chá»¯ trÃªn module WROOM; chÆ°a táº¡o/ghi recovery build.

Káº¿t quáº£ tiáº¿p theo: COM9 no-reset read-mac khÃ´ng má»Ÿ Ä‘Æ°á»£c (PnP COM9 `Unknown`); hiá»‡n chá»‰ COM10 VID303A/PID1001 PnP OK. COM10 no-reset read-mac Write timeout, trÆ°á»›c khi ngÆ°á»i dÃ¹ng xÃ¡c nháº­n BOOT+RST. Chá» ngÆ°á»i dÃ¹ng vÃ o Download Mode trÃªn COM10 rá»“i thá»­ láº¡i chá»‰ Ä‘á»c. Log `hardware/diagnostics/logs/2026-12-16_com*_read_mac_attempt.txt`. ChÆ°a cÃ³ backup/ghi flash.

NgÆ°á»i dÃ¹ng tháº¥y COM9 phÃ¡t `boot:0x3 (DOWNLOAD(USB/UART0))`/`waiting for download` sau BOOT+RST; boot thÆ°á»ng cháº¡y tá»›i `entry 0x403c8898` rá»“i reboot `rst:0x10 (RTCWDT_RTC_RST)`. Log lÃ  báº±ng chá»©ng ngÆ°á»i dÃ¹ng, chÆ°a cÃ³ esptool COM9 hai chiá»u hoáº·c backup trong phiÃªn nÃ y. COM9 PnP OK VID1A86/PID55D3; esptool 5.3.1 cÃ³ sáºµn. Äang chá» ngÆ°á»i dÃ¹ng Ä‘Ã³ng Serial Monitor vÃ  vÃ o Download Mode Ä‘á»ƒ cháº¡y `--before no-reset --after no-reset` chá»‰ Ä‘á»c. Náº¿u Ä‘á»“ng bá»™ thÃ nh cÃ´ng, sao lÆ°u toÃ n bá»™ 16 MB vÃ  kiá»ƒm hash trÆ°á»›c khi phÃ¢n tÃ­ch bootloader/partition/app; dump cÃ³ thá»ƒ chá»©a NVS bÃ­ máº­t, lÆ°u ngoÃ i OneDrive/repo. KhÃ´ng ghi phá»¥c há»“i trÆ°á»›c khi trÃ¬nh offsets/erase boundaries vÃ  nháº­n cháº¥p thuáº­n riÃªng. `production_ready=false`.

## Gate pre-flash má»›i nháº¥t â€” 2026-12-15: dá»«ng vÃ¬ partition mismatch

Kiá»ƒm thá»­ láº¡i: `powershell -NoProfile -File tools/run_host_tests.ps1` PASS (9 C++ + 20 Python). KhÃ´ng cÃ³ lá»‡nh ghi flash nÃ o Ä‘Æ°á»£c cháº¡y.

NgÆ°á»i dÃ¹ng xÃ¡c nháº­n board tráº§n vÃ  bá»‘n cáº¥u hÃ¬nh breadboard/GND trá»‘ng Ä‘á»u USB enumeration PASS; máº¡ch láº¯p Ä‘áº§y Ä‘á»§ váº«n máº¥t USB, nguyÃªn nhÃ¢n chÆ°a rÃµ. Board tráº§n trÃªn **COM10** PnP OK, VID303A/PID1001. Esptool 5.3.1 Ä‘á»c chip ESP32-S3 rev v0.2, ROM bÃ¡o PSRAM 8 MB, flash **16 MB**, Secure Boot/Flash Encryption **Disabled**, MAC trong log; táº¥t cáº£ chá»‰ Ä‘á»c vÃ  PASS. `read-flash 0x8000 0x1000` PASS; raw/log á»Ÿ `hardware/diagnostics/logs/2026-12-15_com10_*`.

**Dá»ªNG TRÆ¯á»šC UPLOAD:** báº£ng partition tháº­t NVS 0x9000/20 KiB, app0 0x10000/1280 KiB, app1 0x150000, spiffs 0x290000; build `esp_sr_16` app0 0x10000/3 MiB, app1 0x310000, spiffs 0x610000, cÃ³ model vÃ¹ng C10000. 62 byte khÃ¡c trong 3072 byte partition binary. Arduino upload máº·c Ä‘á»‹nh ghi láº¡i partition á»Ÿ 0x8000; khÃ´ng trá»±c tiáº¿p ghi NVS nhÆ°ng Ä‘á»•i layout vÃ  cÃ³ thá»ƒ lÃ m dá»¯ liá»‡u hiá»‡n há»¯u khÃ´ng truy cáº­p Ä‘Æ°á»£c. User yÃªu cáº§u dá»«ng náº¿u partition khÃ´ng tÆ°Æ¡ng thÃ­ch. **ChÆ°a upload/flash/erase/eFuse, chÆ°a cÃ³ BOARD_ONLY serial hoáº·c PSRAM runtime.** Artifact USB SHA-256 `66E641181520E3D754F436C6731B194A103339724083B92DFEEFBD54BBA1B338`, UART artifact giá»¯ nguyÃªn. KhÃ´ng tá»± chá»n app-only/migration; cáº§n tÃ¡c vá»¥ tiáº¿p theo cÃ³ phÆ°Æ¡ng Ã¡n dá»¯ liá»‡u rÃµ rÃ ng. `production_ready=false`.

## Cháº·n an toÃ n nguá»“n má»›i nháº¥t

NgÆ°á»i dÃ¹ng xÃ¡c nháº­n ESP32 khÃ´ng cáº¯m USB, HW-131 táº¯t. Äá»“ng há»“ thÃ´ng máº¡ch/Î©, que cháº¡m nhau gáº§n 0 Î©; giá»¯a chÃ¢n nhÃ£n 3V3/GND bÃ¡o á»•n Ä‘á»‹nh **0,9â€“1 Î©**. Chá»‰ lÃ  sá»‘ Ä‘o ngÆ°á»i dÃ¹ng, chÆ°a cÃ´ láº­p dÃ¢y/module hoáº·c kiá»ƒm Ä‘á»™c láº­p; áº£nh trÆ°á»›c cÃ²n nhiá»u dÃ¢y cáº¯m header. **KhÃ´ng cáº¥p nguá»“n, khÃ´ng thá»­ chip-id hoáº·c náº¡p**. Tiáº¿p theo: khi cáº£ hai nguá»“n ngáº¯t, ghi láº¡i dÃ¢y rá»“i thÃ¡o táº¥t cáº£ jumper khá»i board ESP32, Ä‘o láº¡i 3V3â€“GND trÃªn board tráº§n. Náº¿u váº«n gáº§n 1 Î© thÃ¬ dá»«ng vÃ  Ä‘iá»u tra board/Ä‘á»“ng há»“; náº¿u tÄƒng cao/OL thÃ¬ kiá»ƒm láº§n lÆ°á»£t dÃ¢y/module trÆ°á»›c khi cáº¥p Ä‘iá»‡n. `production_ready=false`.

## áº¢nh board/Ä‘o nguá»“n Ä‘ang chá» â€” 2026-12-15

Hai áº£nh ngÆ°á»i dÃ¹ng táº£i vá» Desktop cÃ³ tÃªn `1797331366321_...ecc93.jpg` vÃ  `1797331366343_...cfa08.jpg` (tÃªn Ä‘áº§y Ä‘á»§ á»Ÿ `HARDWARE_VALIDATION_REPORT.md`). Quan sÃ¡t Ä‘Æ°á»£c PCB `ESP32-S3`, cá»•ng COM vÃ  USB/USB-OTG riÃªng, cÃ¡p trong áº£nh á»Ÿ USB, LED Ä‘á» sÃ¡ng. KhÃ´ng Ä‘á»c cháº¯c chÃ¢n 3V3/GND hay revision tá»« áº£nh; tÃ¬nh tráº¡ng dÃ¢y trong áº£nh cÃ³ thá»ƒ trÆ°á»›c lÃºc cÃ´ láº­p. NgÆ°á»i dÃ¹ng cÃ³ Ä‘á»“ng há»“ DC; Ä‘Ã£ yÃªu cáº§u Ä‘o 3V3 so vá»›i GND **chá»‰ theo nhÃ£n rÃµ trÃªn board**, vá»›i má»™t nguá»“n USB/HW-131 táº¯t. Chá» giÃ¡ trá»‹ V hoáº·c áº£nh cáº­n cáº£nh chÃ¢n trÆ°á»›c bÆ°á»›c khÃ¡c. KhÃ´ng Ä‘o há»™, khÃ´ng coi LED lÃ  xÃ¡c nháº­n 3,3 V, khÃ´ng chip-id/partition/upload.

## Äiá»ƒm dá»«ng má»›i nháº¥t â€” native USB BOOT + RESET váº«n khÃ´ng enumerating (2026-12-15)

NgÆ°á»i dÃ¹ng Ä‘Ã£ thao tÃ¡c BOOT + RESET trÃªn cá»•ng USB tÃ­ch há»£p; khÃ´ng cÃ³ cá»•ng/thiáº¿t bá»‹ má»›i. CÃ´ng cá»¥ xÃ¡c nháº­n chá»‰ COM3â€“COM6, khÃ´ng cÃ³ VID303A trong PnP PresentOnly; COM10 VID303A/PID1001 chá»‰ lÃ  má»¥c `Unknown`. Log `hardware/diagnostics/logs/2026-12-15_native_usb_after_manual_boot.txt`. Native USB **chÆ°a cháº¡y esptool chip-id** vÃ¬ khÃ´ng cÃ³ port. COM9 trÆ°á»›c Ä‘Ã³ hiá»‡n/má»Ÿ Ä‘Æ°á»£c nhÆ°ng hai chip-id Ä‘á»u `No serial data received`, thu RESET 90 giÃ¢y 0 byte. ChÆ°a Ä‘á»c chip/flash/partition/security, chÆ°a báº£o Ä‘áº£m NVS, chÆ°a náº¡p hoáº·c cháº¡y sketch trÃªn board.

ÄÃ£ há»i ngÆ°á»i dÃ¹ng áº£nh/mÃ£ board vÃ  cÃ³ Ä‘á»“ng há»“ Ä‘o DC khÃ´ng Ä‘á»ƒ xÃ¡c Ä‘á»‹nh chÃ¢n 3V3/GND/Ä‘Æ°á»ng USB an toÃ n. KhÃ´ng tá»± Ä‘oÃ¡n chip/driver há»ng; khÃ´ng Ä‘á»•i dÃ¢y hay thá»­ COM khÃ¡c khi chÆ°a cÃ³ nháº­n diá»‡n. Báº£n build CDC riÃªng 1.006.207 B app/48.556 B RAM vÃ  SHA-256 `66E641181520E3D754F436C6731B194A103339724083B92DFEEFBD54BBA1B338`; artifact UART SHA-256 `A2856AAE63BF7BD30F16F682918CBBC308B509099646DC3856BAF7FF2CED980E`. Host 9 C++ + 20 Python PASS. `production_ready=false`.

## Native USB checkpoint má»›i nháº¥t â€” 2026-12-15

NgÆ°á»i dÃ¹ng Ä‘Ã£ chuyá»ƒn má»™t cÃ¡p sang cá»•ng USB tÃ­ch há»£p, HW-131 táº¯t, ngoáº¡i vi cÃ´ láº­p, Ä‘Ã¨n nguá»“n sÃ¡ng; ngÆ°á»i dÃ¹ng nÃ³i Windows trÆ°á»›c Ä‘Ã³ gÃ¡n COM10. MÃ´i trÆ°á»ng cÃ´ng cá»¥ lÃºc kiá»ƒm **khÃ´ng tháº¥y** COM10/VID303A hiá»‡n hÃ nh: .NET/PnP PresentOnly/registry/Arduino CLI chá»‰ COM3â€“COM6; VID303A/PID1001 Serial/JTAG/Composite chá»‰ náº±m á»Ÿ PnP `Unknown`. 20 máº«u liÃªn tiáº¿p khÃ´ng tháº¥y. NgÆ°á»i dÃ¹ng Ä‘Ã£ rÃºt/cáº¯m láº¡i, váº«n khÃ´ng tháº¥y COM10. ÄÃ£ há»i ngÆ°á»i dÃ¹ng giá»¯ BOOT, nháº¥n/tháº£ RESET, tháº£ BOOT **trÃªn cá»•ng USB**; chá» pháº£n há»“i. KhÃ´ng cháº¡y esptool trÃªn COM10 váº¯ng máº·t, khÃ´ng náº¡p.

Core 3.3.11 vá»›i artifact UART cÅ© cÃ³ `CDCOnBoot=Disabled` nÃªn `Serial` lÃ  UART0. ÄÃ£ build báº£n diagnostic USB riÃªng trong `.arduino-build-diagnostics-usb/` vá»›i FQBN `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=esp_sr_16,USBMode=hwcdc,CDCOnBoot=cdc`: PASS 1.006.207/3.145.728 B app, 48.556 B RAM; bin 1.006.352 B SHA-256 `66E641181520E3D754F436C6731B194A103339724083B92DFEEFBD54BBA1B338`. Artifact UART cÅ© giá»¯ nguyÃªn SHA-256 `A2856AAE63BF7BD30F16F682918CBBC308B509099646DC3856BAF7FF2CED980E`. Host 9 C++ + 20 Python PASS. Log enumeration: `hardware/diagnostics/logs/2026-12-15_native_usb_*.txt`.

Pre-flash váº«n BLOCKED: chÆ°a chip-id/flash-id/security-info/partition tháº­t, chÆ°a chá»©ng minh giá»¯ NVS. Chá»‰ khi native USB cÃ³ cá»•ng thá»±c, Ä‘á»c chip/flash, so partition vÃ  kiá»ƒm báº£o máº­t thÃ nh cÃ´ng má»›i cÃ¢n nháº¯c upload **diagnostic USB**; khÃ´ng erase/eFuse/master. `production_ready=false`.

## Äiá»ƒm dá»«ng COM9/ROM má»›i nháº¥t â€” 2026-12-15

NgÆ°á»i dÃ¹ng xÃ¡c nháº­n board cÃ³ hai cá»•ng: cÃ¡p hiá»‡n á»Ÿ cá»•ng nhÃ£n **COM** (COM9 qua USB-UART), cá»•ng nhÃ£n **USB** chÆ°a cáº¯m (COM10 chá»‰ lÃ  má»¥c PnP cÅ©). ÄÃ£ hÆ°á»›ng dáº«n chuyá»ƒn **má»™t cÃ¡p duy nháº¥t** tá»« COM sang USB, HW-131 táº¯t, ngoáº¡i vi giá»¯ cÃ´ láº­p; chá» ngÆ°á»i dÃ¹ng hoÃ n táº¥t. Sau Ä‘Ã³ pháº£i enumerating láº¡i VID/PID/cá»•ng thá»±c; khÃ´ng giáº£ Ä‘á»‹nh váº«n lÃ  COM10. Má»i lá»‡nh chip/flash/partition qua USB má»›i váº«n chÆ°a cháº¡y.

Láº§n kiá»ƒm cá»•ng cuá»‘i khi chá» chuyá»ƒn cÃ¡p: chá»‰ COM3â€“COM6, khÃ´ng cÃ³ COM9/COM10 hiá»‡n diá»‡n. Host regression sau chá»‰nh tÃ i liá»‡u: `tools/run_host_tests.ps1` exit 0, 9 C++ + 20 Python PASS. CÃ¢u há»i chuyá»ƒn cÃ¡p váº«n Ä‘ang chá» ngÆ°á»i dÃ¹ng tráº£ lá»i.

COM9 hiá»‡n diá»‡n trá»Ÿ láº¡i: .NET/PnP/registry/Arduino CLI Ä‘á»u tháº¥y, PnP OK, VID1A86/PID55D3, driver `usbser.inf` hoáº¡t Ä‘á»™ng, esptool vÃ  .NET má»Ÿ cá»•ng Ä‘Æ°á»£c. `Win32_SerialPort` rá»—ng; khÃ´ng dÃ¹ng riÃªng phÆ°Æ¡ng phÃ¡p Ä‘Ã³ Ä‘á»ƒ bÃ¡c cá»•ng. KhÃ´ng tháº¥y Serial Monitor chiáº¿m cá»•ng. Hai lá»‡nh esptool 5.3.1 `chip-id` qua COM9, má»™t láº§n default-reset vÃ  má»™t láº§n no-reset sau BOOT+RESET do ngÆ°á»i dÃ¹ng lÃ m, Ä‘á»u exit 2 `No serial data received`. Äá»c thá»¥ Ä‘á»™ng 5 giÃ¢y vÃ  thu 90 giÃ¢y lÃºc ngÆ°á»i dÃ¹ng nháº¥n RESET Ä‘á»u 0 byte. NgÆ°á»i dÃ¹ng xÃ¡c nháº­n Ä‘Ã¨n nguá»“n sÃ¡ng. Log á»Ÿ `hardware/diagnostics/logs/2026-12-15_*.txt`. Chá» nhÃ£n/áº£nh cá»•ng USB vÃ  model board Ä‘á»ƒ xÃ¡c minh Ä‘Æ°á»ng USB-UART; khÃ´ng thá»­ COM10 PnP Unknown theo suy Ä‘oÃ¡n.

**KhÃ´ng Ä‘á»c Ä‘Æ°á»£c chip, flash hay partition board; khÃ´ng upload hoáº·c má»Ÿ ngoáº¡i vi.** NVS chÆ°a thá»ƒ kiá»ƒm, Phase 1 váº«n BLOCKED. SHA-256 artifact BOARD_ONLY váº«n `A2856AAE63BF7BD30F16F682918CBBC308B509099646DC3856BAF7FF2CED980E`, khÃ´ng rebuild/sá»­a source. Sau khi cÃ³ Ä‘Æ°á»ng ROM giao tiáº¿p, pháº£i Ä‘á»c chip/flash vÃ  so partition tháº­t trÆ°á»›c náº¡p. Quyá»n náº¡p diagnostic cÃ³ Ä‘iá»u kiá»‡n váº«n cÃ²n; khÃ´ng náº¡p master, khÃ´ng erase/eFuse. `production_ready=false`.

## Äiá»ƒm dá»«ng thá»±c táº¿ má»›i nháº¥t â€” 2026-12-14

`powershell -NoProfile -File tools/run_host_tests.ps1` sau cáº­p nháº­t tÃ i liá»‡u exit 0: 9 C++ + 20 Python PASS. Kiá»ƒm láº¡i cá»•ng váº«n COM9 `Unknown`, khÃ´ng cÃ³ cá»•ng COM9 hoáº¡t Ä‘á»™ng.

NgÆ°á»i dÃ¹ng Ä‘Ã£ xÃ¡c nháº­n hoÃ n táº¥t gate dÃ¢y/nguá»“n vÃ  cho phÃ©p **náº¡p HardwareDiagnostics cÃ³ Ä‘iá»u kiá»‡n** sau khi Ä‘á»c chip/flash, so partition vÃ  báº£o vá»‡ NVS. Tuy nhiÃªn COM9 khÃ´ng hiá»‡n trong `GetPortNames()` hoáº·c `arduino-cli board list` khi kiá»ƒm thá»±c: chá»‰ COM3â€“COM6; PnP COM9 `Unknown`. **KhÃ´ng cháº¡y chip-id, khÃ´ng Ä‘á»c partition, khÃ´ng upload, khÃ´ng má»Ÿ Serial**. Log thá»±c á»Ÿ `hardware/diagnostics/logs/2026-12-14_preflash_port_check.txt`. ÄÃ£ há»i ngÆ°á»i dÃ¹ng kiá»ƒm/cáº¯m láº¡i duy nháº¥t USB khi HW-131 táº¯t, khÃ´ng Ä‘á»•i dÃ¢y module. Chá» COM9 hiá»‡n trá»Ÿ láº¡i trÆ°á»›c má»i lá»‡nh esptool.

Artifact BOARD_ONLY Ä‘Ã£ kiá»ƒm SHA-256 `A2856AAE63BF7BD30F16F682918CBBC308B509099646DC3856BAF7FF2CED980E`, binary 1.011.296 B; build diagnostic 1.011.143/3.145.728 B app, 48.364 B RAM. Core 3.3.11, FQBN 16M/OPI/`esp_sr_16`. CSV/bin compiled NVS 0x9000â€“0xDFFF; `flash_args` ghi 0x0, 0x8000, 0xE000, 0x10000, khÃ´ng trá»±c tiáº¿p chá»“ng NVS. **Pháº£i Ä‘á»c/so partition tháº­t 0x8000 trÆ°á»›c náº¡p**, vÃ¬ partition cÅ© khÃ¡c cÃ³ thá»ƒ khiáº¿n dá»¯ liá»‡u NVS máº¥t kháº£ nÄƒng truy cáº­p dÃ¹ khÃ´ng erase all. Náº¿u báº¥t tÆ°Æ¡ng thÃ­ch: dá»«ng. Sau khi Ä‘á»§ Ä‘iá»u kiá»‡n, chá»‰ upload diagnostic, rá»“i cháº¡y `help`, `status`, `test board` trÃªn Serial 115200; tuyá»‡t Ä‘á»‘i chÆ°a `confirm` ngoáº¡i vi. KhÃ´ng náº¡p master.

## Cáº­p nháº­t 2026-12-14: HardwareDiagnostics on-demand

**Baseline má»›i nháº¥t Ä‘Ã£ cháº¡y:** `powershell -NoProfile -File tools/build_diagnostics.ps1 -Kind Hardware` PASS 1.011.143/3.145.728 B app, 48.364 B RAM; `powershell -NoProfile -File tools/build_arduino.ps1` PASS 1.145.859/3.145.728 B app, 61.428 B RAM; `powershell -NoProfile -File tools/run_host_tests.ps1` PASS 9 C++ + 20 Python, inventory 29 chá»¯/6 bÃ i vÃ  73 audio path. Diagnostic binary SHA-256 `A2856AAE63BF7BD30F16F682918CBBC308B509099646DC3856BAF7FF2CED980E`; FQBN 16M/OPI/`esp_sr_16`. Test console lÃ  kiá»ƒm source/host, khÃ´ng pháº£i káº¿t quáº£ pháº§n cá»©ng. ChÆ°a gá»­i lá»‡nh tá»›i COM9.

Sketch cháº©n Ä‘oÃ¡n Ä‘Ã£ Ä‘á»•i sang `BOARD_ONLY` lÃºc khá»Ÿi Ä‘á»™ng: chá»‰ Serial 115200/bÃ¡o cÃ¡o chip, flash, PSRAM, reset, heap, build, GPIO Revision 6; khÃ´ng init chÃ¢n á»©ng dá»¥ng, OLED/I2C, SD/SPI, I2S, Wi-Fi hay LED/nÃºt. Lá»‡nh `test <má»¥c>` in tiá»n Ä‘iá»u kiá»‡n vÃ  `confirm <má»¥c>` má»›i kÃ­ch hoáº¡t; `stop`/`deinit` giáº£i phÃ³ng. Xem `HARDWARE_TEST_GUIDE.md`. `StorageManager::end()` vÃ  `AudioManager::end()` má»›i chá»‰ Ä‘Æ°á»£c diagnostic dÃ¹ng.

Build diagnostic Core 3.3.11 FQBN 16M/OPI/`esp_sr_16` PASS láº§n Ä‘áº§u 1.011.019/3.145.728 B flash á»©ng dá»¥ng, 48.364 B RAM; bÃ¡o cÃ¡o pháº§n cá»©ng ghi build cuá»‘i. Host trÆ°á»›c test má»›i 9 C++ + 18 Python PASS. **ChÆ°a upload/chip-id/read partition/Serial log; khÃ´ng cÃ³ hardware PASS.** COM9 Ä‘Æ°á»£c ngÆ°á»i dÃ¹ng xÃ¡c nháº­n lÃ  ESP32, USB lÃ  nguá»“n duy nháº¥t, HW-131 táº¯t, nhÆ°ng cÃ¡c module váº«n ná»‘i vÃ  dÃ¢y/nguá»“n chÆ°a xÃ¡c minh. Gate váº­t lÃ½ váº«n BLOCKED. KhÃ´ng dÃ¹ng artifact/hash vÃ  lá»‡nh sketch cÅ© trong cÃ¡c Ä‘oáº¡n lá»‹ch sá»­ bÃªn dÆ°á»›i Ä‘á»ƒ náº¡p.

## Äiá»ƒm dá»«ng má»›i: Phase Physical Hardware Validation â€” 2026-12-14

NgÆ°á»i dÃ¹ng Ä‘Ã£ cho phÃ©p **chá»‰ upload HardwareDiagnostics sau khi xÃ¡c nháº­n dÃ¢y/nguá»“n/COM thá»±c**. NgÆ°á»i dÃ¹ng xÃ¡c nháº­n USB mÃ¡y tÃ­nh lÃ  nguá»“n duy nháº¥t, HW-131 Ä‘Ã£ ngáº¯t vÃ  COM9 lÃ  ESP32; cÃ¡c module/nÃºt váº«n ná»‘i, chÆ°a kiá»ƒm dÃ¢y/má»©c nguá»“n/GND hoáº·c cÃ´ láº­p board, nÃªn **chÆ°a upload**. COM9 lÃ  USB VID `1A86`, PID `55D3`, serial `5B3E035953`, nhÆ°ng tool chÆ°a cháº¡y chip-id. File `.arduino-build-diagnostics/HardwareDiagnostics.ino.bin` 526.048 B, SHA256 `B39EED0344683EC6198C24D2B0B42E1C4073AD46AC4DCDC66DF637A371DDD798`, má»›i hÆ¡n má»i source liÃªn quan; build options Ä‘Ãºng `FlashSize=16M,PSRAM=opi,PartitionScheme=esp_sr_16`, Core 3.3.11. TrÆ°á»›c náº¡p pháº£i báº£o vá»‡ NVS báº±ng cÃ¡ch so partition table hiá»‡n táº¡i, khÃ´ng chá»‰ dá»±a vÃ o `EraseFlash=none`. Xem `HARDWARE_VALIDATION_REPORT.md` vÃ  `NEXT_STEPS.md`. Má»‘c build Revision 6 váº«n master 1.145.859/61.428, diag 525.904/30.560; **chÆ°a cÃ³ log Serial/chip/PSRAM/heap/reset reason hoáº·c hardware PASS**. KhÃ´ng náº¡p master cho Ä‘áº¿n khi ngÆ°á»i dÃ¹ng cho phÃ©p riÃªng.

## Cáº­p nháº­t Revision 6 â€” 2026-12-12

YÃªu cáº§u má»›i thay báº£ng GPIO/breadboard cÅ© trong pháº§n lá»‹ch sá»­ dÆ°á»›i Ä‘Ã¢y. `BrailleConfig.h`: D1â€“D6 39/40/41/42/2/1; Há»c/Luyá»‡n/Gá»­i 6/7/8; SD CS/MISO/MOSI/SCK 9/10/11/12 á»Ÿ 4 MHz; OLED SDA/SCL 4/5 á»Ÿ 100 kHz; ampli WS/DIN/BCLK 16/17/18; LED15 tÃ¹y chá»n; mic 14/21/47 NOT_INSTALLED. SÃ¡u chÃ¢n Braille vÃ  hai chÃ¢n OLED Ä‘Æ°á»£c ngÆ°á»i dÃ¹ng xÃ¡c nháº­n; nÃºt chá»©c nÄƒng, dÃ¢y SD, thá»© tá»± tÃ­n hiá»‡u ampli vÃ  LED cÃ²n cáº§n xÃ¡c nháº­n. GND hai bÃ n ngoÃ i chÆ°a cÃ³ phÃ©p Ä‘o continuity. Xem `HARDWARE_VALIDATION_REPORT.md` cho cháº·n trÆ°á»›c náº¡p vÃ  lá»‡nh dá»± kiáº¿n. ChÆ°a cÃ³ quyá»n náº¡p board.

Ã‚m active váº«n Piper, gTTS 73 WAV á»Ÿ staging chÆ°a duyá»‡t. CÃ´ng cá»¥ `prepare_gtts_dev_sdcard.py` Ä‘Ã£ táº¡o gÃ³i **riÃªng** `sdcard_gtts_dev/` cho thá»­ phÃ¡t triá»ƒn, giá»¯ `production_ready=false`; khÃ´ng thay WAV trong `sdcard/` hoáº·c `assets/audio_sd/`. GÃ³i active Ä‘Æ°á»£c tÃ¡i Ä‘Ã³ng vá»›i `spi_clock_hz=4000000`, validator active/dev 0 lá»—i. Quyá»n phÃ¢n phá»‘i gTTS vÃ  nghe tá»«ng chá»¯/lá»i váº«n HUMAN_REVIEW_PENDING. Build master **1.145.859/61.428**, diagnostic **525.904/30.560** byte flash/RAM; host **9 C++ + 18 Python**, backend **7 PASS**. CÃ¡c sá»‘ bÃªn dÆ°á»›i lÃ  má»‘c 2026-12-10; xem `HARDWARE_VALIDATION_REPORT.md` cho lá»‡nh kiá»ƒm má»›i. KhÃ´ng cÃ³ pháº§n cá»©ng PASS.

**Má»‘c xÃ¡c minh:** 2026-12-10, workspace `C:\Users\dinom\OneDrive\Desktop\Braile Buddy VN`. Äá»c `AGENTS.md` vÃ  Master Prompt trÆ°á»›c khi sá»­a mÃ£. Workspace **khÃ´ng cÃ³ `.git`**; khÃ´ng tá»± táº¡o repository. ÄÃ¢y lÃ  dá»± Ã¡n Ä‘ang triá»ƒn khai, khÃ´ng báº¯t Ä‘áº§u láº¡i P0/P1. Chá»‰ sá»‘ bÃªn dÆ°á»›i lÃ  build/host, **chÆ°a pháº£i nghiá»‡m thu pháº§n cá»©ng**.

## 1. Tá»•ng quan dá»± Ã¡n

- Thiáº¿t bá»‹ há»c/luyá»‡n chá»¯ ná»•i tiáº¿ng Viá»‡t vÃ  nháº¯n tin Zalo OA qua backend Ä‘á»™c láº­p, hoáº¡t Ä‘á»™ng báº±ng 9 nÃºt vÃ  Ã¢m thanh offline, cÃ³ PIN toÃ n thiáº¿t bá»‹. KhÃ´ng cÃ³ gá»i thoáº¡i/VoIP. Khi máº¥t Wi-Fi/backend, Há»c vÃ  Luyá»‡n táº­p pháº£i tiáº¿p tá»¥c Ä‘Æ°á»£c.
- ESP32-S3-N16R8, flash 16 MB, OPI PSRAM 8 MB; firmware Arduino C++ trong `firmware/`, tÃ i nguyÃªn JSON/WAV khÃ´ng nháº¡y cáº£m trÃªn tháº» **microSD SPI** á»Ÿ `sdcard/`, PIN/Wi-Fi/backend profile trong NVS, backend FastAPI + SQLite + mock Zalo trong `backend/`. KhÃ´ng dÃ¹ng laptop, Python hay USB data khi váº­n hÃ nh bÃ¬nh thÆ°á»ng.
- GPIO táº­p trung táº¡i `firmware/BrailleConfig.h`: D1â€“D6 = 39/40/41/42/2/1; Há»c/Luyá»‡n/Gá»­i = 4/5/48; SD CS/MOSI/SCK/MISO = 10/11/12/13; MAX98357A BCLK/WS/DIN = 18/8/17; OLED SDA/SCL = 6/7; LED = 15. **GPIO14/21/47 dÃ nh riÃªng cho INMP441**, khÃ´ng Ä‘áº¥u trong profile hiá»‡n táº¡i. Cáº§n xÃ¡c minh board revision/GPIO48/nguá»“n thá»±c trÆ°á»›c khi náº¡p.
- Toolchain: Arduino IDE bundled `arduino-cli` 1.5.1, ESP32 Arduino Core 3.3.11, FQBN `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=esp_sr_16`; máº·c Ä‘á»‹nh `PROFILE_STANDALONE_NO_MIC`. Build `FullWithMic` chá»‰ giá»¯ tÃªn/Ä‘áº·t chÃ¢n, chÆ°a báº­t chá»©c nÄƒng microphone.
- Giá»¯ `legacy/` nguyÃªn byte; khÃ´ng flash/xÃ³a NVS tháº­t/format SD/deploy public khi chÆ°a Ä‘Æ°á»£c phÃ©p. KhÃ´ng hardcode hay log secret. KhÃ´ng dÃ¹ng checksum SHA256 nhÆ° chá»¯ kÃ½ sá»‘. KhÃ´ng coi mock Zalo, build, Wokwi hay WAV validator lÃ  báº±ng chá»©ng cháº¡y thá»±c táº¿.

## 2. Triá»ƒn khai hiá»‡n táº¡i

| Pháº§n | Tráº¡ng thÃ¡i thá»±c táº¿ | File chÃ­nh |
|---|---|---|
| NÃºt/state/OLED/LED/idle | CÃ³ logic debounce 35 ms, double 350 ms, long 2 s, snapshot chord, boot/wake guard, auto-lock 120 s; host PASS, board NOT RUN | `firmware/InputManager.h`, `StateMachine.h`, `DisplayManager.h`, sketch chÃ­nh |
| PIN/NVS | Setup/login offline, PBKDF2-HMAC-SHA256 120.000 vÃ²ng, salt 16 B, verifier 32 B, 5 sai khÃ³a 60 s ká»ƒ cáº£ reboot; PIN corrupt fail closed; chÆ°a Ä‘o latency/flash encryption trÃªn board | `AuthenticationManager.h`, `NvsProgressStore.h` |
| Há»c/luyá»‡n offline | 29 chá»¯, 6 bÃ i, resume/progress, gá»£i Ã½/replay; engine/host PASS. Mapping `SOURCE_VERIFIED`, **chÆ°a `INSTRUCTOR_APPROVED`**, production khÃ´ng má»Ÿ ná»™i dung nÃ y; build `SourceVerifiedDev` dÃ nh cho thá»­ nghiá»‡m cÃ³ nhÃ£n | `OfflineLearning.h`, `OfflineController.h`, `VietnameseCatalog.h`, `SdLessonCatalog.h`, `assets/lessons.json` |
| SPI/audio | Mount/remount cÃ³ kiá»ƒm kÃ­ch thÆ°á»›c/path/SHA256, WAV PCM16 mono16k stream queue 512 B/tick; 73 WAV active cÃ³ Ä‘á»‹nh dáº¡ng há»£p lá»‡ nhÆ°ng ngÆ°á»i dÃ¹ng **tá»« chá»‘i phÃ¡t Ã¢m chá»¯ cÃ¡i Piper**; chÆ°a thá»­ loa/SD tháº­t | `StorageManager.h`, `AudioManager.h`, `sdcard/` |
| Wi-Fi/provisioning/HTTPS | Wi-Fi reconnect, NVS profile, cá»­a USB Serial 60 s chá»‰ sau PIN/SETTINGS; NVS/USB cÃ²n plaintext. Worker HTTPS CA + NTP gá»i **`GET /v1/inbox/unread-count` sau PIN**, parser â‰¤128 B, hiá»ƒn thá»‹ sá»‘ Ä‘áº¿m tá»‘i Ä‘a 255 vÃ  xÃ³a khi khÃ³a; build/host PASS, TLS/board NOT RUN | `WiFiManager.h`, `LocalProvisioning.h`, `BackendProfileStore.h`, `NetworkManager.h`, `NetworkResponsePolicy.h` |
| Tin nháº¯n firmware | `MessageComposer` soáº¡n/xÃ³a/space/menu vÃ  ranh giá»›i xÃ¡c nháº­n á»Ÿ má»©c logic; chÆ°a cÃ³ chá»n contact, inbox body, lÆ°u draft, dynamic TTS, API gá»­i/ACK hoáº·c mock E2E thiáº¿t bá»‹ | `MessageComposer.h`, sketch chÃ­nh |
| Backend | FastAPI/SQLite WAL, Bearer device/admin, allowlist contact, queue/idempotency, inbox cursor/ACK, dedup mock, tráº¡ng thÃ¡i `MOCK_ACCEPTED`/`FAILED`/`UNKNOWN`; 7 pytest PASS. `/webhooks/zalo` tráº£ 503; chÆ°a RealZaloProvider | `backend/app.py`, `db.py`, `provider.py`, `worker.py`, `tests/test_api.py` |
| AI/voice/Zalo tháº­t | AI spelling vÃ  dynamic TTS chÆ°a tÃ­ch há»£p. INMP441 khÃ´ng cÃ³; wake/STT/voice command `BLOCKED_HARDWARE`/`DEFERRED`. KhÃ´ng cÃ³ VoIP | `docs/IMPLEMENTATION_PLAN.md`, `docs/KNOWN_ISSUES.md` |

Backend cháº¡y Ä‘á»™c láº­p theo `deploy/compose.yaml`; Compose **chá»‰ kiá»ƒm cáº¥u hÃ¬nh**, chÆ°a cÃ³ nghiá»‡m thu container/public server. `hardware/diagnostics/` cÃ³ sketch pháº§n cá»©ng vÃ  microphone tÃ¡ch riÃªng; chÆ°a náº¡p. `docs/HARDWARE_TEST_GUIDE.md` lÃ  quy trÃ¬nh thá»­ thá»§ cÃ´ng.

## 3. Baseline má»›i nháº¥t Ä‘Ã£ cháº¡y láº¡i

CÃ¡c lá»‡nh cháº¡y ngÃ y 2026-12-10 trong workspace hiá»‡n táº¡i; exit 0 trá»« khi ghi khÃ¡c:

| Kiá»ƒm tra | Lá»‡nh | Káº¿t quáº£ |
|---|---|---|
| Firmware production khÃ´ng mic | `powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_arduino.ps1` | **PASS**, 1.145.791 / **3.145.728 B** phÃ¢n vÃ¹ng á»©ng dá»¥ng (36,4%); **61.428 B** RAM toÃ n cá»¥c (18%). KhÃ´ng pháº£i phÃ©p Ä‘o heap/PSRAM runtime. |
| Host | `powershell -NoProfile -ExecutionPolicy Bypass -File tools/run_host_tests.ps1` | **PASS: 9 C++ + 18 Python unittest**, thÃªm validator inventory 29 chá»¯/6 bÃ i vÃ  73 Ä‘Æ°á»ng dáº«n audio. |
| Backend | `$env:UV_CACHE_DIR='.uv-cache'; uv run --project backend --extra test python -m pytest backend/tests -q --basetemp backend/.pytest-handoff -p no:cacheprovider` | **7 PASS**, 1 cáº£nh bÃ¡o Starlette TestClient upstream. Mock only. |
| Ná»™i dung | `python tools/validate_lessons.py` | **PASS** inventory 29/6; khÃ´ng pháº£i instructor approval. |
| gTTS staging | `$env:PYTHONIOENCODING='utf-8'; python tools/validate_gtts_stage.py` | **73 WAV, 0 lá»—i, 0 cáº£nh bÃ¡o Ä‘oáº¡n ngáº¯n**; phÃ¡t Ã¢m HUMAN_REVIEW_PENDING. |
| GÃ³i SD active | `python tools/validate_audio.py --sd-root sdcard`; `python tools/validate_sdcard.py` | **73 path, 0 lá»—i; 86 báº£n ghi gÃ³i, 0 lá»—i**; `production_ready=false`. |
| Compose | `docker compose -f deploy/compose.yaml config --no-env-resolution -q` | **PASS cáº¥u hÃ¬nh**; chÆ°a `up`/deploy. |

Build pháº§n cá»©ng cháº©n Ä‘oÃ¡n tá»«ng PASS trong milestone trÆ°á»›c; **khÃ´ng cháº¡y láº¡i trong bÃ n giao nÃ y**. Board, pin, OLED, MAX98357A, SPI SD, Wi-Fi tháº­t, PSRAM runtime, NVS tháº­t, thá»i gian PBKDF2 vÃ  nguá»“n pin Ä‘á»u **NOT RUN**.

## 4. TÃ¬nh tráº¡ng Ã¢m thanh

- Piper `vi_VN-vais1000-medium` táº¡o 23/29 WAV chá»¯ thÃ´ dÆ°á»›i 0,20 s (trung vá»‹ 0,128 s); ngÆ°á»i dÃ¹ng nghe Ã¢m nhÆ° tiáº¿ng thá»Ÿ. Äo cÃ¡c giai Ä‘oáº¡n táº¡i `audio_diagnostics/reports/measurements.json` cho tháº¥y bá»™ cáº¯t RMS gáº§n nhÆ° khÃ´ng loáº¡i máº«u: lá»—i Ä‘Ã£ cÃ³ tá»« Ä‘áº§u tá»•ng há»£p kÃ½ tá»± cÃ´ láº­p. Xem `docs/AUDIO_ROOT_CAUSE_ANALYSIS.md`.
- gTTS **thá»­ nghiá»‡m** 2.5.4 (`lang=vi`, thÆ°á»ng/cháº­m, chá»¯ thÆ°á»ng/hoa) táº¡o **116 á»©ng viÃªn = 29Ã—4** táº¡i `audio_diagnostics/gtts/raw_mp3/alphabet/` vÃ  `audio_diagnostics/gtts/decoded/alphabet/`. Cache má»›i cÃ³ 167 MP3 duy nháº¥t á»Ÿ `audio_diagnostics/gtts/raw_mp3/cache/`, Ä‘á»™c láº­p Piper. 24 playlist á»Ÿ `audio_diagnostics/gtts/playlists/`; [trang nghe](../audio_diagnostics/gtts/reports/review.html), [báº£ng 29 chá»¯](GOOGLE_TTS_BENCHMARK.md), [phiáº¿u duyá»‡t](ALPHABET_PRONUNCIATION_REVIEW.md). Trung vá»‹ WAV chá»¯ hoa cháº­m gTTS 0,864 s; **thá»i lÆ°á»£ng khÃ´ng xÃ¡c nháº­n phÃ¡t Ã¢m Ä‘Ãºng**.
- `assets/audio_work/gtts_stage/` cÃ³ **73 WAV má»›i** (15.244.606 B), dÃ¹ng táº¡m chá»¯ hoa cháº­m, 600 ms im láº·ng ná»™i bá»™ vÃ  Ä‘Ãºng 8.000 máº«u zero cuá»‘i. Metadata/checksum á»Ÿ `audio_diagnostics/gtts/reports/stage_manifest.json`; validator PASS ká»¹ thuáº­t. `assets/audio_sd/` váº«n lÃ  **73 WAV Piper cÅ©** (9.194.760 B), `assets/audio_manifest.json` vÃ  `sdcard/` váº«n mÃ´ táº£ báº£n active. KhÃ´ng ghÃ©p máº«u Piper lá»—i vÃ o gTTS.
- **ChÆ°a cÃ³ chá»¯ nÃ o `HUMAN_REVIEW_PASS`.** GÃ³i active Ä‘Ã£ bá»‹ ngÆ°á»i dÃ¹ng Ä‘Ã¡nh giÃ¡ khÃ´ng Ä‘áº¡t phÃ¡t Ã¢m chá»¯; gÃ³i gTTS chÆ°a Ä‘Æ°á»£c nghe duyá»‡t. KhÃ´ng thay active hoáº·c SD cho Ä‘áº¿n khi ngÆ°á»i dÃ¹ng chá»n/duyá»‡t máº«u cho tá»«ng chá»¯. Quy trÃ¬nh sau duyá»‡t: ghi lá»±a chá»n/ngÆ°á»i/ngÃ y; kiá»ƒm quyá»n dÃ¹ng/phÃ¢n phá»‘i nguá»“n Ã¢m; táº¡o láº¡i WAV dáº¡y tá»« máº«u Ä‘Ã£ chá»n vÃ  rÃ  44 lá»i khÃ¡c; kiá»ƒm 600/500 ms, Ä‘á»‹nh dáº¡ng, checksum, dot tá»« dataset; cáº­p nháº­t `assets/audio_manifest.json` vÃ  audio active; **sau Ä‘Ã³** cháº¡y `tools/prepare_sdcard.py`, `validate_audio.py`, `validate_sdcard.py`. Hiá»‡n **chÆ°a cÃ³ cÃ´ng cá»¥ promotion gTTS an toÃ n**; pháº£i triá»ƒn khai cá»•ng duyá»‡t trÆ°á»›c khi thá»±c hiá»‡n bÆ°á»›c nÃ y. `build_alphabet_audio.py` chá»‰ cháº·n táº¡o láº¡i WAV Piper khi chÆ°a duyá»‡t, khÃ´ng pháº£i cÃ´ng cá»¥ promotion gTTS.
- gTTS dÃ¹ng giao diá»‡n Google Translate **khÃ´ng chÃ­nh thá»©c**, khÃ´ng cÃ³ API/SLA production; quyá»n phÃ¢n phá»‘i Ã¢m táº¡o ra chÆ°a xÃ¡c minh. Chá»‰ dÃ¹ng thá»­ phÃ¡t triá»ƒn ná»™i bá»™, khÃ´ng dÃ¹ng cho dynamic TTS/tin riÃªng. Google Cloud TTS lÃ  phÆ°Æ¡ng Ã¡n API chÃ­nh thá»©c náº¿u gTTS khÃ´ng phÃ¹ há»£p, cáº§n credentials vÃ  phÃª duyá»‡t chi phÃ­. KhÃ´ng gá»i API tráº£ phÃ­. KhÃ´ng flash/gáº¯n gÃ³i stage lÃªn SD tháº­t.
- `tools/benchmark_vieneu.py` lÃ  thá»­ nghiá»‡m provider thay tháº¿ chÆ°a cháº¡y táº¡o máº«u; khÃ´ng tÃ­nh lÃ  káº¿t quáº£ benchmark hoáº·c nguá»“n Ã¢m Ä‘Ã£ chá»n.

## 5. Quyáº¿t Ä‘á»‹nh kiáº¿n trÃºc vÃ  báº£o máº­t

- Flash chá»©a Master Firmware (driver, state, PIN, policy, native learning/message); microSD SPI chá»©a dataset, bÃ i há»c, WAV vÃ  config khÃ´ng nháº¡y cáº£m. JSON/manifest bá»‹ giá»›i háº¡n kÃ­ch thÆ°á»›c vÃ  path, bÃ i há»c náº¡p theo nhu cáº§u. KhÃ´ng cháº¡y binary/script tá»« SD; SHA256 chá»‰ kiá»ƒm toÃ n váº¹n. Secrets khÃ´ng náº±m trÃªn SD.
- Máº·c Ä‘á»‹nh khÃ´ng khá»Ÿi táº¡o microphone RX, task wake/STT hay USB OTG. GPIO14/21/47 giá»¯ trá»‘ng. TTS static tá»« SD Ä‘á»™c láº­p mic; AI/dynamic TTS backend cÃ²n thiáº¿u.
- PIN pháº£i má»Ÿ trÆ°á»›c chá»©c nÄƒng; serial provisioning chá»‰ trong SETTINGS 60 s sau PIN; khÃ´ng cÃ³ network/voice/Serial bypass PIN. NVS verifier salted PBKDF2, so sÃ¡nh cá»‘ Ä‘á»‹nh, khÃ³a 60 s sau 5 lá»—i, reboot khÃ´ng xÃ³a lockout. NVS/USB chÆ°a mÃ£ hÃ³a, thiáº¿u secure boot/flash encryption vÃ  quy trÃ¬nh recovery/chuyá»ƒn PIN production.
- Backend URL pháº£i HTTPS, CA PEM Ä‘Æ°á»£c parse/lÆ°u NVS; worker chá» NTP há»£p lá»‡ vÃ  khÃ´ng gá»i `setInsecure()`. Worker hiá»‡n chá»‰ Ä‘á»“ng bá»™ **sá»‘ lÆ°á»£ng** tin chÆ°a Ä‘á»c sau PIN, khÃ´ng cÃ³ ná»™i dung tin nháº¯n. Profile backend má»›i cáº§n reboot Ä‘á»ƒ worker náº¡p láº¡i. TLS/hostname/timeout trÃªn board chÆ°a thá»­.
- Zalo chá»‰ lÃ  **Official Account OpenAPI/Webhook**; khÃ´ng giáº£ Ä‘á»‹nh gá»­i tá»± do tá»›i tÃ i khoáº£n cÃ¡ nhÃ¢n. `MockZaloProvider` khÃ´ng chá»©ng minh Zalo tháº­t; thiáº¿u adapter tháº­t, token lifecycle, webhook validator/credentials. Backend idempotency key vÃ  event ID chá»‘ng trÃ¹ng; worker chuyá»ƒn `SUBMITTING` sau restart sang `UNKNOWN`, khÃ´ng retry mÃ¹ khi káº¿t quáº£ provider khÃ´ng rÃµ. `MOCK_ACCEPTED` hoáº·c `OA_ACCEPTED` chá»‰ lÃ  tiáº¿p nháº­n, khÃ´ng pháº£i delivered/read.

## 6. Blocker cÃ²n láº¡i

1. **Nghe duyá»‡t:** 29 chá»¯ gTTS, nhÃ³m dáº¥u vÃ  44 lá»i khÃ¡c; ngÆ°á»i dÃ¹ng chÆ°a chá»n máº«u. Quyá»n phÃ¢n phá»‘i Ã¢m gTTS chÆ°a xÃ¡c minh. Active Piper phÃ¡t Ã¢m khÃ´ng Ä‘áº¡t.
2. **ChuyÃªn mÃ´n Braille:** 29 chá»¯, 5 dáº¥u vÃ  quy táº¯c liÃªn quan má»›i `SOURCE_VERIFIED` tá»« ThÃ´ng tÆ° 15/2019, chÆ°a `INSTRUCTOR_APPROVED`; production content gate váº«n Ä‘Ã³ng.
3. **Pháº§n cá»©ng:** chÆ°a náº¡p/cháº¡y ESP32 tháº­t; GPIO48, SD, loa, OLED, PSRAM, NVS, PIN latency/lockout, Wi-Fi reconnect, nguá»“n Ä‘á»™c láº­p Ä‘á»u chá» thá»­.
4. **Dá»‹ch vá»¥:** chÆ°a cÃ³ Zalo OA credentials/contract tÃ­ch há»£p tháº­t; webhook/refresh token chÆ°a triá»ƒn khai. Backend mock lÃ  báº±ng chá»©ng pháº§n má»m, khÃ´ng pháº£i OA.
5. **Firmware messaging:** chÆ°a cÃ³ contact list, inbox body, draft bá»n, send HTTPS/ACK/retry, xÃ¡c nháº­n ná»™i dung báº±ng TTS Ä‘á»™ng. Backend Ä‘Ã£ cÃ³ API ná»n.
6. **Microphone:** thiáº¿u INMP441; wake/STT/voice command deferred, khÃ´ng cháº·n offline/messaging nÃºt. AI chÃ­nh táº£/dynamic TTS backend cÅ©ng chÆ°a lÃ m.
7. **Báº£o máº­t production:** NVS/USB plaintext, thiáº¿u flash encryption/secure boot, token rotation, backend TLS reverse proxy/rate limit/backup, thá»­ xÃ¢m nháº­p.

## 7. CÃ´ng viá»‡c tiáº¿p theo theo phá»¥ thuá»™c

| Æ¯u tiÃªn | File cÃ³ sáºµn / má»©c hiá»‡n táº¡i | Cáº§n lÃ m vÃ  phá»¥ thuá»™c | Äiá»u kiá»‡n cháº¥p nháº­n vÃ  test |
|---|---|---|---|
| 1. Duyá»‡t audio vÃ  cháº·n promotion | `tools/generate_audio.py`, `validate_gtts_stage.py`, `docs/GOOGLE_TTS_BENCHMARK.md`, `ALPHABET_PRONUNCIATION_REVIEW.md`; 116 máº«u + 73 stage PASS Ä‘á»‹nh dáº¡ng | **Chá» ngÆ°á»i dÃ¹ng nghe chá»n**, xÃ¡c minh quyá»n phÃ¢n phá»‘i; náº¿u Ä‘Æ°á»£c duyá»‡t, thÃªm cÃ´ng cá»¥ promotion cÃ³ review gate, khÃ´ng láº¥y máº·c Ä‘á»‹nh `upper_slow` nhÆ° phÃª duyá»‡t | 29 lá»±a chá»n cÃ³ ngÆ°á»i/ngÃ y, 44 lá»i cÃ²n láº¡i nghe kiá»ƒm, stage/active/SD checksum vÃ  600/500 ms PASS; khÃ´ng gÃ¡n PASS báº±ng Ä‘o thá»i lÆ°á»£ng |
| 2. Duyá»‡t ná»™i dung Braille | `assets/lessons.json`, `tone_marks.json`, `docs/CONTENT_AUTHORING.md`; SOURCE_VERIFIED | GiÃ¡o viÃªn/chuyÃªn gia xÃ¡c nháº­n dot/mask, dáº¥u, `qu`/`gi`, chá»¯ hoa/dáº¥u cÃ¢u; chá»‰ sau Ä‘Ã³ má»Ÿ production gate | Golden vectors + `validate_lessons.py` PASS; ngÆ°á»i/ngÃ y duyá»‡t; build production vÃ  thá»­ board sau khi cÃ³ pháº§n cá»©ng |
| 3. Cá»©ng hÃ³a provisioning/TLS | `LocalProvisioning.h`, `WiFiManager.h`, `BackendProfileStore.h`, `NetworkManager.h`; chá»‰ nguyÃªn máº«u build | Thiáº¿t káº¿ secure initial provisioning, xoay token, flash encryption/secure boot; kiá»ƒm TLS hostname/time/timeout vÃ  profile reload; cáº§n board/CA/backend kÃ­n | KhÃ´ng lá»™ secret, offline boot, PIN boundary, Wi-Fi reconnect, TLS lá»—i tá»« chá»‘i; host + board test, build Arduino IDE |
| 4. Äá»“ng bá»™ contact/inbox | `backend/app.py` cÃ³ endpoints; firmware chá»‰ sync unread | Táº¡o HTTPS client/worker JSON bounded cho contact vÃ  inbox cursor/ACK, phÃ¢n trang/cache giá»›i háº¡n; cáº§n 3 vÃ  chÃ­nh sÃ¡ch riÃªng tÆ° | Device token báº¯t buá»™c, disabled contact loáº¡i bá», duplicate/ACK Ä‘Ãºng, lock xÃ³a ná»™i dung vÃ  ngá»«ng audio riÃªng; host/mock API/board |
| 5. Gá»­i tin qua nÃºt | `MessageComposer.h` chá»‰ draft/confirm, backend `/v1/messages` idempotency | Ná»‘i contact UI, Ä‘á»c láº¡i báº£n nhÃ¡p, xÃ¡c nháº­n ngÆ°á»i nháº­n/ná»™i dung, lÆ°u idempotency/retry bounded, theo dÃµi tráº¡ng thÃ¡i; cáº§n 4 vÃ  TTS Ä‘á»™ng cho tiáº¿p cáº­n Ä‘áº§y Ä‘á»§ | KhÃ´ng gá»­i thiáº¿u xÃ¡c nháº­n PIN, khÃ´ng gá»­i trÃ¹ng khi UNKNOWN/reboot, giá»¯ draft khi lá»—i, mock E2E PASS; board acceptance sau |
| 6. Zalo OA tháº­t | `backend/provider.py`, `worker.py`, `/webhooks/zalo` 503 | XÃ¡c minh tÃ i liá»‡u OA hiá»‡n hÃ nh, táº¡o RealZaloProvider/token refresh/webhook validation/reconciliation; cáº§n credentials vÃ  contact OA há»£p lá»‡ | Mock tests váº«n PASS; real integration chá»‰ PASS khi cÃ³ OA credentials, webhook/signature vÃ  delivery evidence; khÃ´ng tuyÃªn bá»‘ gá»­i cÃ¡ nhÃ¢n tá»± do |
| 7. AI spelling/dynamic TTS | ChÆ°a cÃ³ provider/API; static audio stage riÃªng | Backend provider abstraction, correction Ä‘á» xuáº¥t vÃ  xÃ¡c nháº­n, TTS ná»™i dung riÃªng Ä‘Ãºng dáº¥u/Ä‘uÃ´i 500 ms; cáº§n 4â€“5 vÃ  provider Ä‘Æ°á»£c phÃ©p | AI khÃ´ng tá»± sá»­a/gá»­i, timeout giá»¯ báº£n gá»‘c, TTS khÃ´ng Ä‘á»c khi LOCKED; mock/timeout test vÃ  nghe ngÆ°á»i dÃ¹ng |
| 8. Nghiá»‡m thu Ä‘á»™c láº­p | `hardware/diagnostics/`, `docs/HARDWARE_TEST_GUIDE.md`, `HARDWARE_SETUP.md` | Khi Ä‘Æ°á»£c phÃ©p flash vÃ  cÃ³ board: 9 nÃºt, 64 mask, GPIO48, SD/loa/OLED/PSRAM/NVS/Wi-Fi/nguá»“n pin/30 phÃºt; cáº§n ná»™i dung/audio phÃ¹ há»£p | BiÃªn báº£n sá»‘ Ä‘o tháº­t, lá»—i/brownout/latency/power, khÃ´ng suy tá»« compile/Wokwi |
| 9. Mic vá» sau | `hardware/diagnostics/MicrophoneDiagnostic/`; profile disabled | Chá»‰ khi cÃ³ INMP441: wake/STT/voice command, khÃ´ng áº£nh hÆ°á»Ÿng no-mic | Hardware vÃ  quyá»n riÃªng tÆ° test riÃªng, no-mic regression váº«n PASS |

## 8. CÃ¡ch tiáº¿p tá»¥c phiÃªn má»›i

Táº¡i root workspace, Ä‘á»c `AGENTS.md`, `CODEX_PROMPT_BrailleBuddy_v2.md`, file nÃ y, `docs/IMPLEMENTATION_STATUS.md`, `NEXT_STEPS.md`, `KNOWN_ISSUES.md`, `TEST_MATRIX.md`, `DECISIONS.md`; kiá»ƒm source trÆ°á»›c khi tin status. DÃ¹ng PowerShell:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_arduino.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File tools/run_host_tests.ps1
$env:UV_CACHE_DIR='.uv-cache'
uv run --project backend --extra test python -m pytest backend/tests -q --basetemp backend/.pytest-handoff -p no:cacheprovider
$env:PYTHONIOENCODING='utf-8'
python tools/validate_lessons.py
python tools/validate_gtts_stage.py
python tools/validate_audio.py --sd-root sdcard
python tools/validate_sdcard.py
docker compose -f deploy/compose.yaml config --no-env-resolution -q
```

Äá»ƒ tÃ¡i táº¡o **chá»‰ staging** khi cáº§n: `uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --alphabet-only` hoáº·c `--all`; `--select Ä‚ --resume`/`--select /audio/letters/aw.wav --resume` táº¡o chá»n lá»c. CÃ´ng cá»¥ khÃ´ng ghi active/SD. KhÃ´ng cháº¡y `tools/prepare_sdcard.py --audio-root assets/audio_work/gtts_stage` trÆ°á»›c duyá»‡t. Äá»ƒ thá»­ nguá»“n Ä‘Ã£ xÃ¡c minh cÃ³ chá»§ Ã½: `powershell -File tools/build_arduino.ps1 -ContentProfile SourceVerifiedDev`; build nÃ y khÃ´ng pháº£i cáº¥u hÃ¬nh phÃ¡t hÃ nh. Cáº­p nháº­t tráº¡ng thÃ¡i/test/next steps sau má»—i milestone.

## Checkpoint 2026-12-16 â€” 600-second runtime

The current Stability Test was captured on COM9 for 600 seconds (115200 8N1, no flow control, DTR/RTS off; no peripherals, resets or flash writes). 51,808 raw bytes, SHA-256 `DCA19DEA932B4C1B417A36AB02741A1E19D31432C538E23EB042019F69C439B3`; private evidence files: `%LOCALAPPDATA%\BrailleBuddyVN\uart-captures\20261216T153934815Z_COM9_115200.*`. Results: one POWERON boot, 599 sequential heartbeat records/uptime 1â€“599 s, heap 358,868, min heap 353,616, 9/9 PONG, COM9 present throughout, no observed reset/WDT. PASS only for this 600-second runtime; app reports PSRAM 0.

IDE chronology: Dec 15 logs contain completion/monitor events for temporary `sketch_dec15a` at COM9 19:50:24/19:52:58 ICT and COM10 20:02:02. Its retained source matches Stability Test by content (SHA `70711Fâ€¦0526B`; full hash in `FLASH_RECOVERY_ANALYSIS.md`). Dec 16 has two uploader errors and no later completion event in retained log. This supports user chronology but does not prove exact programmed binary hash. No causal attribution to bootloader.

Next: guide 10 warm RSTs and 10 USB-only cold power cycles, preserving an individual raw log for each. Do not flash anything. Stop on first failed boot and compare evidence. `production_ready=false`.
### Warm-reset capture follow-up (khÃ´ng tÃ­nh lÆ°á»£t há»£p lá»‡)

- Capture 15 giÃ¢y `20261216T155221605Z_COM9_115200.*` (1646 byte, SHA-256 `93424A07BECAFDF58A9B0185D19AC0EEFD08DC309BB584E6B3101DA4AFEDDA1A`): heartbeat tiáº¿p tá»¥c khoáº£ng 766â€“781 giÃ¢y; khÃ´ng ROM banner/boot má»›i Ä‘Æ°á»£c báº¯t trong cá»­a sá»•. KhÃ´ng tÃ­nh lÃ  warm-reset run.
- Capture 30 giÃ¢y retry `20261216T155303798Z_COM9_115200.*` (3331 byte, SHA-256 `6A5ECBC1591399D2246C01A495B3E4D2D63C2A1E79F76264E9FE2986C50CDC8B`): raw cÃ³ heartbeat 783â€“785, sau Ä‘Ã³ counter 13â€“37, rá»“i ROM `POWERON/SPI_FAST_FLASH_BOOT` táº¡i khoáº£ng 15:53:28.803Z vÃ  app khá»Ÿi Ä‘á»™ng láº¡i. VÃ¬ chuá»—i cÃ³ counter rollback trÆ°á»›c ROM banner, Ä‘Ã¢y lÃ  **AMBIGUOUS**, cÃ³ thá»ƒ lÃ  hÆ¡n má»™t reset/byte buffering hoáº·c capture boundary; khÃ´ng tÃ­nh vÃ o 10 lÆ°á»£t cÃ³ kiá»ƒm soÃ¡t.
- Capture tÃ¡ch biá»‡t káº¿ tiáº¿p `20261216T155520971Z_COM9_115200.*` (2932 byte, SHA-256 `3A816150E689D164B013F2596E2976E85C9DD59A7F19DD94397693AD5D3A690F`): chá»‰ tháº¥y Ä‘oáº¡n heartbeat Ä‘á»©t Ä‘áº§u rá»“i tÄƒng khoáº£ng 113â€“142; khÃ´ng tháº¥y ROM boot banner. KhÃ´ng cÃ³ reset nÃ o Ä‘Æ°á»£c xÃ¡c minh trong file.

Hiá»‡n cÃ³ **0/10 warm reset runs há»£p lá»‡**. KhÃ´ng suy luáº­n nÃºt RST khÃ´ng hoáº¡t Ä‘á»™ng chá»‰ tá»« cÃ¡c capture nÃ y; cÃ¡c láº§n nháº¥n do ngÆ°á»i váº­n hÃ nh bÃ¡o, nhÆ°ng sá»± kiá»‡n khÃ´ng thá»ƒ Ä‘á»“ng bá»™ cháº¯c vá»›i cá»­a sá»• raw. TrÆ°á»›c khi tiáº¿p tá»¥c, báº¯t Ä‘áº§u raw capture 30 giÃ¢y vÃ  Ä‘á»£i dÃ²ng `CAPTURE_READY`, sau Ä‘Ã³ nháº¥n-tháº£ RST Ä‘Ãºng má»™t láº§n ngay láº­p tá»©c; khÃ´ng thá»±c hiá»‡n thao tÃ¡c thá»© hai cho Ä‘áº¿n khi capture hoÃ n táº¥t. Má»—i lÆ°á»£t há»£p lá»‡ pháº£i chá»©a Ä‘Ãºng má»™t ROM banner, má»™t láº§n app startup, reset reason vÃ  heartbeat Ä‘áº§u tiÃªn. Dá»«ng náº¿u counter reset mÃ  khÃ´ng cÃ³ ROM log.
Collector refinement: `tools/capture_uart_raw.ps1` now calls `DiscardInBuffer()` after opening COM9 and starts the requested duration after emitting `CAPTURE_READY`, so queued pre-capture RX bytes are excluded. Metadata records `pre_capture_rx_buffer_discarded=true` and port-open/start timestamps. This was exercised by a new 30-second raw capture. It contained only a continuing heartbeat sequence (Count 37â€“66, uptime continuing), no ROM banner/reset evidence, SHA-256 `6BFE1080D59F154D7A0024C41252BA1C9087ED97DAEB8ECCD9D922C40882B94E`; hence the reported RST action was not observable in that capture. Warm tests remain 0/10 valid. No reset has been triggered programmatically and no flash was written.

Latest verified checkpoint: docs/COLD_BOOT_RESULTS_2026-12-17.md. It records cold boot 10/10 PASS, warm reset NOT_VERIFIED, diagnostic app-only write bounds, PSRAM runtime status, and the pending upload approval gate.

NgÆ°á»i dÃ¹ng Ä‘Ã£ phÃª duyá»‡t app-only náº¡p diagnostic. Offline preflight PASS; chip ROM chÆ°a Ä‘Æ°á»£c interrogate vÃ¬ Ä‘ang chá» thao tÃ¡c Download Mode thá»§ cÃ´ng. Sau Ä‘Ã³ kiá»ƒm tra chip/flash/security chá»‰ Ä‘á»c; chá»‰ ghi app0 náº¿u cÃ¡c Ä‘iá»u kiá»‡n Ä‘áº¡t. KhÃ´ng cÃ³ write nÃ o.

## Checkpoint má»›i nháº¥t â€” 2026-12-17, BOARD_ONLY diagnostic

NgÆ°á»i dÃ¹ng phÃª duyá»‡t app-only write. Diagnostic 1.012.288 byte, SHA-256 C8C12F2EAFCA14D8504056A66ED961ED5F449AFD8668A3A3CC22B9E3D3479B16, Ä‘Æ°á»£c ghi app0 táº¡i 0x10000; erase [0x10000,0x108000). Readback Ä‘Ãºng hash. Partition vÃ  otadata khÃ´ng Ä‘á»•i; khÃ´ng ghi bootloader, NVS hoáº·c eFuse. KhÃ´ng tá»± rollback.

BOARD_ONLY boot qua COM9: ESP32-S3 rev 2, flash 16 MiB, OPI PSRAM 8 MiB; heap free/min/largest 309.664/304.396/249.844; reset reason 1. test board ghi/Ä‘á»c 64 KiB trong 16 khá»‘i, PASS. help/status pháº£n há»“i; startup khÃ´ng tá»± cáº¥u hÃ¬nh application pins. CÃ³ warning core-dump image sai kÃ­ch thÆ°á»›c 1179011410; app váº«n hoáº¡t Ä‘á»™ng, nguyÃªn nhÃ¢n chÆ°a rÃµ.

LED GPIO15 qua 1 kÎ© PASS theo quan sÃ¡t ngÆ°á»i dÃ¹ng; stop tráº£ STOPPED led, status ACTIVE none. Log start/stop Ä‘Æ°á»£c ghi trong HARDWARE_VALIDATION_REPORT.md.

SÃ¡u nÃºt Braille PASS theo xÃ¡c nháº­n ngÆ°á»i dÃ¹ng sau khi ná»‘i GND ESP32 chung vá»›i GND nÃºt. NgÆ°á»i dÃ¹ng xÃ¡c Ä‘á»‹nh capture rá»—ng trÆ°á»›c Ä‘Ã³ lÃ  do thiáº¿u mass chung; khÃ´ng yÃªu cáº§u kiá»ƒm tra láº¡i nÃºt. Láº§n kiá»ƒm tra thÃ nh cÃ´ng chÆ°a cÃ³ raw serial log. KhÃ´ng kháº³ng Ä‘á»‹nh 64-mask sweep; tráº¡ng thÃ¡i Ä‘Ã³ NOT_TESTED. Ba nÃºt chá»©c nÄƒng, OLED, SD, I2S, WAV, Wi-Fi chÆ°a thá»­.

Stability Test soak 600 giÃ¢y vÃ  cold boot 10/10 váº«n PASS cho firmware cÅ©; warm reset NOT_VERIFIED, COM10/RST táº¡m hoÃ£n. KhÃ´ng náº¡p master firmware, khÃ´ng thay gTTS/legacy; production_ready=false.

## GPIO audit and next physical step â€” 2026-12-17

Source audit PASS: firmware/BrailleConfig.h exactly matches GPIO Revision 6: Braille 39/40/41/42/2/1; Study/Practice/Submit 6/7/8; SD 9/10/11/12; OLED 4/5; I2S WS/DIN/BCLK 16/17/18; LED15; reserved microphone14/21/47. Do not change these pins. The user has confirmed the six Braille buttons work after tying ESP32 GND directly to their common GND; do not repeat that troubleshooting.

Waiting for the three function-button wiring confirmation: NO contact GPIO6/7/8 to common ESP32 GND, no positive rail on GPIO, all released at boot, USB-only. Run test buttons and operate only Study, Practice and Submit; capture raw UART transitions. Leave the 64-mask sweep until integration. PSRAM 8 MiB/64 KiB test and LED are PASS; do not repeat.

Then proceed one peripheral at a time: OLED I2C scan; HW-125 SPI mount/read; MAX98357A tone; WAV from SD; Wi-Fi/HTTPS. Provide a wiring table before each connection. No new firmware build or flash until explicitly authorized; preserve production_ready=false.
## GPIO Revision 9 checkpoint â€” 2026-12-20

Current wiring and centralized configuration: D1â€“D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRCâ†’GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1â†’GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.


### Master app build cho partition váº­t lÃ½ default.csv â€” 2026-12-20

ÄÃ£ compile bá»• sung Master Firmware báº±ng tools/build_arduino_default.ps1 vá»›i ESP32 Core 3.3.11, FlashSize=16M, PSRAM=opi, PartitionScheme=default, FlashMode=dio, UploadSpeed=115200. Káº¿t quáº£ PASS: 1,145,915 / 1,310,720 B app partition (87,4% theo bÃ¡o cÃ¡o compiler), RAM toÃ n cá»¥c 61,428 B. App binary BrailleBuddyVN.ino.bin 1,146,064 B, SHA-256 9A165DC61392B302CE5C1634BE4741CC8529C64621383843B1C6B7756998EBE2. CÃ²n 164,656 B theo kÃ­ch thÆ°á»›c binary tá»›i giá»›i háº¡n app0. File merged 16 MiB khÃ´ng dÃ¹ng Ä‘á»ƒ náº¡p; chÆ°a cÃ³ write. ÄÃ¢y lÃ  kiá»ƒm tra fit/build, khÃ´ng pháº£i upload/hardware test. Master vá»›i default layout cÃ³ headroom tháº¥p hÆ¡n báº£n esp_sr_16; theo dÃµi náº¿u thÃªm dependency/tÃ­nh nÄƒng.


Diagnostic R9 app-only boundary for future review (not executed): app0 starts at 0x10000; image length 1,013,104 B (0xF7570); payload end exclusive 0x107570; maximum 4 KiB sector erase end exclusive 0x108000. This lies within the previously verified app0 partition, but the old upload authorization was tied to a different artifact/hash. Recheck chip, partition/OTA metadata, hash and rollback immediately before any new write and obtain explicit approval for this exact R9 artifact. Never upload the merged 16 MiB image.

## Latest checkpoint â€” 2026-12-21, COM7

COM7 CH340 hiá»‡n PnP OK, Device ID `USB\\VID_1A86&PID_55D3\\5B3E035953`; ngÆ°á»i dÃ¹ng bÃ¡o má»Ÿ á»•n Ä‘á»‹nh 60/60. Nguá»“n hiá»‡n táº¡i lÃ  USB mÃ¡y tÃ­nh; HW-131 khÃ´ng cáº¥p ESP32. Probe `help/status` á»Ÿ 115200 8N1, DTR/RTS off gá»­i thÃ nh cÃ´ng á»Ÿ host nhÆ°ng nháº­n 0 byte. Sau nháº¥n/tháº£ RST, capture 30 s cÅ©ng 0 byte vÃ  láº§n Ä‘Ã³ng cá»•ng bÃ¡o `A device attached to the system is not functioning`. ChÆ°a xÃ¡c minh firmware, reset hoáº·c Download Mode; warm reset NOT_VERIFIED. KhÃ´ng dÃ¹ng tiáº¿ng bÃ¡o Windows Ä‘á»ƒ káº¿t luáº­n.

Log probe trong `hardware/diagnostics/logs/20261221T031838858Z_COM7_help_status.{bin,txt}`. Capture rá»—ng táº¡i `%LOCALAPPDATA%\\BrailleBuddyVN\\uart-captures\\20261221T031950169Z_COM7_115200.bin`; lá»—i Close khiáº¿n collector cÅ© chÆ°a ghi Ä‘á»§ metadata. `tools/capture_uart_raw.ps1` Ä‘Ã£ Ä‘Æ°á»£c vÃ¡ báº¯t lá»—i Ä‘Ã³ng cá»•ng vÃ  tiáº¿p tá»¥c sinh artifact; parser PASS. Host regression sau vÃ¡: 10 C++ executable, 26 Python PASS. KhÃ´ng cháº¡y láº¡i firmware builds/backend do source firmware khÃ´ng Ä‘á»•i. R9.2 diagnostic váº«n lÃ  1,013,024 B, SHA `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`, chÆ°a upload. KhÃ´ng cháº¡y peripheral test; yÃªu cáº§u user phÃª duyá»‡t upload váº«n Ã¡p dá»¥ng sau fresh live preflight. Giá»¯ soak/cold boot/PSRAM PASS theo firmware cÅ©, khÃ´ng láº·p. production_ready=false.

### Latest COM7 ROM query â€” 2026-12-21

COM7 PnP remains OK (CH340 VID/PID 1A86:55D3, serial 5B3E035953). esptool 5.3.1 `chip-id/read-mac/flash-id/get-security-info`, all `--before no-reset --after no-reset` at 115200, failed before protocol exchange with Windows device-not-functioning/PermissionError 13. No chip identity, flash ID or security status was read. User reports integrated RGB white; this does not establish Download Mode. Do not continue to flash preflight until serial open succeeds and ROM communication is evidenced. No write or reset command was issued. Full captured output is in `hardware/diagnostics/logs/20261221_COM7_esptool_no_reset.txt`.

### COM7 táº§ng USB-UART â€” tiáº¿p tá»¥c 2026-12-21

Current PnP reports `USB Single Serial`, IDs 1A86:55D3, class CDC, Microsoft usbser 10.0.26100.2454, ProblemCode 0. Passive .NET SerialPort.Open fails ERROR_GEN_FAILURE even with DTR/RTS disabled; no serial app process was found, but kernel handles were not conclusively enumerated. Historical PnP event 225 references PowerShell PID 35496 blocking eject at 09:48; PID is gone. No esptool retries after the open failure. Next: isolate bare board/cable/direct port/other PC, open-close only, then ROM read-only when stable. Native USB is only a candidate if current VID 303A enumeration and serial open are proven. Full evidence in `hardware/diagnostics/logs/20261221_COM7_usb_uart_host_diagnostics.txt`. Flash/bootloader/partition/NVS/eFuse unchanged; R9.2 artifacts and prior pass results preserved.

## Latest checkpoint â€” R9.2 preflight complete, write pending approval (2026-12-21)

User confirmed BOOT+RST and supplied ROM banner `boot:0x0 (DOWNLOAD(USB/UART0))`. COM7 PnP OK, VID/PID 1A86:55D3. esptool 5.3.1 `--before no-reset --after no-reset`, 115200: chip-id, read-mac, flash-id, security all PASS; ESP32-S3 QFN56 rev0.2, 8 MiB embedded PSRAM, flash 16 MiB ID 0x68/0x4018, Secure Boot/Encryption off. No reset.

Live bootloader, partition table, and OTA reads match protected verified backup. Partition binary exact compiled default.csv. OTA seq=1 valid selects app0. Bootloader is valid DIO/80MHz IDF5.5.5; diagnostic artifact image-info valid DIO/80MHz/16MB/IDF5.5.5. Artifact size/hash rechecked: 1,013,024 B / `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`. Proposed payload range `[0x10000,0x107520)`, sector envelope `[0x10000,0x108000)`, within app0 `[0x10000,0x150000)`. Rollback source is verified private 16 MiB backup, app0-only. No writes performed; wait for explicit approval before running command. Full evidence: `hardware/diagnostics/logs/20261221_COM7_R92_live_preflight.txt`.

## Latest checkpoint â€” app-only written and verified, waiting for manual boot (2026-12-21)

Exact approved R9.2 artifact (1,013,024 B, SHA `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`) was written at 0x10000 only. Esptool observed erase envelope [0x10000,0x108000); internal hash and independent verify-flash both PASS. before/after no-reset used and esptool remained in ROM Download Mode. No other flash regions changed. Next operator action: press/release RST once, do not hold BOOT. Then collect UART boot log and verify R9.2 BOARD_ONLY, chip/flash/PSRAM/system state before peripherals. Full evidence `hardware/diagnostics/logs/20261221_COM7_R92_app_only_write_verify.txt`. production_ready=false.

Post-write passive 60 s capture on COM7 returned 0 bytes; no operator RST confirmation during its active interval. Runtime boot remains NOT VERIFIED. To resume, start a fresh capture and have operator press/release RST once during the READY window; no BOOT hold. Do not start peripheral tests until UART confirms BOARD_ONLY.

## Latest runtime checkpoint â€” BOARD_ONLY R9.2 confirmed (2026-12-21)

R9.2 app-only write/readback already PASS. After the subsequent RST capture returned 0 bytes, cold boot collector was used. USB disconnect/reconnect 21.8 s; auto reopened COM7. Raw boot log confirms ROM `SPI_FAST_FLASH_BOOT`, R9.2 banner, `STATE BOARD_ONLY`, startup pins left unconfigured, and `help/status` responses. Flash runtime 16 MiB; OPI PSRAM found 8 MiB, free 8,384,788 B; heap free/min/largest internal 309,900/304,632/249,844 B; reset reason 1 (power-on). No unexpected reset in ~15 s capture. Single boot only, no long soak. No external peripheral initialized. Raw evidence `hardware/diagnostics/logs/20261221_COM7_R92_cold_boot.bin`, SHA `32647462638BC985AF4429B05C0F01C9B9F93E53ED967DC08BAFC0F770AE342C`, plus .events.csv/.json. Next: begin one peripheral group at a time, first LED GPIO7 only after user confirms it is wired there; USB-only power and power off before wiring changes. Do not repeat PSRAM stress unless anomaly; do not run full soak again. `production_ready=false`.

## Session handoff â€” IntegrationDiagnostics R9.3 (2026-12-21)

R9.3 source: hardware/diagnostics/IntegrationDiagnosticsR93/IntegrationDiagnosticsR93.ino; build script tools/build_integration_diagnostics.ps1. Uses centralized GPIO R9.2: dots 39/40/41/42/2/1; function buttons 15/16/17; I2S 18/8/6. User confirmed actual Study/Practice/Submit wires are 47/48/45, so buttons are blocked pending power-off rewiring/approved pin revision. GPIO45 is strap; GPIO48 onboard RGB varies by carrier.

Build PASS (Core 3.3.11, default.csv, DIO/80 MHz, OPI), app 349,968 B, hash ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF, global RAM 22,852 B. Host suite 10 C++ + 30 Python PASS; audio/lesson inventories PASS; collector PowerShell parser PASS. Artifact not flashed. Candidate app-only image at 0x10000 through 0x65710, sector envelope [0x10000,0x66000), within app0 ending 0x150000; fresh live preflight and new approval required. Full report docs/BUTTON_I2S_INTEGRATION_REPORT.md. Do not reproduce thermal event.

## Latest R9.3 preflight â€” 2026-12-21

User chose to move Study/Practice/Submit wires to centralized GPIO15/16/17, but physical rewiring completion is not yet confirmed. Current Windows enumeration shows COM3â€“COM6 Bluetooth only; ESP32/CH340 COM7 absent. No live read or flash performed. Offline preflight PASS: reused existing R9.3 artifact unchanged, 349,968 B, SHA ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF; image-info DIO/80MHz/16MB valid; compiled default.csv partition 3072 B exactly matches stored board snapshot. Candidate write [0x10000,0x65710), erase envelope [0x10000,0x66000), within app0 [0x10000,0x150000) and disjoint from NVS/OTA. OTA snapshot is historical only. See hardware/diagnostics/logs/20261221_R93_offline_preflight.txt and docs/BUTTON_I2S_INTEGRATION_REPORT.md.

Next: keep HW-131 off; power off fully, keep peripherals isolated for live preflight/flash due prior thermal event, connect USB-UART and report the actual ESP32 COM. Enter ROM Download Mode manually only after bare-board safe setup; run esptool read-only with no-reset. Then present exact app-only write for explicit approval. Do not recompile unless source changes. After approved write/readback, reset and run R9.3 physical Aâ€“E tests only after button wiring and power are confirmed.

## USB enumeration isolation checkpoint â€” 2026-12-21

Current passive host snapshot (14:37:13 UTC): COM3â€“COM6 Bluetooth only; no CH340/Espressif device present. No serial open, reset, flash, or build. Wiring configuration at capture time was not confirmed, so no configuration-caused USB loss has been identified. Board-only baseline, breadboard GND, six buttons, three function buttons, and MAX98357A stages are all NOT RUN. Ask operator to power down, isolate all peripherals and HW-131 positive rail, then establish board-only USB-UART enumeration before adding one stage at a time. Do not proceed to live preflight until COM is present and stable. Evidence: `hardware/diagnostics/logs/20261221_USB_isolation_enumeration.txt`.

## COM7 preflight attempt â€” 2026-12-21

COM7 later appeared and matched CH340 VID/PID 1A86:55D3, PnP OK. One SerialPort.Open at 115200 8N1 with DTR/RTS false returned. `help`/`status` were attempted, but `Close()` threw IOException â€œA device attached to the system is not functioningâ€; because collection buffer was not persisted, response is NOT VERIFIED. A passive snapshot afterward still showed COM7 PnP OK. Stopped before ROM/download-mode/esptool checks. R9.3 hash/size rechecked PASS (349,968 B, `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`). No write/build/reset. See `hardware/diagnostics/logs/20261221_COM7_R92_preflight_attempt.txt`. Next: with all power disconnected, isolate peripheral wiring/HW-131 positive rail and re-establish board-only COM, then verify status; only proceed to download mode after stable serial and physical safety check.

Latest action: operator confirmed bare board, USB-only, no abnormal heat. COM7 PnP OK/ProblemCode 0; Microsoft signed usbser 10.0.26100.2454. One 115200/DTR-off/RTS-off SerialPort.Open failed immediately with â€œA device attached to the system is not functioningâ€; no bytes or help/status. Earlier Close failure also exists. No reset or esptool. No likely terminal process found; exhaustive handle tool unavailable. Preserve R9.3; no build/write. Next ask for one-variable cable/USB-port isolation, starting with known data-capable cable in same host port. Do not retry serial/esptool until user reports the swap and COM remains present.
## R9.3 live preflight â€” COM10 â€” 2026-12-21

User confirmed board bare, USB-only, peripherals isolated. COM10 PnP OK, Espressif VID 303A/PID 1001, ProblemCode 0. esptool 5.3.1 no-reset queries succeeded at 115200. ESP32-S3 QFN56 rev 0.2; 16 MiB flash; Secure Boot/Flash Encryption disabled. Live partition table matches compiled default.csv and prior board snapshot. OTA entry seq=1 has valid CRC and selects app0; other OTA entry uninitialized. Existing app0 header reports DIO/16 MB/80 MHz. R9.3 artifact rechecked 349,968 B, SHA-256 `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`; image-info valid. Candidate payload `[0x10000,0x65710)`, sector envelope `[0x10000,0x66000)`, within app0 `[0x10000,0x150000)`. Readback evidence files are under `hardware/diagnostics/logs/20261221_COM10_*`.

No writes, resets, build, regression, NVS access or peripheral enable occurred. R9.3 write awaits exact approval. After approval, write only app0 via COM10, independently verify `[0x10000,0x65710)`, then ask user to release/reset from ROM and capture BOARD_ONLY. Do not assume automatic rollback; app0 currently selected and overwritten, app1 and persistent partitions remain untouched. Physical buttons/I2S test only after R9.3 boots and wiring is reconnected with all power off.
## R9.3 app-only write checkpoint â€” 2026-12-21

User explicitly approved the exact R9.3 app-only write. It completed via COM10 at 0x10000; esptool reported erase envelope [0x10000,0x66000), wrote 349,968 B and `Hash of data verified`. A separate `verify-flash` invocation reported `Verification successful (digest matched)` (PASS). An additional `read-flash` attempt failed with `No more data to read from the serial port`; no complete payload file/hash, so do not claim independent raw readback. COM10 remained PnP OK. No reset/rollback yet; board remains in ROM/stub. User was asked to press RST once (not BOOT) so we can capture BOARD_ONLY. Keep peripherals isolated until this boot is confirmed. Do not rerun build/regression or cold/soak tests. Summary: `hardware/diagnostics/logs/20261221_COM10_R93_write_verify_summary.md`.
## R9.3 application console routing

Inspected `.arduino-build-integration-r93/compile_commands.json` and Arduino ESP32 Core 3.3.11 `HardwareSerial.h`: build defines `ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=0`; Core maps `Serial` to `Serial0`/UART0 when CDC-on-boot is zero. Therefore the native USB COM10 ROM/download endpoint is not expected to carry R9.3 application `Serial` output. Do not treat an empty COM10 application capture as boot failure. To verify banner/BOARD_ONLY, collect UART0 through the boardâ€™s USB-UART connector. With peripherals still isolated and one supply only, switch cable while power is disconnected; then identify the actual COM and test it once. CAPTURE_READY/RST is deferred until the UART0 collector can open the port.
## R9.3-USB artifact checkpoint â€” 2026-12-22

User selected Native USB as development/test console and requested a separate transport build. New sketch `hardware/diagnostics/IntegrationDiagnosticsR93USB/IntegrationDiagnosticsR93USB.ino` is functionally identical to UART R9.3 except the startup banner suffix. New build script `tools/build_integration_diagnostics_usb.ps1`; exact FQBN: `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200,USBMode=hwcdc,CDCOnBoot=cdc`. Defines verified as USB_MODE=1 and CDC_ON_BOOT=1; Core 3.3.11 maps Serial to HWCDCSerial. No Serial wait loop. BOARD_ONLY remains, no peripheral auto-init.

USB binary is `hardware/diagnostics/artifacts/IntegrationDiagnosticsR93_USB.bin`, 366,272 B, SHA-256 `9B364F682AF87E0213FFDB5404342CF2A25E50FAA355DADE8B765A3827D1EF7C`; DIO/80MHz/16MB, OPI and default partition byte-match PASS. Payload `[0x10000,0x696C0)`, sector envelope `[0x10000,0x6A000)`, within app0. Original UART artifact saved `hardware/diagnostics/artifacts/IntegrationDiagnosticsR93_UART0.bin`, 349,968 B, hash ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF. Host suite: 10 C++ + 32 Python PASS. Current COM10 is Native USB VID 303A:1001 PnP OK; fresh no-reset chip-id succeeded and stayed ROM. Prior live partition/security/OTA read remains applicable; no persistent data changed since.

Do not flash until explicit approval for the new USB hash/offset. After approval, write only this bin at 0x10000 and verify-flash; no bootloader/partition/NVS/OTA/eFuse. Then run USB CDC collector; if COM re-enumerates, discover actual port. Verify banner `R9.3-USB`, GPIO_REV=9.2, BOARD_ONLY/status/help/pins/health, then request physical permission to reconnect 9 buttons/I2S after power-off and safety check. No USB app runtime or peripheral test yet.
## R9.3-USB preflight continuation â€” 2026-12-22

COM10 remains Native USB VID 303A:1001, PnP OK/0. Fresh no-reset chip-id PASS. `flash-id --no-stub` once returned ROM Bad data length during SPI configuration; a single bounded default-stub flash-id succeeded and detected 16 MiB. Fresh security info says Secure Boot/Flash Encryption disabled. Prior live partition/OTA snapshots remain applicable because only app0 was touched after they were captured; seq 1 selects app0. The exact R9.3-USB artifact is 366,272 B SHA-256 `9B364F682AF87E0213FFDB5404342CF2A25E50FAA355DADE8B765A3827D1EF7C`, payload ends 0x696C0, erase envelope ends 0x6A000. No R9.3-USB write. Wait for explicit approval. Current device is in ROM/stub because no-reset used. Full live record `hardware/diagnostics/logs/20261222_R93_USB_live_preflight.txt`.
R9.2 verified app artifact is preserved at `hardware/diagnostics/artifacts/HardwareDiagnostics_R92.bin`, 1,013,024 B, SHA-256 `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`. R9.3 UART0 artifact also remains separately preserved; do not overwrite either backup.
Fresh partition/OTA readbacks were completed on COM10 after the R9.3-USB build; byte match and app0 selection are reconfirmed. See hardware/diagnostics/logs/20261222_R93_USB_live_preflight.txt.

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


## Latest checkpoint ? MAX98357A no-audio follow-up (2026-12-22)

R9.3-USB remains installed; no build or flash occurred. Current user wiring is MAX VIN directly to ESP32 5V, common GND, DIN/BCLK/LRC 18/8/6, speaker SPK+/SPK?, SD and GAIN unwired, HW-131 off, Native USB COM10. User confirmed no abnormal heat before test. COM10 PnP OK, `303A:1001`; status/health and confirmed I2S initialization work. Both low-level tones 440/880 Hz, 500 ms at PCM amplitude 900 completed, but user heard neither. I2S errors 0, no observed reset or COM loss. Peak telemetry 26.6 ?C trend-only; actual voltage/current/calibrated temperature NOT_VERIFIED. I2S disabled; final state BOARD_ONLY.

Raw evidence: `hardware/diagnostics/logs/20261222T091651144Z_r93usb_i2s_quick.bin` 3,412 B SHA-256 `42D45151E5628E6AAE0DEF335DB82E242D3A800A88BA479BC6783701C77992EB`; sidecars same stem. Cleanup: `20261222T091740047Z_r93usb_i2s_monitor_stop.txt`, SHA-256 `D94EB5EA828FDF94BA0B25CA484BAA3EE85280A452A0F3B232544CB56E9E20DE`.

Channel selection is lower-priority: R9.3 and legacy AudioPlayer/SD_WAV tests use mono + `I2S_STD_SLOT_BOTH`, duplicating source into both wire slots. Datasheet says SD_MODE low = shutdown. Breakout SD pin is unwired and board pull network/model is unknown, so shutdown is plausible, NOT confirmed. Do not tie SD to 5V or change wiring pending module identification. Next: identify breakout with clear front/back photo or exact module link/part marking; if safe, get meter reading at module VIN/GND while powered without changing connections. Then decide the next single-variable diagnostic. Keep integrated audio NOT_ACCEPTED and `production_ready=false`.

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

## Hành động đang chờ — R9.4 app-only

Preflight live đã PASS qua COM10, esptool 5.3.1 no-reset. Chưa có byte nào được ghi. Artifact/hash/bounds đã đối chiếu. Cần người dùng phê duyệt riêng lệnh `write-flash` chính xác trong `docs/OLED_INTEGRATION_REPORT.md`; sau phê duyệt mới ghi app0 rồi verify-flash. Nếu ghi hoặc verify lỗi, dừng, lưu log và không tự rollback.

## Trạng thái phê duyệt hiện tại

Live preflight R9.4 đã PASS và chỉ đọc. Chưa có write-flash. Chờ phê duyệt app-only chính xác; lệnh, artifact, hash và vùng sector được ghi trong `docs/OLED_INTEGRATION_REPORT.md`. Tiếp tục theo thứ tự write (chỉ sau phê duyệt) → verify-flash độc lập → yêu cầu RST/capture Native USB → OLED scan và kiểm thử OLED+nút. Không thử MAX98357A trong giai đoạn này.
## R9.4 sau nạp — 2026-12-22

Đã được người dùng phê duyệt app-only. COM10/esptool 5.3.1 write PASS và independent verify-flash PASS; artifact/hash/bounds đúng preflight. Lần capture ngay sau RST bị USB stream đóng khi tái enumerate; collector mở lại COM10 và xác minh banner R9.4-USB, GPIO_REV=9.2, BOARD_ONLY, help/status/pins/health. Log runtime `hardware/diagnostics/logs/20261222T111717177Z_r94_runtime.bin`.

Lệnh `scan i2c` chạy; scan hoàn tất nhưng status cho `i2c_scanned=YES`, `oled_address=0x00`, `i2c_errors=224`, `init_errors=0`; OLED chưa được khởi tạo và nút vẫn OFF. Dừng tại đây. Bước cần thiết tiếp theo: người dùng tắt mọi nguồn, kiểm tra dây OLED VDD=3V3, GND chung, SDA=GPIO4, SCL=GPIO5 và các rail; không yêu cầu đổi GPIO. Sau khi wiring được xác nhận an toàn mới cân nhắc một lần scan I2C đầy đủ và controller selection theo marking. Không chạy OLED live/5-minute, không tích hợp microSD, I2S, Wi-Fi hoặc mic. `production_ready=false`.
## OLED R9.4 — checkpoint sau nối GND chung

Người dùng báo OLED lấy 3V3 từ HW-131, GND chung với ESP32, SDA4/SCL5, ESP32 USB-only; hai rail 3V3 không nối với nhau, I2S cách ly. COM10 hoạt động; help/status/pins/health PASS. Scan I2C 100 kHz: 0 device, 0x3C/0x3D NO. Health `i2c_errors=112` sau một sweep; logic firmware đếm lỗi Wire khác address NACK code 2, nhưng không ghi mã cụ thể, nên timeout-vs-other-bus error chưa phân loại chính xác. Không bật OLED hoặc nút; không có display result. Logs `20261222T114835140Z_r94_runtime.bin`, `20261222T114846997Z_r94_runtime.bin`, `20261222T114911485Z_r94_runtime.bin`. Next action: người dùng tắt mọi nguồn rồi kiểm tra nhãn module, 3V3 tại VDD/GND, continuity SDA4/SCL5/GND và tránh nối hai rail dương; sau khi xác nhận mới cân nhắc một scan. Không đổi GPIO, build/flash, hoặc chạy OLED stability. `production_ready=false`.

## Checkpoint mới nhất — OLED I2C timeout, chờ bài phân lập A — 2026-12-22

Đã xác định từ source và log: 112 lỗi = 112/112 địa chỉ trả Wire mã 5 (TIMEOUT), không phải NACK. Bus hoặc phía ESP32 lỗi về điện; nguyên nhân gốc NOT_VERIFIED. Chi tiết, giả thuyết và bảng quyết định ở cuối `docs/OLED_INTEGRATION_REPORT.md`. Sửa `tools/capture_native_usb_r94_status.ps1` (timeline + tham số), đã thử với status/health trên COM10. Không build, không flash, không scan thêm. Kế tiếp: người dùng tháo bốn dây OLED khi mất nguồn (bài A), rồi scan một lần; sau đó bài B. `production_ready=false`.

## Checkpoint mới nhất — OLED ACK 0x3C — 2026-12-22

Thay thế checkpoint chờ bài A. Sau khi người dùng sửa dây và cấp OLED từ ESP32: 0x3C ACK, 0 lỗi. Driver SSD1306 thử đang chạy `oled test`; chờ người dùng xác nhận hình ảnh và chân nguồn 3V3/5V. Kế tiếp: chín nút + `oled live`, 5 phút ổn định, recovery. Không build/flash. `production_ready=false`.
## Checkpoint mới nhất — OLED lỗi khi cấp từ HW-131 — 2026-12-22

OLED cấp từ ESP32: 0x3C ACK, hiển thị PASS_USER_CONFIRMED (SSD1306). Cấp từ HW-131 + GND chung: TIMEOUT 112/112. Chờ bài D (chỉ đổi VIN sang 3V3 ESP32, giữ rail GND), xem cuối `docs/OLED_INTEGRATION_REPORT.md`. Chưa chạy: chín nút + OLED, 5 phút, recovery. Không build/flash. `production_ready=false`.

## Checkpoint mới nhất — OLED chạy với HW-131, recovery PASS — 2026-12-22

OLED VDD từ HW-131 3V3, GND chung, SDA4/SCL5: 0x3C ACK, SSD1306. FAIL trước đó do HW-131 chưa bật. Recovery ba chu kỳ PASS. Còn lại của milestone OLED: chín nút + `oled live` và 5 phút ổn định. Không build/flash. `production_ready=false`.

## Checkpoint mới nhất — nút + OLED PASS chức năng, R9.5 đã build — 2026-12-22

Chín nút + OLED PASS chức năng; 5 phút ổn định INCOMPLETE (157,8 s, sau đó mất USB, chưa rõ lý do). Cần hỏi người dùng có rút USB không rồi chạy lại. R9.5-USB (microSD chỉ đọc) đã build, chưa flash: chi tiết cuối `docs/PERIPHERAL_INTEGRATION_REPORT.md`. Chờ nhận dạng HW-125 trước khi nối. `production_ready=false`.

## Checkpoint mới nhất — thẻ SD PASS trên máy tính — 2026-12-22

Thẻ FAT32 khớp gói `sdcard_gtts_dev`; adapter là Catalex v1.0, cần VCC 5 V. ESP32 không có trong Windows. Người dùng chưa trả lời việc mất USB lúc 19:53:28 có phải do rút dây không. Kế tiếp: Download Mode, live preflight R9.5 chỉ đọc, xin phê duyệt app-only. Chưa nối SD. `production_ready=false`.

## Checkpoint mới nhất — chờ duyệt flash R9.5 — 2026-12-22

Live preflight R9.5 PASS, chưa ghi. Lệnh ở cuối `docs/PERIPHERAL_INTEGRATION_REPORT.md`. Sau khi duyệt: write, verify-flash, boot, chạy lại 5 phút nút + OLED, rồi mới nối SD. `production_ready=false`.

## Checkpoint mới nhất — R9.5 đang chạy trên board — 2026-12-22

R9.5 write/verify/boot PASS. Kế tiếp: người dùng bật HW-131 (3V3 cho OLED), chạy lại 5 phút chín nút + OLED bằng R9.5; đạt rồi mới nối HW-125 (VCC 5 V, chân 9/10/11/12). `production_ready=false`.

## Checkpoint mới nhất — milestone OLED hoàn tất, chuyển sang microSD — 2026-12-22

Chín nút + OLED 5 phút PASS trên R9.5. Kế tiếp: người dùng nối HW-125 khi mất nguồn (CS9/SCK10/MOSI11/MISO12, VCC từ chân 5V của HW-131, GND chung), rồi `enable sd`, `confirm sd`, `sd info`, `sd verify` cùng OLED + nút. `production_ready=false`.

## Checkpoint mới nhất — microSD PASS — 2026-12-22

R9.5: mount, 88/88 file SHA-256 và recovery PASS cùng OLED. Còn lại của Phase B: nhấn nút trong lúc `sd verify`. Sau đó Phase C (loa): cần ảnh breakout MAX98357A để xác định chân SD_MODE, xem `docs/KNOWN_ISSUES.md`. `production_ready=false`.

## Checkpoint mới nhất — Phase B xong, chờ nhận dạng MAX98357A — 2026-12-22

Nút + OLED + microSD đồng thời PASS trên R9.5. Kế tiếp Phase C: xem ảnh breakout MAX98357A (SD_MODE, GAIN) trước khi nối; R9.5 không có I2S nên cần diagnostic mới, preflight và phê duyệt riêng. `production_ready=false`.

## Checkpoint mới nhất — R9.6 đã build, chờ duyệt flash và nối MAX98357A — 2026-12-22

Chi tiết cuối `docs/BUTTON_I2S_INTEGRATION_REPORT.md`. Sau khi duyệt: flash app-only, verify; nối MAX98357A khi mất nguồn; thử tone tăng dần rồi WAV. `production_ready=false`.

## Checkpoint mới nhất — R9.6 đã được duyệt nhưng chưa ghi được — 2026-12-22

Người dùng đã duyệt flash R9.6 app-only. COM10 không mở được, board vẫn giữ R9.5. Kế tiếp: đưa về ESP32 chỉ có USB, xác nhận mở được COM10, rồi ghi đúng artifact đã duyệt. Xem cuối `docs/KNOWN_ISSUES.md`. `production_ready=false`.

## Checkpoint mới nhất — R9.6 đang chạy, board trần — 2026-12-22

R9.6 write/verify/boot PASS. Kế tiếp: nối riêng MAX98357A + loa, kiểm USB, thử tone; sau đó thêm lại OLED/nút và HW-125 từng nhóm. `production_ready=false`.

## Checkpoint mới nhất — loa đã kêu, còn rè — 2026-12-22

Tone PASS_USER_CONFIRMED trên R9.6; tiếng hơi rè chưa rõ nguyên nhân. Kế tiếp: siết dây loa, nối HW-125, so tone theo tần số/mức và phát WAV; rồi thêm OLED/nút. `production_ready=false`.

## Checkpoint mới nhất — WAV từ SD phát được, chờ thay loa — 2026-12-22

Phần mềm âm thanh + SD PASS; âm nghe được, hơi rè; người dùng sẽ thay loa. Không chặn bước sau. Kế tiếp: nối lại OLED và chín nút, chạy đồng thời tất cả trên R9.6. Lưu ý: hai lần nối dây gần nhất board vẫn có điện USB; luôn nhắc rút USB. `production_ready=false`.

## Checkpoint mới nhất — tích hợp ngoại vi R9.6 PASS theo log — 2026-12-22

Tất cả ngoại vi chạy đồng thời 5 phút không lỗi. Chờ người dùng xác nhận nhiệt và điện trở LED. Kế tiếp: Phase D Master Firmware (build, rà mapping/non-blocking, preflight, duyệt flash). Còn: LED GPIO7, WiFi, 27 mask, rút/lắp thẻ, nguồn độc lập, lỗi USB lúc cấp điện, loa mới. `production_ready=false`.

## Checkpoint mới nhất — Master Firmware đã build, CHƯA nạp — 2026-12-22

- Nhiệt ngoài trong bài tổng hợp 5 phút: PASS_USER_CONFIRMED (không linh kiện nào ấm). Điện trở LED và tiếng bị ngắt khi bấm nút: người dùng chưa trả lời.
- Sửa Master: OLED cấp điện muộn/mất nguồn được dò lại mỗi 5 s; thẻ SD có muộn thì nạp lại catalog và phát lời mời PIN, không báo lỗi vĩnh viễn; ô PIN không hợp lệ có tiếng báo; LED drive cap 0; log chẩn đoán không chứa PIN; âm lượng bản thử 50%.
- Bản thử `BrailleBuddyVN_Master_USB_SourceVerifiedDev.bin` (`tools/build_master_usb.ps1`), 1143280 byte, SHA-256 `4394705F03A8681B44F96D6E64C9B79C63D703CC90EC8F889FE28828D6E400A8`, payload `[0x10000,0x1271f0)`, erase `[0x10000,0x128000)`. Nội dung SOURCE_VERIFIED, không phải bản phát hành.
- Host tests: 10 C++ và 51 Python PASS. Live preflight chỉ đọc PASS, app0 khớp R9.6: log `20261222T161849Z_master_live_preflight.txt`. Chờ phê duyệt nạp. Khi chạy, Master tự ghi NVS (PIN, tiến độ, Wi-Fi).
- Runtime Master trên board: NOT_RUN. `production_ready=false`.

## Checkpoint mới nhất — Master Firmware đã nạp và boot — 2026-12-22

Người dùng duyệt nạp và báo LED GPIO7 có điện trở nối tiếp. Write/verify-flash PASS (digest matched), log `20261222T162801Z_master_write_verify.txt`. Boot PASS: OLED, SD, catalog OK, không lỗi, PSRAM 8 MiB, chưa có PIN; heap không giảm giữa 10 s và 30 s; log `20261222T162801Z_master_boot.txt`. App0 hiện là Master SHA-256 `4394705F...E400A8` (thay R9.6). LED sáng thật, PIN, Study, Practice, Message, Wi-Fi: NOT_RUN. `production_ready=false`.

## Checkpoint mới nhất — PIN chạy trên board, bản sửa Study/Practice chờ nạp — 2026-12-23

- Đặt PIN và vào HOME: PASS (người dùng + log `20261222T172417Z_master_pin_study.txt`), không reset. PBKDF2 mất 6818 ms và chặn vòng lặp khoảng 6,9 s: cần cải thiện.
- Người dùng vào thẳng PRACTICE khi chưa học chữ nào: Submit bị bỏ qua im lặng, Study ngắn không chuyển mode. Log không có lần vào STUDY nào, nên Study vẫn NOT_RUN.
- Đã sửa (chưa nạp): Practice + Study ngắn -> chọn bài; Submit luôn có phản hồi âm thanh; trả lời sớm thì đọc lại chữ ngay; giữ Dot khi xác nhận bài vẫn được.
- Bản mới 1143328 byte, SHA-256 `0CB3ECE26386510832D265CC11FD4BA909D997600AFB33D0504F63D464D0E236`, erase `[0x10000,0x128000)`. Host tests 10 C++ và 52 Python PASS. Bản đang chạy giữ tại `BrailleBuddyVN_Master_USB_SourceVerifiedDev_4394705F.bin`.
- Chưa có chức năng đổi PIN. `production_ready=false`.

## Checkpoint mới nhất — đã nạp Master sửa Study/Practice, âm lượng 35% — 2026-12-23

Người dùng duyệt nạp và yêu cầu giảm âm lượng (50% -> 35%). 1143344 byte, SHA-256 `095A8DA9171374A7DBD4208BBE16FCD7576EECCBA65CBE47E377F9232AF7D871`, erase `[0x10000,0x128000)`. Preflight, write, verify-flash PASS: `20261222T210146Z_master_write_verify.txt`. Host tests 10 C++ và 52 Python PASS. Study/Practice trên board: đang thử. `production_ready=false`.

## Checkpoint mới nhất — lời báo chuyển chế độ (gTTS), chờ chép thẻ và nạp — 2026-12-23

- Người dùng yêu cầu thêm âm thanh chuyển chế độ bằng gTTS. `tools/build_mode_prompts.py` + `assets/mode_prompts.json` tạo `sdcard_gtts_dev_v2/`: 11 WAV mới, 99 mục, manifest 14505/16384 byte, 0 lỗi; 73 WAV cũ không đổi. `sdcard_gtts_dev/` giữ nguyên. Âm mới HUMAN_REVIEW_PENDING; `pin_checking.wav` chưa được firmware dùng.
- Master: báo Settings, tự khóa (trước đây đọc nhầm "chờ một phút"), đã mở khóa, đánh thức, số bài khi chọn bài, Practice khi chưa học chữ nào.
- Bản build 1143824 byte, SHA-256 `9D65EC2BBCDD919E9BDCA9B75436910466DAA526A84279A031759FDCD51E6802`; CHƯA nạp. Thứ tự: chép thẻ trước, nạp sau (bản mới với thẻ cũ sẽ báo ERROR vì thiếu WAV).
- Log bản đang chạy `20261222T210216Z_master_study_test.txt`: đăng nhập bằng PIN cũ, HOME, STUDY, về HOME, tự khóa, không reset, không lỗi. Đáp án/Progress chờ người dùng xác nhận.
- `production_ready=false`.

## Checkpoint mới nhất — thẻ SD đã có gói v2, CHƯA nạp Master mới — 2026-12-23

Người dùng yêu cầu chép âm mới qua đầu đọc USB (ổ G) và xác nhận âm lượng 35% vừa đủ. Thẻ khớp gói cũ trước khi chép; đã thêm 11 WAV, ghi đè `config/audio_manifest.json` và `manifest.json`; đối chiếu SHA-256 toàn gói trên PC khớp, validator 0 lỗi. Không format/xóa. Tiếp theo: lắp thẻ, phê duyệt nạp Master `9D65EC2B...`, kiểm tra Progress còn 5 sau mất điện, Practice và các câu chuyển chế độ. `production_ready=false`.

## Checkpoint mới nhất — đổi PIN và quên PIN: đã build, CHƯA nạp — 2026-12-23

- Đổi PIN: HOME, giữ Submit 2 s vào Settings, giữ Study 2 s, nhập mã cũ rồi mã mới hai lần; giữ Practice để hủy. Mã cũ chỉ bị thay khi lần ghi cuối thành công; sai mã cũ dùng chung giới hạn 5 lần.
- Quên PIN: ở LOGIN/LOCKED giữ Study+Practice+Submit 10 s, nghe cảnh báo, thả, giữ lại 3 s để xác nhận trong 60 s. Xóa Wi-Fi, backend, nháp rồi mới xóa PIN; giữ tiến độ; máy khởi động lại.
- Giới hạn: flash chưa mã hóa, dữ liệu NVS đã xóa có thể còn dấu vết vật lý cho đến khi trang được dọn. Đường xóa Wi-Fi/backend chỉ được build, chưa chạy với hồ sơ thật.
- Kiểm thử: 11 C++ (thêm `pin_management_test.cpp`, chạy AuthenticationManager thật với stub trong `tests/stubs/`) và 54 Python PASS.
- Bản mới 1145696 byte, SHA-256 `51882BC553BB0BA386A797885A83DD0A736B925F489BB582617C5E9B2DD088E2`, erase `[0x10000,0x128000)`; thay bản `9D65EC2B...` chưa từng nạp.
- Gói thẻ `sdcard_gtts_dev_v3/` 0 lỗi, CHƯA chép; thẻ đang chứa v2 và nằm trong HW-125. Chép thẻ trước, nạp sau.
- OLED mất điện rồi tự phục hồi trên board: PASS (log `20261222T212019Z_master_status.txt`).
- `production_ready=false`.

## Checkpoint mới nhất — thẻ SD đã có gói v3, CHƯA nạp Master — 2026-12-23

Theo yêu cầu người dùng, đã chép 9 file (6 WAV mới, thay `settings.wav`, 2 manifest) vào thẻ; thẻ khớp v2 trước khi chép, khớp SHA-256 toàn gói v3 sau khi chép, validator 0 lỗi. Tiếp theo: lắp thẻ khi đã ngắt hai nguồn, phê duyệt nạp `51882BC5...`, rồi thử Progress sau mất điện, câu chuyển chế độ, Practice, đổi PIN, quên PIN. `production_ready=false`.

## Checkpoint mới nhất — đã nạp Master có đổi PIN/quên PIN — 2026-12-23

Người dùng duyệt nạp. App0 hiện là `51882BC553BB0BA386A797885A83DD0A736B925F489BB582617C5E9B2DD088E2`. Preflight, write, verify-flash PASS: `20261222T213104Z_master_write_verify.txt`; boot PASS với OLED, SD (gói v3), catalog OK, PIN cũ còn: `20261222T213104Z_master_boot.txt`. Quay lại: `..._095A8DA9.bin`. Đang thử: Progress, câu chuyển chế độ, Practice, đổi PIN, quên PIN. `production_ready=false`.

## Checkpoint mới nhất — tính năng Master trên board — 2026-12-23

PASS_USER_CONFIRMED: Progress 5 sau tắt nguồn/nạp, đổi PIN (loa báo đã đổi), chuyển chế độ, LED sáng. Chưa xác nhận: đăng nhập bằng mã mới sau tự khóa, quên PIN, đúng/sai trong Practice. Đường dữ liệu USB mất trong lúc chạy, xem KNOWN_ISSUES. Tiếp theo: nối lại USB bằng cáp/cổng khác, đăng nhập mã mới, thử quên PIN; bản kế tiếp gồm TX timeout 0 và âm thanh Practice không lộ đáp án. `production_ready=false`.

## Checkpoint mới nhất — bản chuẩn bị Wi-Fi đã build, CHƯA nạp — 2026-12-23

- Đổi PIN và đăng nhập bằng mã mới: PASS_USER_CONFIRMED. Loa rè: người dùng cho là do hai dây loa tuốt không chuẩn, xử lý khi thay loa.
- USB: cáp mới đang cắm cổng UART của board (COM7, CH343 VID/PID 1A86:55D3), chưa phải Native USB COM10; độ ổn định COM10 với cáp mới NOT_RUN.
- Bản mới: Practice chỉ đọc tên chữ (dừng trong khoảng lặng 9600 mẫu, không cần WAV mới); TX timeout Serial bằng 0; báo có/mất mạng khi máy đang thức; lần bấm đánh thức không thành lệnh.
- `tools/provision_wifi.ps1`: người dùng tự chạy, nhập mật khẩu ẩn, gửi qua COM10 khi máy ở Settings. Chưa thử trên board.
- 1146048 byte, SHA-256 `11D35BFB8CDE85A62C57500D6AD41CA9D7CE3BA5747EC5CF39360497905C34E5`, erase `[0x10000,0x128000)`. App0 hiện là `51882BC5...`, bản lưu `..._51882BC5.bin`. `production_ready=false`.

## Checkpoint mới nhất — đã nạp bản chuẩn bị Wi-Fi — 2026-12-23

Người dùng duyệt nạp. App0 hiện là `11D35BFB8CDE85A62C57500D6AD41CA9D7CE3BA5747EC5CF39360497905C34E5`. Preflight, write, verify-flash và boot PASS: `20261222T215823Z_master_write_verify.txt`, `..._boot.txt`. COM10 hoạt động lại với cáp mới; độ ổn định lâu dài đang theo dõi. Tiếp theo: Practice chỉ đọc tên chữ, quên PIN, rồi nhập Wi-Fi bằng `tools/provision_wifi.ps1`. `production_ready=false`.

## Checkpoint mới nhất — Wi-Fi đã kết nối, log USB lại im — 2026-12-23

- Nhập Wi-Fi bằng `tools/provision_wifi.ps1` và kết nối: PASS (người dùng thấy DA LUU và Wi-Fi: ON; log `20261222T220846Z_master_wifi.txt` có `wifi=connected`). Độ ổn định và tự kết nối lại: NOT_RUN.
- Quên PIN: PASS.
- Log USB im sau uptime 51 s; COM10 vẫn mở được, 0 byte trong 22 s, không có lần kết nối lại. Chưa biết chương trình còn chạy không: chờ người dùng quan sát. Không reset board trước khi có câu trả lời.
- Bản `11D35BFB...` cắt và bỏ dòng log: TX timeout 0 với bộ đệm USB mặc định 256 byte, trong khi một lượt DIAG dài hơn. Cần tăng bộ đệm TX. `production_ready=false`.

## Checkpoint mới nhất — chuẩn bị thử backend trong mạng nhà, CHƯA nạp/CHƯA mở cổng — 2026-12-23

- PASS_USER_CONFIRMED: Wi-Fi vẫn ON sau tự khóa và mở khóa; Practice chỉ đọc tên chữ. Khi log USB im, chương trình vẫn chạy.
- `tools/lan_backend.py` (init/serve/message): backend mock qua HTTPS với CA riêng, chỉ địa chỉ LAN, cổng 8443; khóa/token/DB ở LocalAppData, không giữ khóa CA. `tools/provision_backend.ps1`: gửi hồ sơ máy chủ khi máy ở Settings.
- Kiểm tra trên PC: có tin chưa đọc, từ chối CA lạ, từ chối token sai: PASS. Backend pytest 7 PASS. Host tests 12 C++ và 57 Python PASS.
- Master mới: bộ đệm TX 2048 byte, DIAG thêm `net=` và `unread=`. 1146304 byte, SHA-256 `7D392C2096E6599961DBBAE4491B5F6AD34AAA45887A8E4876584F3A097EF150`, erase `[0x10000,0x128000)`. App0 hiện là `11D35BFB...`.
- Cần người dùng: duyệt nạp, xác nhận ESP32 và PC cùng router, mở cổng 8443 cho mạng cục bộ (mạng Ethernet của PC đang là Public). Firmware mới chỉ hỏi số tin chưa đọc; đọc/gửi tin chưa có. `production_ready=false`.

## Checkpoint mới nhất — nạp `7D392C20...` được duyệt nhưng chưa ghi — 2026-12-23

Người dùng duyệt nạp và xác nhận ESP32/PC chung router. Kết nối esptool thất bại trước khi ghi; app0 vẫn là `11D35BFB...`. Chờ cấp điện lại board. Luật tường lửa 8443 chưa có. Máy chủ thử chưa chạy. `production_ready=false`.

## Checkpoint mới nhất — HTTPS thật tới backend LAN đã thông, bản đọc body CHƯA nạp — 2026-12-23

- App0 hiện là `7D392C20...` (`20261222T222145Z_master_write_verify.txt`). Board cấp điện lại thì kênh USB phục hồi. Wi-Fi tự kết nối lại sau khởi động: PASS (log).
- Hồ sơ backend gửi qua `tools/provision_backend.ps1`: lần đầu ERR INVALID do gửi quá sớm/nhanh so với bộ đệm nhận 256 byte; sau khi giãn nhịp thì PASS.
- PC dùng địa chỉ LAN `52.52.x.x` (dải không riêng tư); người dùng đồng ý chạy với `--allow-unusual-address`, máy chủ chỉ nhận client cùng /24. Tường lửa có luật `BrailleBuddy LAN test`, cần gỡ khi xong.
- NTP, TLS với CA riêng/IP SAN, Bearer: PASS trên board (máy chủ ghi 200, log `20261222T222514Z_master_backend_test.txt`). Unread vẫn 0, `net=RESPONSE_ERROR`: `NetworkClient::readBytes` bỏ cuộc khi body TLS chưa tới.
- Đã sửa bằng `readBody` có thời hạn và giải phóng TLS giữa hai lần hỏi. 1145200 byte, SHA-256 `619771706EECE9F771918963374E71AB5D4520642EB2F8306B501F7008FE6A10`, erase `[0x10000,0x128000)`. Host tests 12 C++ và 57 Python PASS. `production_ready=false`.

## Checkpoint mới nhất — thêm máy chủ giờ, CHƯA nạp — 2026-12-23

App0 hiện là `61977170...` (verify PASS `20261222T222851Z_master_write_verify.txt`). `net=WAITING_TIME` hơn 200 s nên bản sửa đọc body chưa được chứng minh. Từ PC, `pool.ntp.org` mất 1/2 lần hỏi; `time.google.com` và `time.cloudflare.com` đủ 2/2. Bản mới dùng cả ba và lấy giờ trước khi đăng nhập. 1145248 byte, SHA-256 `2712273C4F0BE4C3AC1E1860E2DE2DCFDC07891F83A5495AAFE19C2857D5D4DE`, erase `[0x10000,0x128000)`. `production_ready=false`.

## Checkpoint mới nhất — số tin chưa đọc qua HTTPS LAN: PASS trên board — 2026-12-23

- App0 hiện là `2712273C...`, 1145248 byte; preflight/write/verify/boot PASS (`20261222T223523Z_master_write_verify.txt`).
- Log `20261222T223614Z_master_unread_test2.txt`: `net=HEALTHY unread=1` ở uptime khoảng 36 s; thêm tin mock thứ hai thì lên `unread=2` sau khoảng 64 s (chu kỳ hỏi 60 s). Không reset. Người dùng chưa xác nhận bằng mắt số trên OLED.
- NTP: có giờ trong khoảng 16–36 s sau khởi động ở một lần thử; chưa đo độ ổn định.
- NOT_RUN: tắt/bật máy chủ, tắt/bật router, chạy lâu. Danh bạ, đọc, xác nhận và gửi tin trên firmware chưa có.
- Khi xong thử nghiệm: dừng `lan_backend.py serve`, gỡ luật tường lửa `BrailleBuddy LAN test`. `production_ready=false`.

## Checkpoint mới nhất — chọn giọng đọc offline, chờ duyệt mẫu — 2026-12-23

- PASS_USER_CONFIRMED: OLED hiện `Unread: 2`.
- Người dùng muốn giọng Windows và tạo lại toàn bộ audio sau khi nghe mẫu. Windows không cài được giọng vi-VN: Windows Update bị tắt/chính sách trỏ WSUS giả (DISM 0x80070005); không thay đổi hệ thống. Người dùng đã chọn Piper.
- Piper 1.9.2 (venv) và giọng `vi_VN-vais1000-medium` (dataset CC BY 4.0, cần ghi công) ở `LocalAppData/BrailleBuddyVN/piper`; MD5 khớp danh sách nhà phát hành.
- Mẫu trong `voice_samples/`: chưa được duyệt. Chưa tạo lại audio, chưa chép thẻ; bộ gTTS giữ nguyên.
- `tools/windows_voice.ps1` chưa dùng tới. Chưa có đọc tin trên firmware. `production_ready=false`.

## Checkpoint mới nhất — nghe tin nhắn bằng gTTS, CHƯA nạp — 2026-12-23

- Người dùng nghe mẫu và chọn gTTS thay Piper (tên chữ rõ hơn); 90 WAV trên thẻ giữ nguyên.
- Backend: `GET /v1/inbox/next-audio?after=` trả PCM16 16 kHz của tin chưa đọc kế tiếp (204 hết tin, 503 không có giọng). `lan_backend.py` dùng gTTS: nội dung tin được gửi tới Google, nên chỉ dùng tin mock; tin thật cần đồng ý riêng.
- Firmware: `InboxReader.h`; AudioManager phát từ PSRAM, không ghi SD. Trong MESSAGE khi chưa soạn chữ: Study ngắn = nghe/nghe lại, Practice ngắn = tin chưa đọc kế tiếp. Chỉ ack khi phát hết; khóa/rời chế độ/gõ chữ thì xóa khỏi RAM. OLED thêm dòng `Inbox:`.
- Backend pytest 9 PASS; host 13 C++ và 58 Python PASS; build PASS. 1150512 byte, SHA-256 `C0C618C6B9698030540464C911A16FBD3D8F9BCC750917FD5F0CDAAFC959AADB`, erase `[0x10000,0x129000)`. App0 hiện là `2712273C...`. Nghe tin trên board: NOT_RUN. `production_ready=false`.

## Checkpoint mới nhất — đã nạp bản nghe tin nhắn — 2026-12-23 19:40

App0 hiện là `C0C618C6...`; preflight/write/verify/boot PASS (`20261223T123821Z_master_write_verify.txt`). OLED/SD MISSING lúc boot, HW-131 chưa được xác nhận đã bật. Wi-Fi tự kết nối. Nghe tin trên board: NOT_RUN. `production_ready=false`.

## Checkpoint mới nhất — nghe tin mock PASS, chuẩn bị nhận tin Zalo Bot — 2026-12-23

- Nghe tin trên board (`C0C618C6...`): PASS_USER_CONFIRMED; log máy chủ có đủ 3 lần tải và 3 lần ack.
- Hướng Zalo đề xuất: Zalo Bot Platform (tài liệu chính thức, đọc 2026-12-23): gói cơ bản miễn phí, 50 người/bot, 3000 tin gửi/tháng, `getUpdates` không cần URL công khai (tài liệu khuyên webhook cho production). Chưa rõ quy định bot nhắn trước cho người chưa nhắn bot.
- `backend/zalo_bot.py`: nhận, chống trùng, giữ người lạ chờ duyệt (không lưu nội dung), provider gửi. Chỉ thử với HTTP giả. `lan_backend.py serve --zalo` chỉ NHẬN; chưa có đường nào gửi tin Zalo thật.
- Token: người dùng tự nhập bằng `tools/set_zalo_token.ps1` (ẩn, DPAPI, LocalAppData). Zalo thật: NOT_RUN. Gửi tin từ firmware: chưa có. `production_ready=false`.

## Checkpoint mới nhất — nhận tin Zalo thật PASS; bản nhận nhanh CHƯA nạp — 2026-12-23

- Nhận tin Zalo Bot thật và nghe trên board (`C0C618C6...`): PASS_USER_CONFIRMED. Người dùng đồng ý gửi tên người gửi/nội dung tới Google (gTTS) và chỉ NHẬN. Người gửi mới phải duyệt bằng `lan_backend.py allow <id>`; đề xuất mã mời, chưa được trả lời.
- Người dùng thấy nhận chậm (chu kỳ hỏi 60 s). Bản mới giữ một kết nối TLS khi mở khóa, hỏi mỗi 5 s (15 s khi lỗi), đóng khi khóa/mất Wi-Fi; máy chủ giữ kết nối 30 s.
- Host 13 C++ và 59 Python PASS. 1147616 byte, SHA-256 `D96BD24F033C5330E8A5AEAE463EEC986193732E95DA9930BC78573BD1C24258`, erase `[0x10000,0x129000)`. Heap/độ trễ trên board: NOT_RUN. `production_ready=false`.

## Checkpoint mới nhất — thêm kiểm tra PIN nhanh, CHƯA nạp — 2026-12-23

Thay cho bản `D96BD24F...` (chưa từng nạp). `PinKdf.h`/`ShaHardware.h`: vẫn PBKDF2-HMAC-SHA256 120000 vòng và cùng bản ghi PIN, gọi trực tiếp SHA của ESP32-S3. Trước mỗi lần tính, đối chiếu 3 vòng với mbedTLS; lệch thì dùng thư viện cũ. Host so với vector hashlib. 1148624 byte, SHA-256 `6FF615C2C64FCCAF0BE36267A324C5372999D9976FF5E3CBE3F46CB641D46AF5`, erase tối đa `[0x10000,0x129000)`. Thời gian thật trên board: NOT_RUN (cũ 6818 ms). App0 hiện là `C0C618C6...`.

## Checkpoint 2026-12-24: đã nạp Master `6FF615C2`

- Người dùng phê duyệt. Preflight, write, verify-flash: PASS (`20261223T183237Z_master_write_verify.txt`). Chỉ ghi app0 `[0x10000,0x129000)`. Rollback: `C0C618C6`.
- Boot tới LOGIN, PIN còn, Wi‑Fi tự nối lại: PASS. OLED và SD báo `MISSING` ở lần boot này; có thể do HW-131 đang tắt, NOT_VERIFIED.
- Thời gian xác thực PIN, độ trễ nhận tin, heap khi giữ kết nối TLS: NOT_RUN.
- Máy chủ thử đã khởi động lại với keep-alive 30 giây.
- **Brownout lúc khởi động:** xem `docs/KNOWN_ISSUES.md`.

### Đo sau khi cắm lại USB (2026-12-24 10:20, log `20261224T032050Z_master_login.txt`)

- COM10 biến mất lúc 01:54, Windows báo "Device Descriptor Request Failed" (sự cố USB thứ tư, nguyên nhân NOT_VERIFIED). Trở lại lúc 10:20 sau khi người dùng thao tác.
- OLED=OK, SD=OK, catalog=OK: PASS. Kiểm tra PIN đúng: PASS, `pin_kdf=FAST`, 994 ms (cũ 6818 ms). PIN sai với bản này: NOT_RUN trên board.
- Kết nối TLS được giữ và dùng lại cho nhiều lần hỏi: PASS. Heap free 187912, thấp nhất 171216.
- Vẫn có một brownout trong lần khởi động do mở COM10. Độ trễ nhận tin: đang chờ đo.

### Đo nhận tin Zalo với `6FF615C2` (2026-12-24 10:22, log `20261224T032205Z_message_latency.txt`)

- Một mẫu: máy chủ lưu tin 10:22:05.691, ESP32 hỏi lần kế tiếp 10:22:06.706 (1,0 giây sau). Nhịp hỏi đo được 5,0–6,1 giây, nên phần chờ của ESP32 tối đa khoảng 6 giây.
- Tải âm thanh 10:22:51, ACK 10:22:56: PASS. Người dùng nghe rõ: chờ xác nhận.
- Thời gian từ điện thoại qua Zalo tới máy chủ: chưa đo.

## Checkpoint 2026-12-24: trả lời tin nhắn, đã build, CHƯA NẠP

- Artifact `2FB2E540F8ED148009ECFE387560B2F0034B002CE39A8DB5AD74B164191518D6`, 1153232 byte, erase `[0x10000,0x12A000)`. Rollback: bản đang chạy `6FF615C2` (`_6FF615C2.bin`).
- Luồng: nghe tin (Study) → người gửi thành người nhận → gõ chữ → giữ Submit → máy đọc người nhận và nội dung → Submit để gửi, giữ Practice để hủy. Submit chỉ có tác dụng sau khi đọc xong. Menu trung gian đã bỏ.
- Mới: `firmware/MessageSender.h`, `tests/message_sender_test.cpp`, `backend/tests/test_reply.py`, `POST /v1/speech`, header `X-Contact-Id`, `lan_backend.py --zalo-send`.
- An toàn: khóa idempotency giữ nguyên khi kết quả chưa rõ; tin còn chờ từ lần chạy trước bị hủy khi máy chủ khởi động. Mặc định máy chủ chỉ gửi MOCK; gửi thật cần `--zalo-send` và đồng ý riêng của người dùng.
- Host 15 C++ + 59 Python PASS; backend 21 PASS; build PASS; partition hash khớp. Trên board và gửi Zalo thật: NOT_RUN.
- Giới hạn: chưa nhập được dấu thanh, số, dấu câu.
- Đo nhận tin: người dùng đếm khoảng 4 giây từ điện thoại tới ESP32 (PASS_USER_CONFIRMED). PIN sai: NOT_RUN. Người dùng cho biết mất USB do cáp Type-C lỏng; brownout khi khởi động vẫn OPEN.

### Đã nạp `2FB2E540` (2026-12-24 10:40)

- Người dùng phê duyệt nạp. Preflight, write, verify-flash: PASS (`20261224T034003Z_master_write_verify.txt`). Boot tới LOGIN, PIN còn, Wi‑Fi nối lại, OLED OK: PASS. Log 18 giây này không có brownout.
- SD=MISSING ở cả hai lần boot trong log, dù OLED OK; trước khi nạp SD=OK. Nguyên nhân NOT_VERIFIED, mã SD không đổi. Bước tiếp: tắt/bật HW-131, rồi kiểm tra thẻ và dây.
- Máy chủ vẫn gửi MOCK: người dùng chưa đồng ý rõ về gửi Zalo thật.

### Trả lời giả lập PASS, đã bật gửi thật (2026-12-24)

- Người dùng xác nhận các chức năng đã nêu hoạt động (PASS_USER_CONFIRMED), gồm SD và trả lời giả lập. Log máy chủ khớp: nghe tin, ACK, đọc bản nháp, gửi, `MOCK_ACCEPTED`.
- Người dùng đồng ý gửi Zalo thật cho những tin đã xác nhận bằng Submit trên thiết bị. Máy chủ chạy với `--zalo --zalo-send`; không có tin cũ nào đang chờ. Gửi thật: NOT_RUN, đang chờ tin đầu tiên.

- Tin trả lời Zalo thật đầu tiên, 2026-12-24 10:54:35: Zalo tiếp nhận (`OA_ACCEPTED`, có mã tin): PASS phía máy chủ. Điện thoại nhận được: chờ người dùng xác nhận.
- Người dùng xác nhận điện thoại nhận được tin và OLED hiện `SENT`: PASS_USER_CONFIRMED. Vòng nhận, nghe, soạn, trả lời qua Zalo hoàn chỉnh.

## Checkpoint 2026-12-24: nhận tin thoại (chỉ sửa máy chủ, không cần nạp ESP32)

- Theo tài liệu Zalo Bot: tin thoại là `message.voice.received`, đường dẫn âm thanh ở `voice_url`; định dạng, thời hạn, độ dài không được ghi rõ. Người gửi thuộc "nhóm đặc biệt" (trẻ em, người khuyết tật...) thì bot chỉ nhận `message.unsupported.received`, không có nội dung.
- Máy chủ tải ngay khi nhận (chỉ với liên hệ đã duyệt), đổi sang PCM 16 kHz, chia phần 45 giây (tối đa 8 phần), phát giọng gốc sau câu giới thiệu; bản âm thanh trong `trial.db` bị xóa khi ACK. Giọng gốc không gửi Google. Tải lỗi thì báo bằng câu thoại. Ảnh, nhãn dán, tệp, liên kết có câu báo riêng.
- Backend 22 PASS; host 15 C++ + 59 Python PASS. Tin thoại Zalo thật: NOT_RUN.
- `sendVoice` có trong tài liệu (chỉ AAC); thiết bị không có micro theo quy định dự án nên không làm.

## Checkpoint 2026-12-24: chọn người nhận và dấu thanh, đã build, CHƯA NẠP

- Tin thoại Zalo thật và dấu cách: PASS_USER_CONFIRMED (log `voice_stored`, ACK, bản âm thanh đã xóa).
- Artifact `254647B00A12F1CF8C163088F586B74E1F75702BE0F06DB74045773264B02C91`, 1155984 byte, erase `[0x10000,0x12B000)`. Rollback: `2FB2E540` (đang chạy). `47BB2A3F` chỉ build, không dùng.
- Chọn người nhận: bản nháp trống, giữ Study (hoặc bấm Study khi đang chờ xác nhận gửi); Study/Practice = kế/trước, Submit = chọn, giữ Practice = hủy. `GET /v1/contacts/speech`. Chỉ liên hệ đã duyệt; liên hệ giả `demo` đã tắt.
- Dấu thanh theo Thông tư 15/2019 PDF trang 4, 7, 8: gõ sau phụ âm đầu, trước vần; `firmware/VietnameseSpelling.h`. Vị trí dấu khi viết ra theo kiểu "hòa", "thúy". Chưa có giáo viên duyệt. Chưa có số, dấu câu, chữ hoa.
- Gõ chữ nào đọc chữ đó. Gói thẻ mới `sdcard_gtts_dev_v4` = v3 giữ nguyên + 8 WAV. Manifest 16537 byte nên giới hạn nâng lên 32768: **firmware cũ sẽ không nhận gói v4**, vì vậy nạp firmware trước rồi mới chép thẻ; muốn rollback phải chép lại manifest v3.
- Host 15 C++ + 59 Python PASS, backend 23 PASS, gói SD 0 lỗi, danh bạ qua HTTPS PASS. Trên board: NOT_RUN.

### Đã nạp `254647B0` (2026-12-24 11:57)

- Người dùng phê duyệt nạp. Preflight, write, verify-flash: PASS (`20261224T045725Z_master_write_verify.txt`). Boot: LOGIN, PIN còn, OLED/SD/catalog OK (thẻ v3), Wi‑Fi nối lại: PASS. Vẫn có một brownout khi khởi động (OPEN).
- Chép gói thẻ v4: chờ người dùng cắm thẻ vào máy tính và đồng ý. Chọn người nhận, dấu thanh trên board: NOT_RUN.
- Đã chép gói v4 lên thẻ (trước đó thẻ trùng khớp v3): 8 WAV mới + 2 file danh mục; đọc lại trùng khớp v4, 98 WAV: PASS.

## Checkpoint 2026-12-24 12:32: xóa cả bản nháp, đã build, CHƯA NẠP

- Artifact `4EF88268828DBD7FDA20D1D3FF0ECC7608BCC58E8D3C2BCCBD6EA31251E3B4C5`, 1156064 byte, erase `[0x10000,0x12B000)`. Rollback `254647B0` (đang chạy). Host 15 C++ + 59 Python PASS.
- Mới: ở bước xác nhận gửi, giữ Study = xóa toàn bộ bản nháp; giữ Submit khi chưa có người nhận = mở danh sách, giữ bản nháp.
- Sau khi lắp thẻ: ESP32 chạy, đã đăng nhập, hỏi máy chủ đều qua Wi‑Fi (PASS phía mạng). USB lỗi "Device Descriptor Request Failed" (lần 5, cùng cổng PC với lần trước): có nguồn nhưng đường dữ liệu hỏng, phù hợp với cáp/đầu Type-C lỏng nhưng chưa chứng minh. SD/OLED sau khi lắp thẻ: chưa đọc được log.

### Đã nạp `4EF88268` (2026-12-24 12:33)

- COM10 trở lại lúc 12:32:34 sau thao tác của người dùng; người dùng trả lời "hãy thử lại" cho câu hỏi phê duyệt nạp. Preflight, write, verify-flash: PASS (`20261224T053304Z_master_write_verify.txt`).
- Boot: LOGIN, PIN còn, OLED OK, SD/catalog OK với gói v4, Wi‑Fi nối lại, không ERROR: PASS. Vẫn một brownout khi khởi động do mở COM10 (OPEN).
- Chọn người nhận, dấu thanh, xóa bản nháp trên board: chờ người dùng xác nhận.

## Checkpoint 2026-12-24: nhóm chat Zalo (chỉ sửa máy chủ)

- Tài liệu Zalo: nhóm đang Beta; bot chỉ nhận tin nhắc tên bot (`@`) hoặc trả lời tin của bot; không có tên nhóm, danh sách thành viên hay sự kiện được thêm vào nhóm. `getMe`: `can_join_groups=True`.
- Mỗi nhóm là một liên hệ `zalo-group-*`, chờ duyệt; nội dung trước khi duyệt bị bỏ. Duyệt và đặt tên: `lan_backend.py allow <id> --name "Nhóm ..."` (tên luôn bắt đầu bằng "Nhóm"). Tin đọc dạng "Tin nhắn từ Nhóm X. Lan nhắn: ...". Trả lời thì cả nhóm đọc được.
- Backend 24 PASS, host 15 C++ + 59 Python PASS. Nhóm thật: NOT_RUN, chưa có sự kiện nào từ nhóm.

## Checkpoint 2026-12-24 (chiều): quên PIN giữ lại Wi-Fi, đã build, CHƯA NẠP

- Theo yêu cầu người dùng, đặt lại PIN không xóa Wi-Fi nữa. Vẫn xóa hồ sơ máy chủ (token) và nháp trước, PIN sau cùng; giữ tiến độ. Hệ quả: sau khi đặt lại phải nạp lại hồ sơ máy chủ từ PC mới nhận/gửi tin.
- Artifact `29B8F63C7ECA2738B932A5FAE4AA2A50DF5D6F558BF2AF8BFD794738BAAAD2C1`, 1155888 byte, erase `[0x10000,0x12B000)`. Rollback `4EF88268` (đang chạy). Host 15 C++ + 59 Python PASS.
- Gói thẻ `sdcard_gtts_dev_v5` = v4 + `reset_warning_wifi_kept.wav` (câu cảnh báo cũ nói sai là xóa Wi-Fi). Chưa chép; trước khi chép thì cảnh báo sẽ im lặng.
- COM10 lại mất lúc build xong (lần 6). Nhóm Zalo `zalo-group-3ed01d70664d` đã thấy, chờ người dùng duyệt.

### Đã nạp `29B8F63C` (20261224T055912Z)

- Người dùng trả lời "hãy thử lại" cho câu hỏi phê duyệt. Preflight, write, verify-flash: PASS (`20261224T055912Z_master_write_verify.txt`). Gói thẻ v5: chưa chép, thẻ chưa cắm vào PC. Quên PIN giữ Wi-Fi trên board: NOT_RUN.
- Đã chép gói v5 lên thẻ (trước đó khớp v4): 1 WAV mới + 2 file danh mục; đọc lại khớp v5, 99 WAV: PASS.

## Checkpoint 2026-12-24: hướng dẫn sử dụng

- Tài liệu "Hướng dẫn sử dụng Braille Buddy" (riêng tư, viết theo firmware `29B8F63C`): https://claude.ai/artifact/Nw1kLSXer1rkagcajLMCg7
- Đã đối chiếu bằng script với bảng trong firmware: 29 chữ, 10 chữ số PIN, 5 dấu và 6 ví dụ ghép dấu, 0 sai lệch.
- Khi đổi chức năng nút hoặc bảng ký hiệu thì cập nhật tài liệu. Chọn người nhận, dấu thanh, xóa cả bản nháp, quên PIN giữ Wi-Fi: trên board vẫn chờ người dùng xác nhận.
- Bản sao Word và PDF: `docs/Huong_dan_su_dung_Braille_Buddy.docx`, `.pdf` (xuất từ rev 10; xuất lại khi tài liệu gốc thay đổi).

## Checkpoint 2026-12-24: xác nhận chức năng; chạy không USB máy tính FAIL

- PASS_USER_CONFIRMED: dấu thanh, đổi người nhận khi đang soạn, xóa cả bản nháp, sai PIN với KDF nhanh, quên PIN giữ Wi-Fi (người dùng báo xong cả 5 bước).
- Nguồn độc lập: **FAIL**. Người dùng tách ESP32 khỏi máy tính, cấp bằng HW-131: ESP32 kẹt ở boot, sau đó đèn nguồn đỏ nhấp nháy liên tục. Đã yêu cầu ngắt mọi nguồn.
- Nguyên nhân NOT_VERIFIED. Chưa biết HW-131 có nối vào 5V/3V3 của ESP32 không, và HW-131 lấy điện từ đâu. Hai giả thuyết: (a) có nối: nguồn sụt khi khởi động/Wi-Fi; (b) không nối: ESP32 bị cấp ngược yếu qua chân tín hiệu.
- Không lặp lại cấu hình này. Cấu hình đề xuất: sạc USB 5V >= 2A vào cổng Type-C ESP32, HW-131 chỉ nuôi ngoại vi như cũ, GND chung, không nối cực dương.
- Người dùng bổ sung: cáp USB từ cổng USB của HW-131 sang Type-C ESP32, không có dây 5V/3V3 nào khác; HW-131 dùng pin 9V Panasonic Alkaline qua jack tròn; đèn đỏ trên ESP32 và LED GPIO7 cùng nhấp nháy. Loại giả thuyết (b). Nguyên nhân rất có khả năng: pin 9V sụt áp dưới tải, ESP32 khởi động lại liên tục; chưa đo điện áp nên vẫn NOT_VERIFIED. Bước kế: ESP32 dùng sạc 5V >= 2A, HW-131 (ngoại vi) dùng adapter 9V 1A.

## Checkpoint 2026-12-24: đưa lên GitHub

- Repo riêng của dự án (không còn dùng git ở thư mục home): `hoanganh0955/Braille-Buddy-VN`, private, nhánh `main`. Commit/push chỉ khi người dùng yêu cầu.
- Không đưa lên: `hardware/diagnostics/logs`, `artifacts` (bản rollback chỉ có trên máy), đề cương nhóm, zip bàn giao, file build, âm thanh trung gian.
- README viết lại theo GPIO Revision 9.2 và tình trạng hiện tại.
