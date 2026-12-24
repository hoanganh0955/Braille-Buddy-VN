# Váº¥n Ä‘á» vÃ  giá»›i háº¡n Ä‘Ã£ biáº¿t â€” 2026-12-10

## Hiá»‡n hÃ nh â€” GPIO Revision 9.2 (2026-12-20)

- Diagnostic R9.2 Ä‘Ã£ build nhÆ°ng chÆ°a náº¡p; board váº«n cháº¡y firmware cÅ©, khÃ´ng cháº¡y lá»‡nh `test` ngoáº¡i vi cho tá»›i khi cÃ³ diagnostic tÆ°Æ¡ng á»©ng.
- LED má»›i GPIO7 cáº§n user xÃ¡c nháº­n dÃ¢y váº­t lÃ½ Ä‘Ã£ chuyá»ƒn khá»i GPIO1 trÆ°á»›c test. PASS trÆ°á»›c Ä‘Ã³ á»Ÿ GPIO15 khÃ´ng Ã¡p dá»¥ng.
- NÃºt Study/Practice/Submit GPIO15/16/17, OLED/SD/I2S/WAV/Wi-Fi vÃ  tÃ­ch há»£p 64 mask R9.2 chÆ°a cÃ³ báº±ng chá»©ng pháº§n cá»©ng.
- SÃ¡u nÃºt Braille dÃ¹ng láº¡i mapping 39/40/41/42/2/1 Ä‘Ã£ Ä‘Æ°á»£c ngÆ°á»i dÃ¹ng xÃ¡c nháº­n hoáº¡t Ä‘á»™ng sau khi ná»‘i GND chung; chá»‰ cáº§n xÃ¡c minh tÃ­ch há»£p firmware R9.2, khÃ´ng láº·p cháº©n Ä‘oÃ¡n nguyÃªn nhÃ¢n GND.
- Quyá»n upload cÅ© khÃ´ng bao phá»§ binary R9.2; approval má»›i Ä‘Ã£ nháº­n cho Ä‘Ãºng artifact/hash nÃ y. Preflight offline chá»‰ ra app0 `[0x10000,0x150000)` vÃ  sector range `[0x10000,0x108000)`; Ä‘á»c xÃ¡c minh live láº§n cuá»‘i trÆ°á»›c ghi váº«n báº¯t buá»™c.
- Approval cÃ³ Ä‘iá»u kiá»‡n cho Ä‘Ãºng hash R9.2 hiá»‡n Ä‘Ã£ nháº­n; live preflight chÆ°a thá»ƒ cháº¡y vÃ¬ user chÆ°a thá»ƒ Ä‘Æ°a board vÃ o Download Mode. Cá»•ng COM9 váº¯ng, CH340 cÃ¹ng VID/PID/serial xuáº¥t hiá»‡n COM7. ChÆ°a phÃ¡t lá»‡nh esptool serial vÃ  chÆ°a ghi flash.
- Warm reset váº«n NOT_VERIFIED. OPI PSRAM 8 MiB/readback PASS lÃ  báº±ng chá»©ng trÆ°á»›c Ä‘Ã³, giá»¯ nguyÃªn; khÃ´ng láº·p khi khÃ´ng cÃ³ anomaly.
- Hardware diagram/Wokwi chá»‰ mÃ´ táº£ wiring; khÃ´ng chá»©ng minh rail, má»©c logic hay hoáº¡t Ä‘á»™ng Ä‘iá»‡n thá»±c.

**2026-12-16 â€” backup Ä‘Ã£ giáº£i quyáº¿t, root cause RTCWDT chÆ°a rÃµ:** full 16 MiB Ä‘Ã£ sao lÆ°u/Ä‘á»c láº¡i/xÃ¡c minh. Nhá»¯ng dÃ²ng cÅ© nÃ³i backup chÆ°a cÃ³ lÃ  lá»‹ch sá»­. Boot má»›i cá»§a á»©ng dá»¥ng `ESP32-S3 STABILITY TEST` á»•n Ä‘á»‹nh 17 giÃ¢y vÃ  khÃ¡c log RTCWDT cÅ©; chÆ°a cÃ³ test cháº¡y dÃ i hoáº·c má»‘c náº¡p xÃ¡c nháº­n. PSRAM app bÃ¡o 0 byte trong cáº¥u hÃ¬nh hiá»‡n táº¡i, chÆ°a xÃ¡c minh 8 MB á»Ÿ runtime. `app1` khÃ´ng cÃ³ image header; ngoÃ i layout 4 MB cÃ²n dá»¯ liá»‡u, khÃ´ng Ä‘Æ°á»£c ghi Ä‘Ã¨ theo giáº£ Ä‘á»‹nh lÃ  trá»‘ng. Xem `FLASH_RECOVERY_ANALYSIS.md`.

**2026-12-16 â€” sao lÆ°u flash qua COM10 ngáº¯t:** chá»‰ Ä‘á»c MAC/flash/security PASS; Ä‘á»c dÃ i bá»‹ `No more data to read from the serial port`, ká»ƒ cáº£ 115200. Má»™t sá»‘ khá»‘i nhá» PASS. ChÆ°a cÃ³ báº£n sao lÆ°u Ä‘á»§ 16 MB hoáº·c hash toÃ n flash; khÃ´ng ghi phá»¥c há»“i. Bootloader hiá»‡n táº¡i header 4 MB/DIO/80 MHz dÃ¹ flash tháº­t 16 MB, nhÆ°ng checksum há»£p lá»‡; chÆ°a biáº¿t liÃªn quan watchdog hay khÃ´ng.

**2026-12-16 â€” sao lÆ°u COM9 chÆ°a á»•n Ä‘á»‹nh:** UART0 hai chiá»u PASS vÃ  Ä‘á»c 256 KiB PASS, nhÆ°ng lá»‡nh full 16 MB khÃ´ng Ä‘á»“ng bá»™ hoáº·c treo á»Ÿ flasher stub. ChÆ°a cÃ³ backup toÃ n chip; khÃ´ng thá»ƒ coi 256 KiB lÃ  báº£o vá»‡ NVS/dá»¯ liá»‡u. NguyÃªn nhÃ¢n cáº§n Ä‘iá»u tra báº±ng log boot má»›i vÃ  Ä‘Æ°á»ng backup khÃ¡c.

**2026-12-16 â€” recovery 40 MHz:** báº£ng phÃ¢n vÃ¹ng thá»±c khá»›p `default.csv` Core 3.3.11; `esp_sr_16` khÃ´ng khá»›p. Core Arduino Ä‘ang cÃ i khÃ´ng cÃ³ bootloader ESP32-S3 DIO 40 MHz prebuilt. Cáº§n xÃ¡c nháº­n mÃ£ module vÃ  chá»n toolchain phÃ¹ há»£p trÆ°á»›c khi chuáº©n bá»‹ bootloader phá»¥c há»“i.

**2026-12-16 â€” boot watchdog:** NgÆ°á»i dÃ¹ng cung cáº¥p log UART0 cho tháº¥y ROM Download Mode hoáº¡t Ä‘á»™ng vÃ  boot thÆ°á»ng vÃ o image rá»“i reboot vá»›i `RTCWDT_RTC_RST`. ChÆ°a biáº¿t watchdog phÃ¡t sinh trong bootloader hay á»©ng dá»¥ng; khÃ´ng kháº³ng Ä‘á»‹nh bootloader sai hoáº·c flash DOUT lÃ  cáº¥u hÃ¬nh váº­t lÃ½. Chiá»u nháº­n UART0 tá»« host chÆ°a xÃ¡c minh. Giá»¯ nguyÃªn flash/NVS/eFuse vÃ  ngoáº¡i vi cÃ´ láº­p.

**2026-12-15 â€” partition trÃªn board khÃ¡c build:** flash tháº­t 16 MB nhÆ°ng báº£ng hiá»‡n há»¯u app0/app1 1280 KiB táº¡i 0x10000/0x150000 vÃ  spiffs 0x290000; build `esp_sr_16` app0/app1 3 MiB vÃ  cÃ¡c vÃ¹ng khÃ¡c. Arduino upload máº·c Ä‘á»‹nh ghi láº¡i partition 0x8000; dÃ¹ NVS cÃ¹ng Ä‘á»‹a chá»‰ 0x9000/20 KiB, Ä‘á»•i layout cÃ³ thá»ƒ lÃ m dá»¯ liá»‡u khÃ¡c máº¥t kháº£ nÄƒng truy cáº­p. Theo gate ngÆ°á»i dÃ¹ng, khÃ´ng náº¡p. Cáº§n phÆ°Æ¡ng Ã¡n giá»¯ layout hoáº·c migration dá»¯ liá»‡u Ä‘Æ°á»£c kiá»ƒm chá»©ng. Máº¡ch láº¯p Ä‘áº§y Ä‘á»§ váº«n lÃ m máº¥t USB; nÄƒm cáº¥u hÃ¬nh board/breadboard GND trá»‘ng chá»‰ PASS enumeration, khÃ´ng xÃ¡c Ä‘á»‹nh lá»—i máº¡ch.

**Nghi váº¥n cháº­p 3V3â€“GND:** ngÆ°á»i dÃ¹ng bÃ¡o 0,9â€“1 Î© á»•n Ä‘á»‹nh khi board khÃ´ng cáº¥p nguá»“n; que Ä‘á»“ng há»“ cháº¡m nhau khoáº£ng 0 Î©. ChÆ°a biáº¿t dÃ¢y/module cÃ²n ná»‘i cÃ³ táº¡o Ä‘Æ°á»ng dáº«n tháº¥p hay khÃ´ng; khÃ´ng káº¿t luáº­n board há»ng. Dá»«ng má»i cáº¥p nguá»“n/náº¡p cho tá»›i khi Ä‘o láº¡i board tráº§n, xem `HARDWARE_VALIDATION_REPORT.md`.

**2026-12-15 â€” hai Ä‘Æ°á»ng káº¿t ná»‘i Ä‘á»u bá»‹ cháº·n:** Cá»•ng COM/COM9 USB-UART tá»«ng hiá»‡n/má»Ÿ Ä‘Æ°á»£c nhÆ°ng khÃ´ng nháº­n dá»¯ liá»‡u ROM; cá»•ng USB tÃ­ch há»£p khÃ´ng enumerating ngay cáº£ sau BOOT + RESET thá»§ cÃ´ng (COM10 chá»‰ PnP `Unknown`). ÄÃ¨n nguá»“n sÃ¡ng chÆ°a chá»©ng minh ESP32 cÃ³ 3,3 V á»•n Ä‘á»‹nh. ChÆ°a biáº¿t nguyÃªn nhÃ¢n, khÃ´ng káº¿t luáº­n board/driver/chip há»ng. Chá» nháº­n diá»‡n board vÃ  phÃ©p kiá»ƒm nguá»“n/Ä‘Æ°á»ng USB thÃ­ch há»£p; khÃ´ng thá»ƒ Ä‘á»c partition hay náº¡p giá»¯ NVS lÃºc nÃ y. Xem `HARDWARE_VALIDATION_REPORT.md`.

**2026-12-15 â€” native USB chÆ°a enumerating:** ngÆ°á»i dÃ¹ng cáº¯m cá»•ng USB tÃ­ch há»£p, board sÃ¡ng nguá»“n, nhÆ°ng mÃ¡y cháº¡y cÃ´ng cá»¥ khÃ´ng tháº¥y COM10/VID303A trong thiáº¿t bá»‹ `PresentOnly`; cÃ¡c má»¥c USB Serial/JTAG PnP cÅ© `Unknown`. ChÆ°a biáº¿t do cá»•ng/cÃ¡p/driver/boot state hay Ä‘Æ°á»ng USB cá»§a board; khÃ´ng káº¿t luáº­n chip há»ng. Chá» phÃ©p BOOT+RESET thá»§ cÃ´ng á»Ÿ cá»•ng USB. Báº£n build CDC riÃªng Ä‘Ã£ PASS nhÆ°ng khÃ´ng thá»ƒ náº¡p hoáº·c thá»­ runtime khi chÆ°a cÃ³ chip/partition tháº­t. NVS vÃ  `production_ready=false` giá»¯ nguyÃªn.

**2026-12-15 â€” cháº·n giao tiáº¿p ROM:** COM9 USB-serial hiá»‡n diá»‡n vÃ  má»Ÿ Ä‘Æ°á»£c, PnP/driver OK, nhÆ°ng esptool khÃ´ng nháº­n dá»¯ liá»‡u chip cáº£ reset tá»± Ä‘á»™ng láº«n BOOT+RESET thá»§ cÃ´ng; Serial 115200 sau RESET 0 byte. CÃ³ thá»ƒ liÃªn quan cá»•ng USB Ä‘ang dÃ¹ng, Ä‘Æ°á»ng RX/TX, tráº¡ng thÃ¡i BOOT/EN hoáº·c nguá»“n chip; **chÆ°a xÃ¡c Ä‘á»‹nh nguyÃªn nhÃ¢n**, khÃ´ng káº¿t luáº­n chip/driver há»ng. KhÃ´ng thá»ƒ Ä‘á»c partition tháº­t hoáº·c báº£o vá»‡ NVS trÆ°á»›c upload, nÃªn khÃ´ng náº¡p. Chá» nhÃ£n/áº£nh board vÃ  cá»•ng USB; xem `HARDWARE_VALIDATION_REPORT.md`. Ã‚m/PIN/Zalo vÃ  `production_ready=false` giá»¯ nguyÃªn.

NgÆ°á»i dÃ¹ng Ä‘Ã£ xÃ¡c nháº­n cá»•ng COM/COM9 vÃ  cá»•ng USB tÃ­ch há»£p lÃ  hai cá»•ng riÃªng. Chá» phÃ©p thá»­ má»™t cÃ¡p qua cá»•ng USB; khÃ´ng dÃ¹ng má»¥c COM10 PnP `Unknown` nhÆ° cá»•ng Ä‘Ã£ káº¿t ná»‘i.

**Tiá»n kiá»ƒm 2026-12-14:** ngÆ°á»i dÃ¹ng xÃ¡c nháº­n COM9 lÃ  ESP32, board chá»‰ cáº¥p tá»« USB mÃ¡y tÃ­nh vÃ  HW-131 Ä‘Ã£ ngáº¯t. NÃºt/module váº«n ná»‘i; chÆ°a xÃ¡c minh dÃ¢y, má»©c nguá»“n vÃ  GND hai bÃ n hoáº·c cÃ´ láº­p board, nÃªn chÆ°a cháº¡y chip-id/upload. `EraseFlash=none` khÃ´ng tá»± báº£o Ä‘áº£m NVS cÃ²n truy cáº­p Ä‘Æ°á»£c náº¿u partition table cÅ© trÃªn board khÃ¡c `esp_sr_16`. Cáº§n Ä‘á»‘i chiáº¿u trÆ°á»›c náº¡p; xem `HARDWARE_VALIDATION_REPORT.md`. Má»i ca board váº«n NOT_TESTED/BLOCKED, khÃ´ng cÃ³ Serial log.

Chi tiáº¿t bÃ n giao táº¡i `SESSION_HANDOFF.md`; cÃ¡c Ä‘iá»ƒm dÆ°á»›i Ä‘Ã¢y lÃ  tráº¡ng thÃ¡i má»›i nháº¥t theo mÃ£ nguá»“n, khÃ´ng pháº£i nghiá»‡m thu pháº§n cá»©ng.

- **Ã‚m active khÃ´ng Ä‘áº¡t phÃ¡t Ã¢m chá»¯ theo ngÆ°á»i dÃ¹ng.** 23/29 máº«u Piper thÃ´ dÆ°á»›i 0,20 s, nghe nhÆ° tiáº¿ng thá»Ÿ; `assets/audio_sd/` vÃ  `sdcard/` váº«n chá»©a 73 WAV Piper Ä‘á»ƒ giá»¯ rollback. Bá»™ gTTS má»›i cÃ³ 116 á»©ng viÃªn chá»¯/24 playlist vÃ  73 WAV staging Ä‘áº¡t Ä‘á»‹nh dáº¡ng nhÆ°ng **chÆ°a Ä‘Æ°á»£c ngÆ°á»i nghe duyá»‡t**. `production_ready=false`; khÃ´ng tá»± thay active. gTTS dÃ¹ng chá»©c nÄƒng Google Translate khÃ´ng chÃ­nh thá»©c; quyá»n phÃ¢n phá»‘i Ã¢m sáº£n pháº©m chÆ°a Ä‘Æ°á»£c xÃ¡c minh.
- Dataset chá»¯ ná»•i 29 chá»¯/6 bÃ i vÃ  5 dáº¥u á»Ÿ má»©c `SOURCE_VERIFIED` tá»« ThÃ´ng tÆ° 15/2019, chÆ°a cÃ³ `INSTRUCTOR_APPROVED`; production content gate Ä‘Ã³ng. Quy táº¯c dáº¥u `qu`/`gi` vÃ  codec soáº¡n tin tiáº¿ng Viá»‡t Ä‘áº§y Ä‘á»§ chÆ°a hoÃ n táº¥t.
- ChÆ°a flash/cháº¡y board tháº­t: chÃ¢n Revision 6, 9 nÃºt, OLED, SD SPI, MAX98357A, PSRAM runtime, NVS, PIN/PBKDF2 latency, nguá»“n pin, Wi-Fi reconnect vÃ  TLS chÆ°a Ä‘Æ°á»£c Ä‘o. `AudioManager` cÃ³ thá»ƒ bá»‹ cháº·n ngáº¯n á»Ÿ SD.open/SHA/I2S.write, chÆ°a cÃ³ sá»‘ Ä‘o; khÃ´ng cÃ³ card-detect nÃªn chá»‰ phÃ¡t hiá»‡n lá»—i qua I/O/remount.
- PIN prototype cÃ³ salt/verifier vÃ  lockout trong NVS nhÆ°ng NVS/USB provisioning chÆ°a mÃ£ hÃ³a, chÆ°a cÃ³ secure boot/flash encryption, token rotation hoáº·c recovery Ä‘Ã£ duyá»‡t. USB Serial cáº¥u hÃ¬nh chá»‰ má»Ÿ 60 s sau PIN vÃ  khÃ´ng echo secret, nhÆ°ng cÃ¡p/host váº«n cÃ³ thá»ƒ Ä‘á»c payload. Kiá»ƒm soÃ¡t PIN boundary cÃ³ host test, chÆ°a cÃ³ board acceptance.
- HTTPS worker hiá»‡n **chá»‰** gá»i `/v1/inbox/unread-count` sau PIN, cÃ³ CA/NTP/timeout vÃ  parser â‰¤128 B; báº£n ghi backend má»›i cáº§n reboot. Host/build PASS, TLS/time/HTTP trÃªn board NOT RUN. ChÆ°a cÃ³ contact sync, inbox body, outgoing POST/ACK, draft NVS, TTS Ä‘á»c riÃªng tÆ° hay nháº¯n tin firmware end-to-end. `MessageComposer` chá»‰ chuáº©n bá»‹ draft/confirmation logic; firmware khÃ´ng tá»± gá»­i.
- Backend FastAPI/SQLite kiá»ƒm Bearer device/admin, allowlist, idempotency vÃ  mock queue. SQLite cÃ²n lÆ°u body rÃµ; thiáº¿u hardening TLS reverse proxy, rate limit, backup. `MockZaloProvider` tráº£ `MOCK_ACCEPTED`, khÃ´ng cÃ³ RealZaloProvider/token refresh/webhook validation; `/webhooks/zalo` tráº£ 503. KhÃ´ng tuyÃªn bá»‘ Zalo OA tháº­t.
- INMP441 hiá»‡n thiáº¿u: GPIO14/21/47 dÃ nh riÃªng; no-mic profile khÃ´ng táº¡o RX task. Wake word/STT/voice command `BLOCKED_HARDWARE`/`DEFERRED`. AI spelling vÃ  dynamic TTS backend chÆ°a triá»ƒn khai; khÃ´ng cÃ³ VoIP.
- Workspace khÃ´ng cÃ³ Git repository; khÃ´ng cÃ³ commit/diff Ä‘á»ƒ Ä‘á»‘i chiáº¿u. `legacy/` khÃ´ng sá»­a. ChÆ°a xÃ³a NVS tháº­t, format SD hoáº·c deploy public.
## Bá»• sung Revision 6 â€” 2026-12-12

- DÃ¢y HW-125, thá»© tá»± WS/DIN/BCLK ampli, tÃ¬nh tráº¡ng láº¯p ba nÃºt chá»©c nÄƒng/LED vÃ  continuity GND hai bÃ n ngoÃ i chÆ°a Ä‘Æ°á»£c xÃ¡c nháº­n. GPIO Revision 6 Ä‘Ã£ cáº­p nháº­t firmware nhÆ°ng chÆ°a chá»©ng minh pháº§n cá»©ng; khÃ´ng náº¡p khi cÃ²n thiáº¿u kiá»ƒm an toÃ n nguá»“n.
- OLED driver SSD1306 chá»‰ lÃ  giáº£ Ä‘á»‹nh tÆ°Æ¡ng thÃ­ch; Ä‘á»‹a chá»‰ Ä‘Æ°á»£c quÃ©t 0x3C/0x3D, controller thá»±c chá» thá»­. 5V HW-125 cáº§n xÃ¡c minh regulator vÃ  chuyá»ƒn má»©c logic. Tá»‘c Ä‘á»™ SPI ban Ä‘áº§u 4 MHz.
- gTTS staging tá»‘t hÆ¡n theo pháº£n há»“i ngÆ°á»i dÃ¹ng nhÆ°ng chÆ°a cÃ³ tá»«ng chá»¯ Ä‘Æ°á»£c duyá»‡t hoáº·c quyá»n phÃ¢n phá»‘i; gÃ³i dev khÃ´ng pháº£i gÃ³i production. Ã‚m active Piper váº«n bá»‹ Ä‘Ã¡nh giÃ¡ phÃ¡t Ã¢m khÃ´ng Ä‘áº¡t.


## 2026-12-16 â€” boot stability update

Soak Stability Test 600 giÃ¢y trÃªn COM9 PASS: 599 heartbeat liÃªn tá»¥c, uptime 1â€“599 s, khÃ´ng tháº¥y reset; 9/9 PONG; heap á»•n Ä‘á»‹nh. PSRAM firmware váº«n bÃ¡o 0 byte. Guided warm reset captures cÃ³ 0/10 lÆ°á»£t há»£p lá»‡; má»™t capture ghi counter rollback trÆ°á»›c ROM banner, má»™t capture khÃ´ng cÃ³ ROM boot. KhÃ´ng phÃ¢n loáº¡i lá»—i pháº§n cá»©ng hay firmware tá»« nhá»¯ng capture mÆ¡ há»“. Chi tiáº¿t hash/timestamp táº¡i `FLASH_RECOVERY_ANALYSIS.md`; khÃ´ng cÃ³ flash write.
Collector refinement: `tools/capture_uart_raw.ps1` now calls `DiscardInBuffer()` after opening COM9 and starts the requested duration after emitting `CAPTURE_READY`, so queued pre-capture RX bytes are excluded. Metadata records `pre_capture_rx_buffer_discarded=true` and port-open/start timestamps. This was exercised by a new 30-second raw capture. It contained only a continuing heartbeat sequence (Count 37â€“66, uptime continuing), no ROM banner/reset evidence, SHA-256 `6BFE1080D59F154D7A0024C41252BA1C9087ED97DAEB8ECCD9D922C40882B94E`; hence the reported RST action was not observable in that capture. Warm tests remain 0/10 valid. No reset has been triggered programmatically and no flash was written.

Latest verified checkpoint: docs/COLD_BOOT_RESULTS_2026-12-17.md. It records cold boot 10/10 PASS, warm reset NOT_VERIFIED, diagnostic app-only write bounds, PSRAM runtime status, and the pending upload approval gate.

## 2026-12-17 - hardware diagnostic update

BOARD_ONLY diagnostic nháº­n diá»‡n OPI PSRAM 8 MiB vÃ  PASS bÃ i readback 64 KiB. LED GPIO15 nháº¥p nhÃ¡y Ä‘á»u theo xÃ¡c nháº­n ngÆ°á»i dÃ¹ng; test Ä‘Ã£ dá»«ng Ä‘Ãºng cÃ¡ch. SÃ¡u nÃºt Braille Ä‘Æ°á»£c ngÆ°á»i dÃ¹ng xÃ¡c nháº­n hoáº¡t Ä‘á»™ng sau khi ná»‘i chung GND; capture rá»—ng trÆ°á»›c Ä‘Ã³ do thiáº¿u mass chung. KhÃ´ng cáº§n láº·p láº¡i nÃºt; láº§n kiá»ƒm tra thÃ nh cÃ´ng khÃ´ng cÃ³ raw log, 64-mask sweep chÆ°a xÃ¡c nháº­n.

Startup váº«n bÃ¡o esp_core_dump_flash: Incorrect size of core dump image: 1179011410; app tiáº¿p tá»¥c cháº¡y, nguyÃªn nhÃ¢n chÆ°a xÃ¡c Ä‘á»‹nh. Study/Practice/Submit, OLED, SD, MAX98357A, WAV vÃ  Wi-Fi chÆ°a kiá»ƒm tra. Warm reset NOT_VERIFIED; production_ready=false.

## GPIO Revision 9 checkpoint â€” 2026-12-20

Current wiring and centralized configuration: D1â€“D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRCâ†’GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1â†’GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.

## COM7 connectivity â€” 2026-12-21

CH340 COM7 hiá»‡n PnP OK/open á»•n Ä‘á»‹nh theo báº±ng chá»©ng ngÆ°á»i dÃ¹ng, nhÆ°ng `help/status` khÃ´ng nháº­n byte. Raw capture sau RST rá»—ng; driver lá»—i khi Ä‘Ã³ng SerialPort. NguyÃªn nhÃ¢n cÃ³ thá»ƒ á»Ÿ tráº¡ng thÃ¡i firmware/boot, Ä‘Æ°á»ng UART hoáº·c driver nhÆ°ng hiá»‡n chÆ°a phÃ¢n biá»‡t Ä‘Æ°á»£c. KhÃ´ng coi COM enumeration lÃ  chip communication. Warm reset NOT_VERIFIED; cáº§n capture boot output cÃ³ byte hoáº·c ROM Download Mode trÆ°á»›c khi app-only preflight. Collector Ä‘Ã£ báº¯t lá»—i Close nhÆ°ng chÆ°a Ä‘Æ°á»£c cháº¡y láº¡i trÃªn board.

### COM7 open failure in esptool â€” 2026-12-21

Despite PnP OK, the COM7 driver failed to open/configure for four no-reset esptool v5.3.1 read commands (WinError 31 / PermissionError 13). Cause is unresolved; could be serial-driver/device readiness or another port owner. There is no evidence yet that esptool reached the ESP32 ROM. Do not repeat the same commands until port ownership/readiness or Download Mode state changes.

## COM7 USB-UART host fault isolation â€” 2026-12-21

COM7 PnP OK nhÆ°ng passive SerialPort.Open lá»—i ERROR_GEN_FAILURE. Windows Ä‘ang gáº¯n generic Microsoft usbser v10.0.26100.2454 cho USB CDC compatible IDs; chÆ°a cÃ³ báº±ng chá»©ng Ä‘á»ƒ cÃ i/Ä‘á»•i driver. KhÃ´ng tháº¥y process serial phá»• biáº¿n, song chÆ°a kiá»ƒm tra kernel handles. CÃ³ event cÅ© 225 vá» PowerShell cháº·n ejection; process khÃ´ng cÃ²n tá»“n táº¡i. Kiá»ƒm tra board tráº§n + cÃ¡p/port/PC khÃ¡c trÆ°á»›c khi truy váº¥n ROM. Native USB cáº§n xÃ¡c nháº­n báº±ng VID 303A vÃ  open/close thá»±c táº¿. KhÃ´ng láº·p esptool tá»›i khi SerialPort má»Ÿ á»•n Ä‘á»‹nh.

## R9.2 live preflight status â€” 2026-12-21

The previous COM7 open fault is no longer blocking: user-established ROM Download Mode now communicates through COM7. Read-only live chip/flash/security/bootloader/partition/OTA checks passed. No unresolved compatibility blocker was found for app-only R9.2; the remaining gate is explicit write approval and post-write validation. Do not infer hardware acceptance from preflight.

## R9.2 runtime scope after first cold boot â€” 2026-12-21

Board-only cold boot, ROM path, R9.2 banner, flash/OPI PSRAM/heap, and help/status PASS for one trial. Long stability is NOT RUN for the new diagnostic. Peripheral validation remains outstanding; no conclusion about prior COM failures under load because all peripherals were isolated during cold boot.

## Cá»•ng an toÃ n GPIO nÃºt vÃ  R9.3 â€” 2026-12-21

NgÆ°á»i dÃ¹ng xÃ¡c nháº­n ba nÃºt chá»©c nÄƒng Ä‘ang á»Ÿ GPIO47/48/45; source R9.2/R9.3 dÃ¹ng 15/16/17. KhÃ´ng test nÃºt hoáº·c náº¡p diagnostic khi wiring chÆ°a khá»›p. GPIO45 lÃ  strapping; RGB LED GPIO48 phá»¥ thuá»™c carrier revision. Board tá»«ng nÃ³ng khi ná»‘i Ä‘áº§y Ä‘á»§ ngoáº¡i vi; chÆ°a cÃ³ Ä‘iá»‡n Ã¡p/dÃ²ng/nhiá»‡t Ä‘o Ä‘Æ°á»£c, nguyÃªn nhÃ¢n chÆ°a xÃ¡c minh. KhÃ´ng tÃ¡i hiá»‡n táº£i nÃ³ng.

## R9.3 live preflight not yet possible â€” 2026-12-21

Current enumeration contains only Bluetooth COM3â€“COM6; ESP32/CH340 COM7 is absent. Offline binary and partition checks pass, but no live chip/security/OTA state was queried. Do not flash until correct COM appears, safe bare-board conditions are verified, and the exact artifact is approved. Physical function rewiring to GPIO15/16/17 is pending confirmation.

# Open issue â€” R9.3 app-only preflight blocked

- Host snapshot gáº§n nháº¥t khÃ´ng tháº¥y ESP32/CH340; chá»‰ COM3â€“COM6 Bluetooth. Live chip/security/partition/OTA checks chÆ°a cháº¡y. ÄÃ¢y lÃ  BLOCKED do thiáº¿t bá»‹/cá»•ng khÃ´ng hiá»‡n trong snapshot, khÃ´ng pháº£i káº¿t luáº­n lá»—i board.
- NgÆ°á»i dÃ¹ng chá»n chuyá»ƒn ba nÃºt chá»©c nÄƒng vá» GPIO15/16/17; hoÃ n táº¥t Ä‘áº¥u dÃ¢y chÆ°a Ä‘Æ°á»£c xÃ¡c nháº­n. KhÃ´ng enable pins trÆ°á»›c khi xÃ¡c nháº­n.
- R9.3 artifact offline Ä‘Ã£ xÃ¡c minh, nhÆ°ng chÆ°a Ä‘Æ°á»£c flash. Náº¡p cáº§n fresh live preflight vÃ  phÃª duyá»‡t riÃªng cho Ä‘Ãºng hash/offset.
- Hiá»‡n tÆ°á»£ng nÃ³ng khi trÆ°á»›c Ä‘Ã¢y ná»‘i toÃ n bá»™ ngoáº¡i vi chÆ°a Ä‘Æ°á»£c giáº£i thÃ­ch. KhÃ´ng tÃ¡i hiá»‡n; khÃ´ng cÃ³ sá»‘ Ä‘o V/I/nhiá»‡t Ä‘á»™ nÃªn `POWER_INTEGRITY_NOT_VERIFIED`.
- ChÆ°a cÃ³ báº±ng chá»©ng R9.3 buttons + I2S Ä‘á»“ng thá»i hoáº·c R9.3 physical startup.
- COM7 PnP hiá»‡n láº¡i OK nhÆ°ng má»™t láº§n SerialPort.Close nÃ©m `A device attached to the system is not functioning`; response `help/status` khÃ´ng Ä‘Æ°á»£c lÆ°u. Live preflight táº¡m dá»«ng trÆ°á»›c ROM query. Äiá»u tra láº¡i sau khi board/peripheral Ä‘Æ°á»£c cÃ´ láº­p; khÃ´ng suy ra module lá»—i.
- After operator confirmed bare USB-only board, COM7 remained PnP OK/ProblemCode 0 but SerialPort.Open failed with Windows ERROR_GEN_FAILURE wording. Microsoft signed usbser 10.0.26100.2454 in use. Need isolate cable/host port/driver path before further UART/ROM attempts; no hardware fault established.
R9.3-USB is built and regression-tested but has not been flashed. Native USB COM10 preflight identifies ESP32-S3 and 16 MiB flash; app0-only write waits for explicit approval. Keep R9.2 and UART0 R9.3 backup artifacts intact. USB CDC application runtime and integrated button/I2S tests remain NOT RUN.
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


## OLED Integration R9.4 ? 2026-12-22

R9.4 build is prepared but not flashed. OLED controller is unverified; I2C ACK/address cannot distinguish SSD1306 from SH1106, so driver selection requires module marking/documentation. OLED power/current and physical wiring are not independently measured. Acoustic output remains DEFERRED/NOT_PASSED (I2S init/resource cleanup PASS); no further speaker troubleshooting in the OLED milestone. production_ready=false.

## OLED R9.4 I2C bus không phản hồi — 2026-12-22

Sau khi người dùng bổ sung GND chung, scan 100 kHz vẫn không thấy ACK; một lượt ghi `i2c_errors=112`, là các lỗi Wire khác address-NACK theo logic diagnostic. Mã lỗi theo từng địa chỉ không được firmware log nên chưa biết timeout hay bus-error code cụ thể. Điện áp module và dây chưa đo/xác minh độc lập. Không giả định OLED hỏng; cần kiểm tra nguồn/nhãn/continuity khi tắt toàn bộ nguồn. OLED driver, display và integration chưa chạy. `production_ready=false`.

## OLED I2C: mã lỗi đã phân loại là TIMEOUT — 2026-12-22

Cập nhật mục trước: 112 lỗi là Wire mã 5 (TIMEOUT) trên toàn bộ 112 địa chỉ. Nguyên nhân gốc vẫn NOT_VERIFIED; chờ bài phân lập A/B. R9.4 không kiểm tra kết quả `Wire.begin` và không in mã raw; cần bổ sung nếu tạo revision mới.

## OLED I2C timeout: đã hết sau khi sửa dây — 2026-12-22

0x3C ACK, 0 lỗi. Người dùng xác nhận dây đấu sai trước đó; nguồn cấp cũng đổi cùng lúc nên HW-131 chưa được loại trừ riêng. Hiển thị chờ người dùng xác nhận.
## OLED timeout tái hiện khi cấp từ HW-131 — 2026-12-22

Cấp từ ESP32 hoạt động; cấp từ HW-131 với GND chung lại TIMEOUT 112/112. Nguyên nhân NOT_VERIFIED, nghi đường 3V3 HW-131 hoặc GND rail.

## OLED timeout khi HW-131 tắt: đã giải thích — 2026-12-22

OLED mất nguồn mà SDA/SCL còn nối thì mọi địa chỉ TIMEOUT; bật HW-131 thì hết. Master Firmware cần chịu được trường hợp OLED mất nguồn mà không treo. Điện áp HW-131 chưa đo.

## Native USB lỗi sau khi nối MAX98357A — 2026-12-22

22:33 `Device Descriptor Request Failed`; 22:34 COM10 hiện OK nhưng mở cổng lỗi 31 ("A device attached to the system is not functioning") với cả esptool và collector. Flash R9.6 dừng trước khi kết nối chip, không ghi byte nào (log `20261222T153442Z_r96_write_verify.txt`). Lỗi descriptor từng xảy ra trước khi có MAX98357A, nên nguyên nhân NOT_VERIFIED: dây/ngoại vi, thứ tự cấp nguồn, cáp hoặc cổng USB.

## Master Firmware (2026-12-23)

- Kiểm tra PIN chặn vòng lặp khoảng 6,8 s, không có phản hồi trong lúc chờ.
- Chưa có chức năng đổi PIN trên thiết bị.

Cập nhật 2026-12-23: đổi PIN và đặt lại khi quên PIN đã có trong bản build `51882BC5...`, chưa thử trên board.

## Mất đường dữ liệu USB khi Master đang chạy (2026-12-23)

- Khoảng 04:37:30 log ngừng (uptime 347 s, `20261222T213202Z_master_feature_test.txt`). Windows vẫn báo COM10 OK, không có lần kết nối lại, nhưng mở cổng lỗi `0x8007001F` (3/3 lần). Người dùng xác nhận màn hình, LED, loa và nút vẫn hoạt động, máy ở HOME: chương trình không treo, chỉ mất dữ liệu USB. Cùng mã lỗi 31 đã gặp 2026-12-22 22:34. Nguyên nhân NOT_VERIFIED (cáp/cổng/đầu nối lỏng hoặc nhiễu nguồn).
- Rủi ro trong mã, chưa quan sát thấy: khi máy tính ngừng đọc, mỗi lệnh ghi Serial của core 3.3.11 có thể chờ khoảng 2 s. Cần đặt TX timeout bằng 0 cho bản kế tiếp.
- Loa thỉnh thoảng rè, người dùng nghi do kết nối kém: NOT_VERIFIED.
- Practice phát cùng file với Study nên đọc luôn đáp án: cần bộ âm thanh chỉ đọc tên chữ.

Cập nhật 2026-12-23 05:2x: lần kẹt USB thứ hai với Master (cáp mới, COM10 báo OK, mở được nhưng 0 byte). esptool `usb-reset` và `default-reset` đều `No serial data received`, chưa ghi flash. Trước đó người dùng vẫn dùng máy bình thường, nên kẹt ở kênh USB Serial/JTAG hoặc liên kết, không phải vòng lặp chính. Cách phục hồi dự kiến: cấp điện lại; dự phòng: nạp qua cổng UART COM7. Nguyên nhân NOT_VERIFIED.

Cập nhật 2026-12-23: COM10 biến mất lúc 15:48:24; cắm lại lúc 18:17 thì Windows báo `Device Descriptor Request Failed`; 19:37 hoạt động lại và nạp được bình thường. Đây là sự cố USB thứ ba, nguyên nhân NOT_VERIFIED; chưa rõ người dùng đã đổi cáp, cổng hay dây nào.

## Brownout một lần khi khởi động (phát hiện 2026-12-24, OPEN)

- Mỗi log boot từ `20261222T222145Z` (khi Wi‑Fi đã được cấu hình) đều có đúng một `Brownout detector was triggered`, rồi board tự reset và chạy tiếp. Ba log boot Master trước đó, Wi‑Fi offline, không có. Các báo cáo trước đã bỏ sót lỗi này.
- Xảy ra cả khi OLED/SD báo OK lẫn MISSING. Không thấy lặp lại trong phần còn lại của các log ngắn đó.
- Giả thuyết: dòng đỉnh khi bật Wi‑Fi làm sụt áp đường USB/3V3 (cáp, cổng USB, breadboard). Nguyên nhân NOT_VERIFIED; liên hệ với các lần mất USB cũng NOT_VERIFIED.
- Không tắt brownout detector để che lỗi. Phải xử lý trước nghiệm thu nguồn độc lập.
