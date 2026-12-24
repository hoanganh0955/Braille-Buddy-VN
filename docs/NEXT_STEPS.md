# Viá»‡c tiáº¿p theo â€” 2026-12-10

## Æ¯u tiÃªn hiá»‡n hÃ nh â€” Revision 9.2 (2026-12-20)

1. KhÃ´ng dÃ¹ng diagnostic cÅ© Ä‘ang cÃ³ trÃªn dÃ¢y R9.2. Source R9.2 Ä‘Ã£ build/test PASS; diagnostic má»›i chÆ°a náº¡p. User Ä‘Ã£ phÃª duyá»‡t cÃ³ Ä‘iá»u kiá»‡n app-only artifact SHA-256 `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`, 1,013,024 B, offset 0x10000; dá»¯ liá»‡u Ä‘áº¿n 0x107520, erase sector tá»‘i Ä‘a Ä‘áº¿n 0x108000. User hiá»‡n chÆ°a thá»ƒ vÃ o Download Mode; khÃ´ng thá»±c hiá»‡n ghi.
2. Khi user sáºµn sÃ ng: xÃ¡c minh nguá»“n USB-only an toÃ n (HW-131 +5V/VIN rá»i ESP32), phÃ¡t hiá»‡n cá»•ng thá»±c táº¡i thá»i Ä‘iá»ƒm Ä‘Ã³, vÃ o ROM Download Mode. Äá»c láº¡i chip/flash/security, partition vÃ  OTA selection; so backup/hash, bootloader DIO/80 MHz vá»›i target Core 3.3.11 DIO/OPI. Dá»«ng náº¿u lá»‡ch. KhÃ´ng dÃ¹ng `flash_args` merged/multi-image; chá»‰ app image táº¡i 0x10000, khÃ´ng ghi NVS/otadata/partition/bootloader/eFuse.
   Esptool 5.3.1 Ä‘Ã£ xÃ¡c nháº­n cÃº phÃ¡p `write-flash`; lá»‡nh dá»± kiáº¿n sau khi Ä‘Æ°á»£c duyá»‡t (khÃ´ng cháº¡y trong milestone nÃ y):
   `esptool.exe --chip esp32s3 --port <PORT_THá»°C_Táº¾> --baud 115200 --before no-reset --after no-reset write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB 0x10000 .arduino-build-diagnostics-default-psram/HardwareDiagnostics.ino.bin`.
   Sau khi ghi, chá»‰ Ä‘á»c láº¡i `[0x10000,0x107520)` vÃ  so SHA-256 vá»›i artifact; khÃ´ng cháº¡y Arduino multi-image uploader.
3. Sau khi upload Ä‘Æ°á»£c duyá»‡t, thu Serial 115200 vÃ  xÃ¡c nháº­n diagnostic in GPIO Revision 9.2. OPI PSRAM runtime Ä‘Ã£ cÃ³ PASS trÆ°á»›c Ä‘Ã³; khÃ´ng cháº¡y láº¡i test memory náº¿u khÃ´ng cÃ³ dáº¥u hiá»‡u báº¥t thÆ°á»ng. KhÃ´ng láº·p soak 600 s hoáº·c cold boot 10/10.
4. Kiá»ƒm tá»«ng ngoáº¡i vi sau khi rÃºt má»i nguá»“n trÆ°á»›c khi Ä‘á»•i dÃ¢y; khi cáº¥p USB mÃ¡y tÃ­nh, HW-131 tÃ¡ch khá»i Ä‘Æ°á»ng +5V ESP32. Báº¯t Ä‘áº§u sÃ¡u nÃºt (chá»‰ xÃ¡c minh integrated firmware, khÃ´ng láº·p xá»­ lÃ½ GND), rá»“i ba function buttons 15/16/17. Kiá»ƒm 64 mask á»Ÿ giai Ä‘oáº¡n tÃ­ch há»£p.
5. Tiáº¿p theo OLED 4/5, LED GPIO7 (chá»‰ sau khi user xÃ¡c nháº­n dÃ¢y Ä‘Ã£ chuyá»ƒn tá»« GPIO1), HW-125 SPI 9/10/11/12, MAX98357A 18/8/6 á»Ÿ Ã¢m lÆ°á»£ng tháº¥p, WAV gTTS tá»« SD, rá»“i Wi-Fi. KhÃ´ng thá»­ INMP441. Giá»¯ pronunciation gTTS HUMAN_REVIEW_PENDING vÃ  package `production_ready=false`.
6. Sau khi diagnostic ngoáº¡i vi Ä‘áº¡t yÃªu cáº§u, chuáº©n bá»‹ Master build/preflight app-only vÃ  trÃ¬nh phÆ°Æ¡ng Ã¡n náº¡p riÃªng; khÃ´ng tá»± upload.

## Sau backup vÃ  boot raw â€” 2026-12-16

1. Nháº­n má»‘c ngÆ°á»i dÃ¹ng cÃ³/khÃ´ng náº¡p `ESP32-S3 STABILITY TEST` sau log RTCWDT cÅ©. Náº¿u lá»—i cÃ²n, thu boot/runtime dÃ i hÆ¡n báº±ng `tools/capture_uart_raw.ps1`; khÃ´ng quy root cause tá»« 17 giÃ¢y á»•n Ä‘á»‹nh.
2. Báº£o quáº£n báº£n sao lÆ°u full 16 MiB vÃ  SHA á»Ÿ `FLASH_RECOVERY_ANALYSIS.md`; khÃ´ng Ä‘áº·t dump vÃ o repo/OneDrive hoáº·c cÃ´ng khai NVS. PhÃ¢n tÃ­ch app/boot offline tiáº¿p náº¿u cÃ³ báº±ng chá»©ng lá»—i má»›i.
3. ChÆ°a thay bootloader hay app: image hiá»‡n há»£p lá»‡ vÃ  boot Ä‘Æ°á»£c, module WROOM chÆ°a xÃ¡c Ä‘á»‹nh cháº¯c, Arduino Core hiá»‡n khÃ´ng cÃ³ bootloader DIO 40 MHz dá»±ng sáºµn. Náº¿u cáº§n recovery write, build image tá»‘i giáº£n tÆ°Æ¡ng thÃ­ch `default`, cÃ´ng bá»‘ hash/offset/size/sector erase vÃ  rollback tá»« backup rá»“i **xin phÃ©p ghi riÃªng**. KhÃ´ng Ä‘á»•i partition, NVS/eFuse/master. `production_ready=false`.

## COM9 ROM Download Mode â€” 2026-12-16

Manual COM10 Ä‘Ã£ Ä‘á»c chip thÃ nh cÃ´ng; sao lÆ°u Ä‘á»§ 16 MB chÆ°a xong vÃ¬ read-flash Ä‘á»©t khi Ä‘á»c dÃ i. Äang chá» chuyá»ƒn cÃ¡p sang cá»•ng COM vÃ  BOOT+RST Ä‘á»ƒ thá»­ UART0 vá»›i no-reset. Náº¿u UART0 cÅ©ng Ä‘á»c tháº¥t báº¡i, Ä‘iá»u tra USB bridge/Ä‘Æ°á»ng RX/TX/nguá»“n vÃ  chiáº¿n lÆ°á»£c backup an toÃ n; khÃ´ng coi cÃ¡c khá»‘i láº» lÃ  báº£n sao lÆ°u Ä‘áº§y Ä‘á»§.

COM9 manual read-mac/flash/security vÃ  256 KiB Ä‘Ã£ PASS; full 16 MB váº«n chÆ°a cÃ³. Thu log boot thÆ°á»ng qua COM9 Ä‘á»ƒ so vá»›i header bootloader vá»«a Ä‘á»c; sau Ä‘Ã³ chá»n chiáº¿n lÆ°á»£c sao lÆ°u á»•n Ä‘á»‹nh (Æ°u tiÃªn khÃ´ng ghi chip). ChÆ°a trÃ¬nh phÆ°Æ¡ng Ã¡n ghi phá»¥c há»“i khi chÆ°a cÃ³ backup, mÃ£ module WROOM chÃ­nh xÃ¡c vÃ  phÃ¢n tÃ­ch app.

Láº§n thu 30 giÃ¢y Ä‘áº§u Ä‘Ã£ lÆ°u kÃ½ tá»± `?` thay cho byte thÃ´ vÃ  chÆ°a cÃ³ thá»i Ä‘iá»ƒm RESET xÃ¡c nháº­n. Thu láº¡i báº±ng byte array/binary, chá» ngÆ°á»i dÃ¹ng xÃ¡c nháº­n nháº¥n RST trong cá»­a sá»•, rá»“i giáº£i mÃ£ ROM ASCII. KhÃ´ng suy luáº­n watchdog tá»« file dáº¥u `?`.

Hiá»‡n cÃ¡p á»Ÿ COM10; COM9 khÃ´ng hiá»‡n diá»‡n. Chá» ngÆ°á»i dÃ¹ng Ä‘Ã³ng Serial Monitor vÃ  thao tÃ¡c BOOT+RST trÃªn COM10, sau Ä‘Ã³ xÃ¡c nháº­n PnP cá»•ng má»›i rá»“i thá»­ read-mac/flash-id/get-security-info vá»›i no-reset. KhÃ´ng tá»± giáº£ Ä‘á»‹nh lá»—i UART tá»« phÃ©p thá»­ COM9 khi cá»•ng váº¯ng máº·t.

1. Chá» ngÆ°á»i dÃ¹ng Ä‘Ã³ng Serial Monitor, giá»¯ BOOT â†’ nháº¥n/tháº£ RST â†’ tháº£ BOOT vÃ  xÃ¡c nháº­n COM9. DÃ¹ng esptool 5.3.1 `--before no-reset --after no-reset` á»Ÿ 115200 Ä‘á»ƒ Ä‘á»c MAC, flash ID, security info; náº¿u tháº¥t báº¡i, kiá»ƒm Ä‘Æ°á»ng hostâ†’UART0 hoáº·c dÃ¹ng COM10 Ä‘Ã£ tá»«ng Ä‘á»c thÃ nh cÃ´ng.
2. Khi giao tiáº¿p thÃ nh cÃ´ng, sao lÆ°u Ä‘á»§ 16 MB flash vÃ o nÆ¡i cá»¥c bá»™ khÃ´ng Ä‘á»“ng bá»™/chia sáº», kiá»ƒm kÃ­ch thÆ°á»›c vÃ  SHA-256; phÃ¢n tÃ­ch bootloader 0x0, partition 0x8000, otadata vÃ  app image. KhÃ´ng cÃ´ng khai ná»™i dung NVS/credential.
3. Chá»‰ chuáº©n bá»‹ build phá»¥c há»“i UART0 board tráº§n sau khi xÃ¡c nháº­n module/flash mode vÃ  nguyÃªn nhÃ¢n cÃ³ báº±ng chá»©ng. TrÃ¬nh Ä‘á»‹a chá»‰/size/sector erase rá»“i xin cháº¥p thuáº­n ghi riÃªng; khÃ´ng tá»± upload, Ä‘á»•i partition, xÃ³a NVS/eFuse. `production_ready=false`.

## Sau gate partition mismatch â€” 2026-12-15

1. KhÃ´ng cháº¡y lá»‡nh Arduino upload hiá»‡n táº¡i: nÃ³ ghi báº£ng partition `esp_sr_16` lÃªn board Ä‘ang dÃ¹ng layout 1280 KiB/app. Giá»¯ NVS vÃ  dá»¯ liá»‡u khÃ¡c nguyÃªn tráº¡ng. KhÃ´ng flash master hoáº·c diagnostic khi chÆ°a cÃ³ phÆ°Æ¡ng Ã¡n tÆ°Æ¡ng thÃ­ch/dá»¯ liá»‡u.
2. Chuáº©n bá»‹ trong tÃ¡c vá»¥ tiáº¿p theo phÆ°Æ¡ng Ã¡n cá»¥ thá»ƒ: build diagnostic USB CDC theo layout hiá»‡n há»¯u vÃ  náº¡p **chá»‰ app** náº¿u kiá»ƒm chá»©ng boot/OTA/NVS vÃ  má»i vÃ¹ng ghi; hoáº·c sao lÆ°u/di trÃº Ä‘áº§y Ä‘á»§ rá»“i Ä‘á»•i partition theo cháº¥p thuáº­n riÃªng. KhÃ´ng tá»± thá»±c hiá»‡n bÆ°á»›c ghi trong checkpoint nÃ y.
3. Tiáº¿p tá»¥c kiá»ƒm máº¡ch ngoÃ i tá»«ng dÃ¢y/module Ä‘á»ƒ tÃ¬m nguyÃªn nhÃ¢n máº¥t USB; chá»‰ board tráº§n Ä‘Æ°á»£c dÃ¹ng cho pháº§n má»m cháº©n Ä‘oÃ¡n hiá»‡n táº¡i. `production_ready=false`.

## Æ¯u tiÃªn cháº·n nguá»“n 3V3â€“GND

1. Giá»¯ USB rÃºt vÃ  HW-131 táº¯t. Chá»¥p/ghi láº¡i dÃ¢y trÆ°á»›c khi thÃ¡o; rÃºt **toÃ n bá»™ jumper ngoáº¡i vi khá»i header ESP32** Ä‘á»ƒ chá»‰ cÃ²n board tráº§n, khÃ´ng lÃ m khi cÃ²n cáº¥p nguá»“n.
2. Äo láº¡i Î© giá»¯a Ä‘Ãºng chÃ¢n cÃ³ nhÃ£n 3V3 vÃ  GND trÃªn board tráº§n, giá»¯ que cháº¯c 3â€“5 giÃ¢y, bÃ¡o sá»‘ á»•n Ä‘á»‹nh vÃ  tiáº¿ng bÃ­p cÃ³ liÃªn tá»¥c hay khÃ´ng. Náº¿u váº«n xáº¥p xá»‰ 1 Î©, khÃ´ng cáº¥p nguá»“n; cáº§n kiá»ƒm board/Ä‘á»“ng há»“ trá»±c tiáº¿p. Náº¿u OL/Ä‘iá»‡n trá»Ÿ tÄƒng cao, kiá»ƒm tá»«ng dÃ¢y/module riÃªng trÆ°á»›c khi ná»‘i láº¡i.
3. Chá»‰ tiáº¿p tá»¥c Ä‘iá»u tra COM/USB, partition/NVS vÃ  diagnostic upload sau khi loáº¡i trá»« Ä‘Æ°á»ng cháº­p nguá»“n.

## Chá» phÃ©p Ä‘o rail 3,3 V â€” 2026-12-15

1. Nháº­n Ä‘iá»‡n Ã¡p DC thá»±c Ä‘o giá»¯a chÃ¢n cÃ³ nhÃ£n `3V3` vÃ  `GND` trÃªn board khi chá»‰ cáº¥p USB á»Ÿ cá»•ng USB; náº¿u nhÃ£n khÃ´ng rÃµ, nháº­n áº£nh cáº­n cáº£nh trÆ°á»›c khi chá»‰ vá»‹ trÃ­. KhÃ´ng káº¿t luáº­n tá»« Ä‘Ã¨n Ä‘á».
2. Náº¿u nguá»“n ngoÃ i khoáº£ng khuyáº¿n nghá»‹ 3,0â€“3,6 V hoáº·c khÃ´ng á»•n Ä‘á»‹nh, ngáº¯t USB vÃ  Ä‘iá»u tra nguá»“n/board trÆ°á»›c má»i lá»‡nh esptool. Náº¿u nguá»“n á»•n, tiáº¿p tá»¥c xÃ¡c minh Ä‘Æ°á»ng USB dá»¯ liá»‡u/EN/BOOT trÃªn board cá»¥ thá»ƒ vÃ  cá»•ng hiá»‡n hÃ nh; chÆ°a tá»± náº¡p.

## Sau BOOT + RESET native USB khÃ´ng hiá»‡n â€” 2026-12-15

1. Chá» áº£nh rÃµ hoáº·c mÃ£ board/nhÃ£n hai cá»•ng USB vÃ  thÃ´ng tin cÃ³ Ä‘á»“ng há»“ Ä‘o DC. XÃ¡c Ä‘á»‹nh Ä‘Ãºng pin 3V3/GND vÃ  Ä‘Æ°á»ng USB trÃªn board thá»±c trÆ°á»›c khi hÆ°á»›ng dáº«n phÃ©p Ä‘o; Ä‘Ã¨n nguá»“n khÃ´ng Ä‘á»§ xÃ¡c nháº­n chip Ä‘Æ°á»£c cáº¥p 3,3 V.
2. Sau khi tÃ¬m Ä‘Æ°á»£c Ä‘Æ°á»ng ROM giao tiáº¿p tháº­t, Ä‘á»c chip/MAC/flash/security/partition chá»‰ Ä‘á»c vÃ  so vÃ¹ng NVS vá»›i áº£nh náº¡p. ChÆ°a cÃ³ cá»•ng native hiá»‡n hÃ nh, khÃ´ng dÃ¹ng má»¥c COM10 PnP `Unknown`.
3. Chá»‰ náº¿u pre-flash PASS má»›i náº¡p HardwareDiagnostics, Serial BOARD_ONLY, help/status/test board; chÆ°a ngoáº¡i vi/master/erase/eFuse. `production_ready=false`.

## Native USB chÆ°a hiá»‡n diá»‡n â€” 2026-12-15

1. Chá» ngÆ°á»i dÃ¹ng thá»±c hiá»‡n BOOT + RESET/EN trÃªn cá»•ng USB tÃ­ch há»£p, má»™t cÃ¡p duy nháº¥t, HW-131 táº¯t. Kiá»ƒm láº¡i PnP PresentOnly, VID/PID vÃ  sá»‘ COM thá»±c (cÃ³ thá»ƒ Ä‘á»•i) trÆ°á»›c khi má»Ÿ cá»•ng; náº¿u váº«n khÃ´ng enumerating, xÃ¡c Ä‘á»‹nh model/áº£nh cá»•ng vÃ  kiá»ƒm nguá»“n/data D+/Dâˆ’ theo cÃ¡ch an toÃ n, khÃ´ng Ä‘oÃ¡n COM10.
2. Khi cÃ³ cá»•ng USB tháº­t, esptool 5.3.1 115200: chip-id, read-mac, flash-id, get-security-info vÃ  Ä‘á»c partition 0x8000 chá»‰ Ä‘á»c; so compiled `esp_sr_16`, tÃ­nh sector erase vÃ  báº£o vá»‡ NVS. Dá»«ng náº¿u báº¥t tÆ°Æ¡ng thÃ­ch/chÆ°a xÃ¡c minh.
3. Chá»‰ sau gate PASS, náº¡p riÃªng artifact diagnostic USB CDC SHA-256 `66E641181520E3D754F436C6731B194A103339724083B92DFEEFBD54BBA1B338`, khÃ´ng erase all/eFuse/master; thu Serial vÃ  cháº¡y help/status/test board, khÃ´ng `confirm` ngoáº¡i vi.

## Cháº·n ROM/COM9 â€” 2026-12-15

NgÆ°á»i dÃ¹ng Ä‘Ã£ phÃ¢n biá»‡t cá»•ng COM (COM9) vá»›i cá»•ng USB trá»±c tiáº¿p (chÆ°a cáº¯m). Äang chá» chuyá»ƒn má»™t cÃ¡p sang cá»•ng USB khi HW-131 táº¯t; sau Ä‘Ã³ kiá»ƒm PnP PresentOnly, VID/PID vÃ  cá»•ng má»›i thá»±c táº¿ trÆ°á»›c `chip-id`. KhÃ´ng coi COM10 ghost lÃ  cá»•ng Ä‘Ã£ xÃ¡c nháº­n.

1. Nháº­n nhÃ£n/áº£nh cá»•ng USB Ä‘ang cáº¯m vÃ  model board tá»« ngÆ°á»i dÃ¹ng. COM9 hiá»‡n PnP OK vÃ  má»Ÿ Ä‘Æ°á»£c nhÆ°ng esptool/Serial khÃ´ng nháº­n byte nÃ o, nÃªn cáº§n chá»©ng minh cá»•ng Ä‘Ã³ ná»‘i Ä‘Æ°á»ng ESP32 ROM; khÃ´ng tá»± thá»­ COM10 hoáº·c Ä‘á»•i dÃ¢y theo suy Ä‘oÃ¡n.
2. Sau khi xÃ¡c Ä‘á»‹nh Ä‘Ãºng cá»•ng/Ä‘Æ°á»ng ROM vÃ  ngÆ°á»i dÃ¹ng thao tÃ¡c an toÃ n, cháº¡y láº¡i `chip-id` chá»‰ Ä‘á»c; tiáº¿p Ä‘Ã³ `flash-id`, `read-flash` partition 0x8000 vÃ  Ä‘á»‘i chiáº¿u. Náº¿u chÆ°a cÃ³ chip response hoáº·c partition khÃ´ng tÆ°Æ¡ng thÃ­ch, dá»«ng trÆ°á»›c upload.
3. Chá»‰ khi toÃ n bá»™ gate PASS, náº¡p HardwareDiagnostics BOARD_ONLY báº±ng artifact Ä‘Ã£ kiá»ƒm, `EraseFlash=none`; thu Serial 115200, `help`, `status`, `test board`; chÆ°a `confirm` ngoáº¡i vi. `production_ready=false`.

## Tiáº¿p ná»‘i Phase 1 sau COM9 váº¯ng máº·t â€” 2026-12-14

1. Chá» ngÆ°á»i dÃ¹ng kiá»ƒm/cáº¯m láº¡i duy nháº¥t cÃ¡p USB data (HW-131 táº¯t, dÃ¢y ngoáº¡i vi giá»¯ nguyÃªn Ä‘Ã£ cÃ´ láº­p); xÃ¡c nháº­n COM9 hiá»‡n vÃ  cÃ³ nguá»“n. KhÃ´ng chá»n COM khÃ¡c theo suy Ä‘oÃ¡n.
2. Khi COM9 hoáº¡t Ä‘á»™ng, cháº¡y esptool `chip-id` vÃ  `flash-id` chá»‰ Ä‘á»c; xÃ¡c minh ESP32-S3 vÃ  flash 16 MB. Äá»c partition table tháº­t á»Ÿ 0x8000 (4 KiB chá»‰ Ä‘á»c), so vá»›i `.arduino-build-diagnostics/HardwareDiagnostics.ino.partitions.bin` vÃ  vá»‹ trÃ­ NVS. Dá»«ng náº¿u khÃ¡c hoáº·c cÃ³ nguy cÆ¡ ghi Ä‘Ã¨/máº¥t kháº£ nÄƒng Ä‘á»c NVS.
3. Sau khi gate 2 PASS, kiá»ƒm láº¡i hash artifact rá»“i upload **chá»‰ HardwareDiagnostics**, `EraseFlash=none`; khÃ´ng erase all/eFuse/master. Thu Serial 115200 nguyÃªn báº£n vÃ  cháº¡y `help`, `status`, `test board` (khÃ´ng `confirm` ngoáº¡i vi). Kiá»ƒm á»•n Ä‘á»‹nh boot, ghi káº¿t quáº£ tháº­t.
4. Chá»‰ náº¿u Phase 1 board PASS, hÆ°á»›ng dáº«n ngÆ°á»i dÃ¹ng Ä‘áº¥u/thá»­ nÃºt theo Revision 6, luÃ´n rÃºt USB vÃ  HW-131 trÆ°á»›c khi Ä‘á»•i dÃ¢y.

## Sau build console BOARD_ONLY â€” 2026-12-14

Build/test cuá»‘i Ä‘Ã£ hoÃ n táº¥t: diagnostic 1.011.143/3.145.728 B, RAM 48.364 B; master 1.145.859/3.145.728 B, RAM 61.428 B; host 9 C++ + 20 Python PASS. BÆ°á»›c 1 á»Ÿ danh sÃ¡ch dÆ°á»›i Ä‘Ã£ hoÃ n táº¥t trÃªn mÃ¡y; bÆ°á»›c 2 váº«n BLOCKED chá» xÃ¡c nháº­n váº­t lÃ½. Artifact SHA-256 á»Ÿ `HARDWARE_VALIDATION_REPORT.md`.

1. HoÃ n táº¥t build/test cuá»‘i cho `HardwareDiagnostics` on-demand, ghi hash artifact vÃ  sá»‘ flash/RAM; khÃ´ng cháº¡y báº¥t ká»³ lá»‡nh nÃ o trÃªn COM9 trÆ°á»›c khi an toÃ n váº­t lÃ½.
2. NgÆ°á»i dÃ¹ng rÃºt **USB vÃ  HW-131** trÆ°á»›c khi Ä‘á»•i dÃ¢y. CÃ´ láº­p board hoáº·c kiá»ƒm tá»«ng dÃ¢y Revision 6: Ä‘áº·c biá»‡t tÃ­n hiá»‡u HW-125 khi adapter khÃ´ng cáº¥p nguá»“n, logic 3,3 V, GND, nguá»“n OLED/ampli/LED vÃ  khÃ´ng ná»‘i hai rail 5V. Sau Ä‘Ã³ chá»‰ cáº¥p USB, HW-131 táº¯t; xÃ¡c nháº­n láº¡i tráº¡ng thÃ¡i.
3. Khi gate an toÃ n Ä‘áº¡t: chip-id/flash-id chá»‰ Ä‘á»c trÃªn COM9; Ä‘á»‘i chiáº¿u partition thá»±c vá»›i `esp_sr_16`, giá»¯ NVS. Chá»‰ náº¡p HardwareDiagnostics theo quyá»n Ä‘Ã£ cáº¥p náº¿u layout phÃ¹ há»£p; khÃ´ng erase all/eFuse. LÆ°u log Serial 115200.
4. GÃµ `test board`, rá»“i thá»­ tá»«ng module qua `test â€¦` vÃ  `confirm â€¦` theo `HARDWARE_TEST_GUIDE.md`; ghi PASS/FAIL/BLOCKED/NOT_TESTED/NOT_INSTALLED tá»« quan sÃ¡t tháº­t. ChÆ°a náº¡p master; cáº§n quyá»n riÃªng.

## Cháº·n hiá»‡n táº¡i cho Phase 1 pháº§n cá»©ng â€” 2026-12-14

1. ÄÃ£ xÃ¡c nháº­n báº±ng lá»i ngÆ°á»i dÃ¹ng: ESP32 chá»‰ nháº­n nguá»“n USB, HW-131 táº¯t, COM9 lÃ  cá»•ng board; nÃºt/module váº«n gáº¯n. **Chá» xÃ¡c nháº­n cÃ´ láº­p board hoáº·c kiá»ƒm Ä‘á»§ dÃ¢y/má»©c nguá»“n/GND Revision 6.** Náº¿u Ä‘á»•i dÃ¢y, rÃºt **cáº£ USB láº«n HW-131** trÆ°á»›c khi thao tÃ¡c.
2. Sau khi an toÃ n, dÃ¹ng `chip-id`/`flash-id` chá»‰ Ä‘á»c trÃªn COM9 Ä‘á»ƒ chá»©ng minh Ä‘Ãºng ESP32-S3 vÃ  cá»¡ flash; cÃ³ thá»ƒ Ä‘á»‘i chiáº¿u rÃºt/cáº¯m USB náº¿u cá»•ng thay Ä‘á»•i. Äá»c/so partition table hiá»‡n táº¡i á»Ÿ cháº¿ Ä‘á»™ read-only Ä‘á»ƒ báº£o vá»‡ NVS, rá»“i má»›i náº¡p HardwareDiagnostics vá»›i `EraseFlash=none` khi layout phÃ¹ há»£p.
3. Ghi Serial 115200 tháº­t vÃ o `hardware/diagnostics/logs/` vÃ  bÃ¡o chip/revision/flash/PSRAM/heap/reset reason. Ngoáº¡i vi chÆ°a láº¯p khÃ´ng lÃ  firmware FAIL.
4. Board-only PASS má»›i chuyá»ƒn sang thá»­ tá»«ng ngoáº¡i vi theo `HARDWARE_VALIDATION_REPORT.md`; master firmware pháº£i cÃ³ **quyá»n náº¡p riÃªng** sau diagnostics. KhÃ´ng coi ngoáº¡i vi chÆ°a láº¯p lÃ  lá»—i firmware.

## Æ¯u tiÃªn Revision 6 â€” 2026-12-12

1. XÃ¡c nháº­n dÃ¢y HW-125 CS9/MISO10/MOSI11/SCK12, thá»© tá»± ampli WS16/DIN17/BCLK18, nÃºt Há»c6/Luyá»‡n7/Gá»­i8 vÃ  LED15 Ä‘Ã£ láº¯p hay chÆ°a. Kiá»ƒm regulator/chuyá»ƒn má»©c HW-125, GND tá»«ng bÃ n ngoÃ i, khÃ´ng ghÃ©p hai rail 5V.
2. Khi build diagnostic vÃ  host test PASS, xÃ¡c Ä‘á»‹nh COM tháº­t, xin phÃ©p náº¡p diagnostic rá»“i ghi log Serial vÃ o `hardware/diagnostics/logs/`; cháº¡y board â†’ 9 nÃºt/64 mask â†’ OLED â†’ SD â†’ Ã¢m thanh má»©c tháº¥p â†’ NVS/Wi-Fi. Chá»‰ sau diagnostic PASS má»›i thá»­ master.
3. GÃ³i `sdcard_gtts_dev/` chá»‰ phá»¥c vá»¥ thá»­ ná»™i bá»™; nghe duyá»‡t 29 chá»¯ vÃ  44 lá»i cÃ²n láº¡i, kiá»ƒm quyá»n phÃ¢n phá»‘i trÆ°á»›c báº¥t ká»³ promotion active. GiÃ¡o viÃªn duyá»‡t ná»™i dung Braille riÃªng. KhÃ´ng báº­t `production_ready` báº±ng build hoáº·c checksum.

CÃ¡c dÃ²ng cÅ© bÃªn dÆ°á»›i lÃ  lá»‹ch sá»­; thay GPIO48 báº±ng báº£ng Revision 6 trong `HARDWARE_SETUP.md`.

Äá»c `SESSION_HANDOFF.md` Ä‘á»ƒ xem file, phá»¥ thuá»™c, Ä‘iá»u kiá»‡n cháº¥p nháº­n vÃ  lá»‡nh kiá»ƒm thá»­. Tráº¡ng thÃ¡i dÆ°á»›i Ä‘Ã¢y Ä‘Æ°á»£c Ä‘á»‘i chiáº¿u mÃ£ nguá»“n sau build 1.145.791 B flash / 61.428 B RAM, 9 C++ + 18 Python + 7 backend pytest PASS; khÃ´ng cÃ³ nghiá»‡m thu pháº§n cá»©ng.

1. **Chá» ngÆ°á»i dÃ¹ng nghe chá»n phÃ¡t Ã¢m gTTS:** má»Ÿ `audio_diagnostics/gtts/reports/review.html`, ghi lá»±a chá»n cho 29 chá»¯ á»Ÿ `ALPHABET_PRONUNCIATION_REVIEW.md`; nghe tiáº¿p 44 lá»i khÃ¡c trong staging. `assets/audio_work/gtts_stage/` cÃ³ 73 WAV há»£p lá»‡ vá» Ä‘á»‹nh dáº¡ng nhÆ°ng chÆ°a Ä‘Æ°á»£c duyá»‡t. XÃ¡c minh quyá»n phÃ¢n phá»‘i gTTS. KhÃ´ng thay `assets/audio_sd/` hoáº·c `sdcard/` khi chÆ°a duyá»‡t.
2. **Chá» giÃ¡o viÃªn/chuyÃªn gia Braille:** phÃª duyá»‡t 29 chá»¯, 5 dáº¥u vÃ  quy táº¯c liÃªn quan tá»« `SOURCE_VERIFIED` lÃªn `INSTRUCTOR_APPROVED` cÃ³ ngÆ°á»i/ngÃ y. KhÃ´ng báº­t production content chá»‰ dá»±a vÃ o PDF/validator.
3. **Tiáº¿p tá»¥c pháº§n máº¡ng Ä‘á»™c láº­p Ã¢m thanh:** firmware Ä‘Ã£ cÃ³ provisioning USB sau PIN vÃ  HTTPS Ä‘á»“ng bá»™ **sá»‘** tin chÆ°a Ä‘á»c qua `/v1/inbox/unread-count`; cáº§n cá»©ng hÃ³a NVS/USB/TLS, Ä‘á»“ng bá»™ contact vÃ  inbox body theo cursor/ACK, giá»¯ dá»¯ liá»‡u riÃªng tÆ° sau ranh giá»›i PIN. KhÃ´ng dÃ¹ng `/health` public lÃ m báº±ng chá»©ng device authentication.
4. **HoÃ n thiá»‡n gá»­i tin báº±ng nÃºt:** chá»n contact, Ä‘á»c láº¡i báº£n nhÃ¡p, xÃ¡c nháº­n ngÆ°á»i nháº­n/ná»™i dung, lÆ°u idempotency vÃ  xá»­ lÃ½ `UNKNOWN` khÃ´ng gá»­i láº¡i mÃ¹. Backend FastAPI/SQLite/mock Ä‘Ã£ cÃ³ API ná»n; firmware chÆ°a gá»­i/nháº­n tin end-to-end.
5. **Zalo OA tháº­t, AI vÃ  TTS Ä‘á»™ng:** cáº§n tÃ i liá»‡u API OA hiá»‡n hÃ nh/credentials, provider TTS Ä‘Æ°á»£c phÃ©p vÃ  cÃ¡c test xÃ¡c nháº­n; mock khÃ´ng pháº£i OA thá»±c. AI chá»‰ Ä‘á» xuáº¥t, khÃ´ng tá»± gá»­i. INMP441/wake/STT/voice command Ä‘á»ƒ sau khi cÃ³ mic.
6. **Nghiá»‡m thu board Ä‘á»™c láº­p:** chá»‰ khi Ä‘Æ°á»£c phÃ©p flash, kiá»ƒm GPIO48, 9 nÃºt/64 mask, SD SPI, 5 WAV, OLED/LED, PSRAM, PIN/NVS/reboot lockout, Wi-Fi/TLS, brownout vÃ  nguá»“n pin. Ghi sá»‘ Ä‘o tháº­t; Wokwi/build/host khÃ´ng thay tháº¿ bÆ°á»›c nÃ y.

Giá»¯ `legacy/` nguyÃªn byte, khÃ´ng flash, khÃ´ng deploy public, khÃ´ng format tháº» tháº­t. `sdcard/manifest.json` váº«n `production_ready=false`.

## Cáº­p nháº­t 2026-12-16

1. Giá»¯ nguyÃªn cáº¥u hÃ¬nh/nguá»“n vÃ  hoÃ n thÃ nh chuá»—i 10 warm RST cÃ³ capture riÃªng. Chá» `CAPTURE_READY` rá»“i nháº¥n-tháº£ RST Ä‘Ãºng má»™t láº§n trong capture; má»—i lÆ°á»£t cáº§n má»™t ROM banner, má»™t startup app, reset reason vÃ  heartbeat Ä‘áº§u tiÃªn. Dá»«ng vÃ  giá»¯ raw log náº¿u counter rollback khÃ´ng cÃ³ ROM banner. Hiá»‡n 0/10 lÆ°á»£t há»£p lá»‡.
2. Sau khi warm tests Ä‘áº¡t hoáº·c Ä‘Æ°á»£c phÃ¢n tÃ­ch, thá»±c hiá»‡n 10 cold power cycle: ngáº¯t USB nguá»“n duy nháº¥t 10 giÃ¢y, cáº¯m láº¡i, capture tá»«ng lÆ°á»£t. KhÃ´ng cÃ³ ngoáº¡i vi/nguá»“n HW-131.
3. So sÃ¡nh nguá»“n/cÃ¡p/cá»•ng, flash init, clock vÃ  PSRAM chá»‰ khi cÃ³ boot fail láº·p láº¡i; khÃ´ng ghi flash vÃ  khÃ´ng káº¿t luáº­n do bootloader.
4. Chá»‰ sau baseline boot á»•n Ä‘á»‹nh má»›i chuáº©n bá»‹ BOARD_ONLY build tÆ°Æ¡ng thÃ­ch partition `default.csv`; trÃ¬nh offset, image size, sector erase vÃ  rollback trÆ°á»›c khi xin phÃ©p ghi riÃªng.
Collector note (2026-12-16): raw capture tool now flushes buffered RX before `CAPTURE_READY` and starts its timer afterward. A controlled 30 s capture following a reported RST still showed uninterrupted Count 37â€“66, no ROM banner. Do not count this as a reset result; verify button/action timing before next run.

Latest verified checkpoint: docs/COLD_BOOT_RESULTS_2026-12-17.md. It records cold boot 10/10 PASS, warm reset NOT_VERIFIED, diagnostic app-only write bounds, PSRAM runtime status, and the pending upload approval gate.

NgÆ°á»i dÃ¹ng Ä‘Ã£ phÃª duyá»‡t app-only náº¡p diagnostic. BÆ°á»›c káº¿ tiáº¿p: sau khi ngÆ°á»i dÃ¹ng vÃ o ROM Download Mode thá»§ cÃ´ng, cháº¡y chip-id/flash-id/security query chá»‰ Ä‘á»c trÃªn COM9; náº¿u Ä‘áº¡t, xÃ¡c minh láº¡i artifact/partition/OTA/rollback rá»“i ghi Ä‘Ãºng vÃ¹ng app0 Ä‘Ã£ duyá»‡t, readback/hash, reboot vÃ  thu log BOARD_ONLY. Náº¿u preflight ROM tháº¥t báº¡i thÃ¬ dá»«ng trÆ°á»›c write.

## Tiáº¿p tá»¥c tá»« checkpoint BOARD_ONLY â€” 2026-12-17

1. LED GPIO15 PASS; khÃ´ng láº·p láº¡i.
2. SÃ¡u nÃºt Braille basic PASS theo xÃ¡c nháº­n ngÆ°á»i dÃ¹ng sau khi ná»‘i GND chung; khÃ´ng kiá»ƒm tra láº¡i. BÃ i sweep 64 mask chÆ°a Ä‘Æ°á»£c xÃ¡c nháº­n.
3. Kiá»ƒm tra riÃªng ba nÃºt Study/Practice/Submit GPIO6/7/8; sau Ä‘Ã³ cÃ³ thá»ƒ cháº¡y 64 mask náº¿u ngÆ°á»i dÃ¹ng muá»‘n vÃ  cÃ¡c nÃºt liÃªn quan Ä‘Ã£ Ä‘Æ°á»£c ná»‘i.
4. Tiáº¿p tá»¥c ngoáº¡i vi tá»«ng nhÃ³m: OLED (I2C scan trÆ°á»›c init), HW-125 SD SPI 4 MHz, MAX98357A tone Ã¢m lÆ°á»£ng tháº¥p, WAV tá»« sdcard_gtts_dev, rá»“i Wi-Fi. Ngáº¯t nguá»“n trÆ°á»›c má»—i láº§n thay dÃ¢y.
5. Äiá»u tra warning core-dump image sai kÃ­ch thÆ°á»›c báº±ng kiá»ƒm tra chá»‰ Ä‘á»c trÆ°á»›c; khÃ´ng erase flash/partition. Warm reset NOT_VERIFIED; INMP441 chÆ°a láº¯p; khÃ´ng náº¡p master firmware. production_ready=false.

## Thá»© tá»± kiá»ƒm thá»­ tiáº¿p theo â€” checkpoint 2026-12-17

1. HoÃ n táº¥t Study/Practice/Submit GPIO6/7/8 sau khi ngÆ°á»i dÃ¹ng xÃ¡c nháº­n wiring; sÃ¡u nÃºt Braille khÃ´ng kiá»ƒm tra láº¡i.
2. OLED SSD1306-compatible: quÃ©t I2C trÆ°á»›c init, chá»‰ tiáº¿p tá»¥c khi ACK vÃ  Ä‘iá»‡n Ã¡p module an toÃ n.
3. HW-125 microSD: xÃ¡c minh VCC/logic trÆ°á»›c khi cáº¥p; mount, manifest, WAV tá»“n táº¡i vÃ  Ä‘á»c file.
4. MAX98357A: sau khi xÃ¡c minh cáº¥p nguá»“n/loa, phÃ¡t tone má»©c tháº¥p; káº¿ Ä‘áº¿n phÃ¡t WAV gTTS tá»« microSD.
5. Wi-Fi rá»“i HTTPS backend: chá»‰ dÃ¹ng credential riÃªng Ä‘Æ°á»£c provisioning; khÃ´ng TLS insecure.
6. Sweep 64 mask Ä‘á»ƒ kiá»ƒm thá»­ tÃ­ch há»£p; PSRAM Ä‘Ã£ PASS, khÃ´ng láº·p.
7. Sau khi ngoáº¡i vi Ä‘áº¡t yÃªu cáº§u, chuáº©n bá»‹ phÆ°Æ¡ng Ã¡n build/náº¡p Master Firmware, trÃ¬nh offsets/erase/rollback vÃ  xin phÃª duyá»‡t riÃªng. KhÃ´ng ghi flash khi chÆ°a Ä‘Æ°á»£c duyá»‡t; khÃ´ng náº¡p master á»Ÿ checkpoint hiá»‡n táº¡i.
## GPIO Revision 9 checkpoint â€” 2026-12-20

Current wiring and centralized configuration: D1â€“D6 GPIO 38/39/40/41/42/2; Study/Practice/Submit 15/16/17; OLED SDA/SCL 4/5; SPI SD CS/SCK/MOSI/MISO 9/10/11/12 at 4 MHz; MAX98357A DIN/BCLK/LRC 18/8/3; status LED 1. INMP441 removed. Source: firmware/BrailleConfig.h. Master Firmware and HardwareDiagnostics consume bb::pins; Wokwi diagram/generator, BOM and hardware guide updated. GPIO3 strap/JTAG-select risk is documented, recommend LRCâ†’GPIO6. GPIO38 may drive onboard RGB on some board revisions; if confirmed, recommend Dot1â†’GPIO7. Keep requested wiring in code until an approved wiring decision.

Builds: Master Arduino ESP32 Core 3.3.11 PASS, 1,145,883/3,145,728 B app, 61,428 B global RAM; app bin 1,146,032 B, SHA-256 7776754770C4EF88B6B6807663522C4FF4D11688AEA5B2A692FF535A12FBA584. HardwareDiagnostics default.csv, DIO/OPI PASS, 1,012,951/1,310,720 B app, 48,364 B RAM; app bin 1,013,104 B, SHA-256 D7EDFE56B92137603F301F42F2F16C5E935CD5D8198F5FE2F8E0EB49530CE8D8. Diagnostic is built, NOT uploaded. Host regression: 10 C++ executables + 25 Python tests PASS; backend pytest 7 PASS, one Starlette/httpx deprecation warning; dataset, audio and SD validators PASS.

Hardware distinction: currently installed firmware is diagnostic Revision 6. User-confirmed LED GPIO15 and six button operation are prior Revision 6 results and do not validate R9 GPIO1/new dot pins. OPI PSRAM 8 MiB and 64 KiB readback PASS previously; do not repeat for a GPIO-only change. Function buttons R9, OLED, SD, MAX, WAV, Wi-Fi/HTTPS R9 and 64-mask integration remain NOT_TESTED. Warm reset NOT_VERIFIED. Stability Test soak 600 seconds and cold boot 10/10 remain PASS for the earlier Stability Test firmware.

Next: identify actual board revision/RGB and MAX breakout; verify HW-131 output rail and avoid simultaneous external 5V and USB VBUS unless board power-path is confirmed. Recheck app-only preflight/hash/partition/OTA/rollback for the new R9 diagnostic, present exact write bounds and wait for separate upload approval. Then test function buttons, OLED, SD, low-volume MAX tone, WAV, Wi-Fi; 64 masks at integration. HTTPS requires secure provisioning and Master firmware after separate approval. No flash/NVS/bootloader/partition/eFuse modifications this milestone. Preserve legacy and gTTS assets. production_ready=false.


Diagnostic R9 app-only boundary for future review (not executed): app0 starts at 0x10000; image length 1,013,104 B (0xF7570); payload end exclusive 0x107570; maximum 4 KiB sector erase end exclusive 0x108000. This lies within the previously verified app0 partition, but the old upload authorization was tied to a different artifact/hash. Recheck chip, partition/OTA metadata, hash and rollback immediately before any new write and obtain explicit approval for this exact R9 artifact. Never upload the merged 16 MiB image.

## Tiáº¿p tá»¥c tá»« COM7 â€” 2026-12-21

1. KhÃ´ng láº·p probe khÃ´ng cÃ³ má»¥c tiÃªu. Khi tiáº¿p tá»¥c, má»Ÿ collector Ä‘Ã£ vÃ¡ vá»›i COM7, DTR/RTS off, trÆ°á»›c tiÃªn thu boot output thá»¥ Ä‘á»™ng; náº¿u khÃ´ng byte, hÆ°á»›ng dáº«n vÃ o ROM Download Mode thá»§ cÃ´ng rá»“i xÃ¡c nháº­n COM thá»±c táº¿. KhÃ´ng cháº¡y peripheral command khi chÆ°a rÃµ firmware Ä‘ang cháº¡y.
2. Sau khi cÃ³ giao tiáº¿p, cháº¡y fresh read-only chip/flash/security, Ä‘á»c partition/OTA vÃ  Ä‘á»‘i chiáº¿u backup; dá»«ng náº¿u khÃ´ng thá»ƒ xÃ¡c minh. Kiá»ƒm láº¡i diagnostic hash `B94D6E938673B4EC04D0F03CDDCB5AA3AF9A7EF3F50C47C629AF7DB0AD5FAAEC`, kÃ­ch thÆ°á»›c 1,013,024 B, rá»“i trÃ¬nh láº¡i app-only bounds/rollback vÃ  chá» phÃª duyá»‡t trÆ°á»›c khi ghi.
3. Sau khi diagnostic R9.2 Ä‘Æ°á»£c náº¡p vÃ  log BOARD_ONLY Ä‘áº¡t, lÃ m PSRAM chá»‰ náº¿u log má»›i cÃ³ báº¥t thÆ°á»ng (Ä‘Ã£ PASS trÆ°á»›c Ä‘Ã³); rá»“i theo thá»© tá»± tá»«ng nhÃ³m: LED7 (xÃ¡c nháº­n dÃ¢y), Study/Practice/Submit, OLED, SD, tone I2S, WAV, D1â€“D6 vÃ  sweep 64 mask, Wi-Fi. Ngáº¯t nguá»“n trÆ°á»›c Ä‘á»•i dÃ¢y; USB vÃ  HW-131 khÃ´ng Ä‘á»“ng thá»i cáº¥p +5 V.
4. HTTPS/backend tÃ­ch há»£p cáº§n Master firmware vÃ  provisioning; chá»‰ chuáº©n bá»‹ app-only plan sau khi diagnostic ngoáº¡i vi Ä‘áº¡t vÃ  cÃ³ phÃª duyá»‡t riÃªng. KhÃ´ng upload Master lÃºc nÃ y.
5. Cháº¡y backend/firmware regression khi source tÆ°Æ¡ng á»©ng Ä‘á»•i; audio gTTS staging giá»¯ nguyÃªn, khÃ´ng promote trÆ°á»›c human pronunciation/license review.

### COM7 access blocker â€” 2026-12-21

Before any further preflight, close any Serial Monitor/terminal and ensure no other process owns COM7. Then re-enter ROM Download Mode manually with HW-131 not feeding board VIN and the established isolated setup; re-enumerate ports because assignment can change. Retry only after confirming the actual CH340 port, using esptool no-reset. If Windows still returns device-not-functioning on open, stop host retries and resolve cable/USB-UART/driver/board connection without writes. Do not infer mode from the white RGB LED. Once read-only sync works, inspect chip/security/flash and partitions/OTA; re-hash R9.2 artifact and present app-only scope, rollback, then wait for explicit upload authorization.

## PhÃ¢n láº­p USB-UART trÆ°á»›c ROM â€” 2026-12-21

KhÃ´ng thá»­ BOOT+RST hoáº·c esptool khi SerialPort.Open cÃ²n ERROR_GEN_FAILURE. NgÆ°á»i dÃ¹ng thá»±c hiá»‡n theo thá»© tá»±, má»—i láº§n chá»‰ Ä‘á»•i má»™t biáº¿n vÃ  khi board Ä‘Ã£ rÃºt nguá»“n: (1) board tráº§n, cÃ¹ng cÃ¡p data, cáº¯m trá»±c tiáº¿p vÃ o cá»•ng USB PC khÃ¡c, khÃ´ng hub; (2) giá»¯ cÃ¹ng cá»•ng, thá»­ cÃ¡p USB data khÃ¡c; (3) thá»­ board+cÃ¡p trÃªn mÃ¡y tÃ­nh khÃ¡c. Ghi VID/PID/COM, PnP status vÃ  thá»­ má»Ÿ/Ä‘Ã³ng serial 10 lÆ°á»£t á»Ÿ 115200, DTR/RTS off, khÃ´ng gá»­i dá»¯ liá»‡u. Náº¿u open á»•n Ä‘á»‹nh thÃ¬ vÃ o Download Mode vÃ  cháº¡y truy váº¥n chá»‰ Ä‘á»c. KhÃ´ng cÃ i driver hoáº·c sá»­a registry theo phá»ng Ä‘oÃ¡n.

Native USB: chá»‰ cÃ¢n nháº¯c thay COM náº¿u board tráº§n trÃªn cá»•ng USB tÃ­ch há»£p hiá»‡n thÃ nh thiáº¿t bá»‹ Espressif VID 303A, COM tÆ°Æ¡ng á»©ng má»Ÿ/Ä‘Ã³ng á»•n Ä‘á»‹nh; lÆ°u evidence riÃªng. KhÃ´ng suy luáº­n tá»« Ä‘Ã¨n RGB tráº¯ng.

## R9.2 preflight passed; awaiting exact app-only approval â€” 2026-12-21

All live read-only checks passed. Present the exact `write-flash` command and ranges to the user. Do not run it until explicit approval. If approved, recheck artifact hash immediately before the command; use COM7 with no-reset before/after and only address 0x10000 for the diagnostic binary. Then run `verify-flash` on the same range, do not reset through esptool, and ask user to tap RST without BOOT to start BOARD_ONLY diagnostic. Capture UART and confirm BOARD_ONLY before any peripheral test. If app fails, collect evidence and propose app0-only rollback; do not execute rollback without authorization.

## Post-write checkpoint â€” 2026-12-21

R9.2 app-only write and independent readback verification passed. Board is still in Download Mode because `--after no-reset` was used. Wait for user to press/release RST without BOOT; then capture COM7 at 115200 without toggling DTR/RTS. Verify diagnostic banner/revision/BOARD_ONLY, flash/PSRAM/heap/reset reason and absence of auto peripheral initialization. If no boot output or reset, stop and preserve raw evidence; do not rollback automatically. Only after stable BOARD_ONLY boot proceed with one peripheral group at a time.

The first post-write capture expired with 0 bytes and no confirmed operator RST within the capture window. Re-open a 60 s COM7 capture first, notify operator at CAPTURE_READY, then have them press/release RST once. Assess only from actual UART bytes. Do not treat the expired empty capture as firmware failure.

## R9.2 BOARD_ONLY cold boot PASS â€” next hardware work

One successful cold boot is verified; ROM/app/BOARD_ONLY/help/status and flash/PSRAM/heap/reset info were captured. Keep HW-131 off and all peripherals isolated while arranging the next test. Proceed one group at a time only after unplugging USB before wiring changes: confirm LED moved to GPIO7 (1 kÎ©, cathode GND), then test LED; function buttons GPIO15/16/17; OLED SDA4/SCL5; SD HW-125 CS9/SCK10/MOSI11/MISO12; MAX98357A DIN18/BCLK8/LRCK6 at low volume; WAV from SD; then Wi-Fi. After each group, reconnect power and check COM7 serial/status; stop on port loss or boot instability. Six dots have prior same-pin evidence but verify in integrated R9.2 buttons test; do not repeat GND troubleshooting. Full 64 masks remain integration test. Avoid re-running OPI PSRAM stress and 600 s soak absent anomaly.

## Tiáº¿p tá»¥c R9.3 button/I2S

1. NgÆ°á»i dÃ¹ng xÃ¡c nháº­n Study/Practice/Submit Ä‘ang á»Ÿ GPIO47/48/45. R9.3/R9.2 dÃ¹ng 15/16/17; hiá»‡n giá»¯ test nÃºt vÃ  flash á»Ÿ tráº¡ng thÃ¡i BLOCKED. TrÆ°á»›c khi sá»­a dÃ¢y pháº£i ngáº¯t má»i nguá»“n. KhÃ´ng Ä‘á»•i source GPIO.
2. Khi dÃ¢y Ä‘Ã£ khá»›p R9.2, xÃ¡c minh 9 nÃºt lÃ  tiáº¿p Ä‘iá»ƒm khÃ´ vá» GND chung; MAX98357A DIN/BCLK/LRC=18/8/6; loa ná»‘i SPK+/SPKâˆ’; nguá»“n ampli vÃ  HW-131 cÃ¡ch ly +5V khi PC USB cáº¥p ESP32. KhÃ´ng tÃ¡i táº¡o cáº¥u hÃ¬nh tá»«ng gÃ¢y nÃ³ng.
3. Sau Ä‘Ã³ lÃ m live preflight COM/chip/partition/OTA/hash vÃ  xin phÃª duyá»‡t app-only R9.3: SHA ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF, 349,968 B, offset 0x10000, data end 0x65710, sector envelope end-exclusive 0x66000, app0 end 0x150000.
4. Sau upload/readback Ä‘Æ°á»£c duyá»‡t má»›i thá»±c hiá»‡n A idle, B buttons, C tone 440/880 ngáº¯n vá»›i input Ä‘á»“ng thá»i, D thá»i lÆ°á»£ng tÄƒng dáº§n, E stop/re-init. Dá»«ng ngay khi nÃ³ng báº¥t thÆ°á»ng, máº¥t COM hoáº·c reset. KhÃ´ng láº·p soak/cold boot/PSRAM lá»‹ch sá»­.

## R9.3 live preflight pending

Offline artifact hash/bounds and partition snapshot match are PASS. Current host does not see ESP32/CH340; only Bluetooth COM3â€“COM6. No live preflight, reset or write occurred. User selected function keys 15/16/17; wait for physical rewiring confirmation. Because of the reported heating, use bare board for serial preflight/flash, HW-131 off, and do not run load until power/wiring safe. After actual ESP COM appears, use manual ROM mode and esptool before no-reset / after no-reset for read-only identity/security/partition/OTA checks. Then request a separate exact R9.3 write approval. Do not rebuild or repeat historical stability tests.

# Tiáº¿p theo â€” R9.3 buttons + I2S

1. NgÆ°á»i dÃ¹ng hoÃ n táº¥t viá»‡c chuyá»ƒn Study/Practice/Submit sang GPIO15/16/17 khi má»i nguá»“n Ä‘Ã£ ngáº¯t; giá»¯ dots 39/40/41/42/2/1 vÃ  I2S 18/8/6. Chá»‰ board tráº§n Ä‘Æ°á»£c cáº¥p USB á»Ÿ bÆ°á»›c preflight; HW-131 táº¯t vÃ  Ä‘Æ°á»ng dÆ°Æ¡ng cÃ¡ch ly.
2. Khi cáº¯m USB-UART, xÃ¡c minh cá»•ng COM thá»±c táº¿ (khÃ´ng máº·c Ä‘á»‹nh COM7). Náº¿u cá»•ng khÃ´ng hiá»‡n, dá»«ng vÃ  ghi BLOCKED, khÃ´ng láº·p lá»‡nh esptool.
3. Vá»›i cá»•ng á»•n Ä‘á»‹nh, lÃ m live preflight no-reset: chip/MAC/flash/security, partition vÃ  OTA; xÃ¡c minh láº¡i artifact 349,968 B, SHA-256 `ED057AE25E581E07C634DB83170A338D56EB8AD2181DEA375497D83ECE2716AF`, app0 bounds vÃ  rollback. Artifact hiá»‡n chÆ°a Ä‘Æ°á»£c náº¡p.
4. TrÃ¬nh Ä‘Ãºng lá»‡nh app-only R9.3 vÃ  sector envelope `[0x10000,0x66000)` Ä‘á»ƒ xin phÃª duyá»‡t riÃªng. KhÃ´ng ghi trÆ°á»›c khi ngÆ°á»i dÃ¹ng phÃª duyá»‡t.
5. Sau khi náº¡p vÃ  readback hash PASS, boot BOARD_ONLY; chá»‰ sau xÃ¡c nháº­n an toÃ n dÃ¢y/nguá»“n má»›i thá»­ connected-idle, buttons, rá»“i buttons + I2S theo `docs/BUTTON_I2S_INTEGRATION_REPORT.md`. Dá»«ng ngay khi nÃ³ng báº¥t thÆ°á»ng/máº¥t COM/brownout.

KhÃ´ng láº·p soak 600 s, cold boot lá»‹ch sá»­, PSRAM, LED hoáº·c button troubleshooting Ä‘Ã£ PASS trá»« khi cÃ³ thay Ä‘á»•i liÃªn quan. OLED, SD, WAV deployment vÃ  Wi-Fi chÆ°a thuá»™c giai Ä‘oáº¡n nÃ y.
## R9.3 app-only approval checkpoint

Live preflight through COM10 passed. The exact command proposal is to write only `.arduino-build-integration-r93/IntegrationDiagnosticsR93.ino.bin` at `0x10000`, with `--flash-mode keep --flash-freq keep --flash-size keep`; payload ends `0x65710`, sector erase envelope ends `0x66000`. This replaces currently selected app0; no rollback is automatic. Wait for user approval. Then write and perform independent readback/hash verification only; leave ROM mode until user is instructed to reset. After BOARD_ONLY is confirmed, power down before reconnecting buttons/I2S and run the R9.3 integration plan.
## Immediate next action after R9.3 write

Wait for the operator to press/release RST once (not BOOT). Capture COM10 output and verify R9.3 banner, BOARD_ONLY, GPIO 9.2 pins, flash/PSRAM/heap/reset telemetry, and no peripheral initialization. If boot is not confirmed, preserve logs and present diagnostics; do not rollback automatically. If BOARD_ONLY passes, power off before reconnecting the six Braille buttons, function buttons GPIO15/16/17, and MAX98357A DIN18/BCLK8/LRC6. Check safe wiring/one power source before connection, then follow the button+I2S integration procedure. Do not repeat baseline cold boot/soak/PSRAM tests.
## R9.3 application console routing

Inspected `.arduino-build-integration-r93/compile_commands.json` and Arduino ESP32 Core 3.3.11 `HardwareSerial.h`: build defines `ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=0`; Core maps `Serial` to `Serial0`/UART0 when CDC-on-boot is zero. Therefore the native USB COM10 ROM/download endpoint is not expected to carry R9.3 application `Serial` output. Do not treat an empty COM10 application capture as boot failure. To verify banner/BOARD_ONLY, collect UART0 through the boardâ€™s USB-UART connector. With peripherals still isolated and one supply only, switch cable while power is disconnected; then identify the actual COM and test it once. CAPTURE_READY/RST is deferred until the UART0 collector can open the port.
## R9.3-USB app-only approval pending

R9.3-USB build and host tests pass. Do not use the UART0 artifact for Native USB testing. If approved, target `hardware/diagnostics/artifacts/IntegrationDiagnosticsR93_USB.bin` (366,272 B, SHA-256 `9B364F682AF87E0213FFDB5404342CF2A25E50FAA355DADE8B765A3827D1EF7C`) at 0x10000; payload end 0x696C0, sector erase envelope `[0x10000,0x6A000)`, app0 ends 0x150000. COM10 Native USB and live chip query are present. After approval, do write/verify only, keep no-reset, then capture R9.3-USB startup over Native USB. No master firmware or peripheral test before BOARD_ONLY confirmation.
R9.3-USB live preflight is ready for approval: COM10 Native USB PnP OK, chip/security/flash verified; current artifact hash/size and app0 bounds validated. One no-stub flash-id failed but stub-based query succeeded; log records both. The next action is user approval of exact R9.3-USB write command only. After approval, app-only write at 0x10000, erase envelope through 0x6A000, independent verify-flash. Keep no-reset, then prepare Native USB capture and request RST. Do not reconnect peripherals before BOARD_ONLY verification.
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


## Latest I2S troubleshooting checkpoint (2026-12-22)

The direct-ESP32-5V VIN trial did not produce audible 440/880 Hz tones, despite I2S init and writes completing with zero driver errors. Keep current no-audio result; do not repeat tones or raise amplitude until breakout SD_MODE/default circuitry is identified. Obtain exact MAX98357A breakout model or clear photos of both sides (handle only while power is disconnected). If a meter reading is available, measure VIN-to-GND at breakout during powered idle/test without moving probes onto adjacent pins; otherwise mark power voltage NOT_VERIFIED. R9.3 now returned to BOARD_ONLY with I2S/buttons off. Do not proceed to button-during-tone or 5/10-minute stability until audible output is understood. Keep `production_ready=false`.


## OLED Integration next steps ? R9.4-USB

1. R9.4-USB is built and host-tested but not flashed. No further board-only soak or PSRAM stress is needed.
2. Disconnect board USB before changing any wiring; isolate MAX98357A. Confirm 9 buttons, OLED VDD 3V3, SDA4/SCL5 and common GND. Keep HW-131 out of the ESP32 5V path during USB power.
3. Perform live Native USB read-only preflight and verify artifact hash/bounds; present exact app-only write for separate approval.
4. After approved write/verify/boot: `status`, `health`, `scan i2c`; only proceed if ACK at 0x3C/0x3D. Determine controller from module marking/docs, then `oled type ...`, enable/confirm, test/text/invert/live.
5. Test buttons+OLED 1 minute, then 5 minutes only if stable; resource recovery and stop all. Then continue to microSD. Speaker remains deferred, no change to gTTS/audio. production_ready=false.

## Trạng thái R9.4-USB — 22-12-2026

R9.4 là diagnostic Native USB riêng cho OLED và 9 nút; Master, legacy và gTTS không đổi. BOARD_ONLY startup; I2C scan 100 kHz theo lệnh, kiểm tra ACK 0x3C/0x3D; controller không đoán theo địa chỉ mà phải chọn SSD1306/SH1106. Nút và OLED có thể chạy đồng thời với debounce 35 ms, live mode/mask/event/uptime.

Build Core 3.3.11 PASS: sketch 359.272 byte, RAM toàn cục 24.576 byte. Artifact 359.424 byte, SHA-256 BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744. Payload [0x10000,0x67C00), sector erase [0x10000,0x68000), bên trong app0. Regression PASS: 10 C++ executable, 37 Python tests, lesson/audio inventory PASS. COM10 Native USB enumeration PASS (303A:1001, PnP OK/0); đây chưa phải ROM/live preflight. R9.4 chưa flash; live chip/partition/OTA, OLED và tích hợp nút NOT_RUN. Loa DEFERRED/NOT_PASSED; I2S init và resource recovery lịch sử PASS. production_ready=false.

## Ngay sau live preflight R9.4

Preflight chỉ đọc PASS: COM10 no-reset, chip ESP32-S3 rev 0.2, flash 16 MiB, Secure Boot/Encryption disabled, partition table khớp build, OTA seq=1 chọn app0. Binary 359424 B, SHA-256 BDE34B47374ECF6519739058FCBCDF58250E60E9CA731CD2188DF11079EFC744. Chờ phê duyệt chính xác write-flash app-only tại 0x10000, erase sector [0x10000,0x68000). Sau write, chạy verify-flash khi còn Download Mode; chỉ sau verify PASS mới mở collector và yêu cầu RST. Không tự rollback.
## R9.4 live preflight complete — waiting for app-only approval

Read-only preflight PASS on Native USB COM10. Before any write, obtain explicit approval for the exact command in `docs/OLED_INTEGRATION_REPORT.md`. After approval, write only app0 at 0x10000, run independent verify-flash while still in download mode, then request RST and capture R9.4 BOARD_ONLY. Continue I2C scan/controller identification and OLED + 9-button integration only after runtime banner/status PASS. Do not test audio, SD, Wi-Fi or microphone in this phase. `production_ready=false`.
## R9.4 OLED — trạng thái mới nhất

R9.4 đã ghi app-only, verify-flash và khởi động BOARD_ONLY thành công. I2C scan hiện không có ACK xác minh (`oled_address=0x00`, `i2c_errors=224`), nên chưa bật OLED/buttons. Bước kế tiếp là ngắt nguồn hoàn toàn và kiểm tra dây/điện áp OLED theo GPIO9.2 (VDD 3V3, GND chung, SDA4, SCL5); yêu cầu ghi nhận thực tế trước khi scan lại. Sau ACK: xác định controller từ marking/tài liệu, chọn driver, kiểm tra display, enable buttons+OLED, kiểm thử 5 phút và recovery. Không thử loa, SD, Wi-Fi hoặc mic. `production_ready=false`.
## Tiếp tục OLED R9.4

Tạm dừng do scan sau nối GND vẫn không ACK và ghi 112 lỗi I2C non-address-NACK trong một sweep. Khi board mất mọi nguồn, kiểm tra module/nhãn và wiring/3V3/GND/continuity SDA4-SCL5; sau khi xác nhận an toàn mới chạy một lần scan. Không bật driver nếu chưa ACK. Sau ACK và xác định controller bằng marking/tài liệu: test màn hình, rồi OLED + 9 nút và 5 phút stability/resource recovery. Tiếp theo mới lập test microSD. Loa, Wi-Fi, microphone vẫn ngoài phạm vi. `production_ready=false`.

## Kế tiếp — phân lập OLED A/B (2026-12-22)

1. Bài A: ngắt mọi nguồn, tháo cả bốn dây OLED, HW-131 tắt, cấp USB, scan + health một lần.
2. Nếu A có 0 lỗi, bài B: OLED nối trực tiếp 3V3/GND/GPIO4/GPIO5 của ESP32, scan một lần.
3. Diễn giải theo `docs/OLED_INTEGRATION_REPORT.md`. Chỉ tạo diagnostic mới nếu A/B không đủ kết luận.

## Kế tiếp — sau khi OLED ACK (2026-12-22)

Bài A/B đã xong mục đích (0x3C ACK). Tiếp: xác nhận hình ảnh và chân nguồn OLED; nối lại chín nút khi mất nguồn; buttons + `oled live`; 5 phút ổn định; recovery.
## Kế tiếp — bài D OLED (2026-12-22)

Tắt HW-131, giữ rail GND và SDA/SCL, chuyển riêng OLED VIN sang 3V3 ESP32 rồi scan một lần. Đo rail HW-131 nếu có đồng hồ.

## Kế tiếp — chín nút + OLED (2026-12-22)

Bỏ bài D. Nối lại chín nút theo Revision 9.2 khi mất nguồn, chạy `oled live`, thao tác nút và theo dõi 5 phút. Sau đó mới sang microSD.

## Kế tiếp — hoàn tất ổn định và chuẩn bị microSD (2026-12-22)

1. Làm rõ lần mất USB, chạy lại 5 phút.
2. Nhận dạng HW-125, chép `sdcard_gtts_dev` lên thẻ FAT32.
3. Live preflight R9.5, xin phê duyệt app-only, flash, verify, rồi thử SD.

## Kế tiếp — microSD trên R9.5 (2026-12-22)

Milestone OLED xong. Nối HW-125 theo `docs/SESSION_HANDOFF.md`, mount 4 MHz, đọc manifest, kiểm SHA-256 73 WAV cùng lúc với nút + OLED.

## Kế tiếp — đóng Phase B, chuẩn bị loa (2026-12-22)

1. `monitor start` + `sd verify` trong khi người dùng nhấn nút.
2. Nhận dạng breakout MAX98357A (chân SD, GAIN) từ ảnh trước khi nối lại.

## Kế tiếp — Phase C loa (2026-12-22)

Phase B xong. Nhận dạng breakout MAX98357A từ ảnh, chốt SD_MODE/nguồn, rồi tạo diagnostic có I2S + phát WAV từ SD.

## Kế tiếp — Phase D Master Firmware (2026-12-22)

Phase A/B xong, Phase C chờ loa mới. Rà và build Master, sau đó preflight và xin phê duyệt flash.
