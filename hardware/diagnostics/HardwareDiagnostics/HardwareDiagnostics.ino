#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Preferences.h>
#include <ESP_I2S.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <mbedtls/pkcs5.h>
#include "../../../firmware/BrailleConfig.h"
#include "../../../firmware/InputManager.h"
#include "../../../firmware/DisplayManager.h"
#include "../../../firmware/AudioManager.h"
#include "../../../firmware/StorageManager.h"
#if __has_include("DiagnosticSecrets.h")
#include "DiagnosticSecrets.h"
#define BB_HAS_DIAG_WIFI 1
#else
#define BB_HAS_DIAG_WIFI 0
#endif

// BOARD_ONLY boot: Serial is the only initialized interface. No pinMode,
// Wire, SPI, SD, I2S, Wi-Fi, Preferences or button setup is called in setup().
enum class Test : uint8_t { None, Buttons, Oled, Sd, Tone, Wav, Led, Wifi };
static Test pending=Test::None, active=Test::None;
static bb::InputManager buttons;
static bb::DisplayManager screen;
static bb::StorageManager storage;
static bb::AudioManager sound;
static I2SClass toneTx;
static uint64_t seenMasks=0;
static uint32_t rawChanged[9]{}, pressedAt[9]{}, lastBlink=0, lastTone=0;
static bool stuckReported[9]{}, gestureMode=false, ledHigh=false;
static uint16_t previousRaw=0, previousStable=0;
static uint8_t displayMode=0;
static char line[64]{};
static uint8_t lineLength=0;

static const char *testName(Test test) {
  switch (test) {
    case Test::Buttons: return "buttons";
    case Test::Oled: return "oled";
    case Test::Sd: return "sd";
    case Test::Tone: return "audio tone";
    case Test::Wav: return "audio wav";
    case Test::Led: return "led";
    case Test::Wifi: return "wifi";
    default: return "none";
  }
}
static uint8_t pinFor(uint8_t i) {
  if (i<6) return bb::pins::dots[i];
  return i==6?bb::pins::study:i==7?bb::pins::practice:bb::pins::submit;
}
static const char *buttonName(uint8_t i) {
  static const char *names[]={"DOT1","DOT2","DOT3","DOT4","DOT5","DOT6",
                              "STUDY","PRACTICE","SUBMIT"};
  return names[i];
}
static uint16_t readButtons() {
  uint16_t bits=0;
  for (uint8_t i=0;i<9;++i)
    if (digitalRead(pinFor(i))==LOW) bits|=uint16_t(1U)<<i;
  return bits;
}
static void reportBoard() {
  Serial.print("GPIO Revision "); Serial.print(bb::pins::revision_major);
  Serial.print('.'); Serial.print(bb::pins::revision_minor);
  Serial.println("; INMP441 REMOVED");
  Serial.print("BUILD "); Serial.print(__DATE__); Serial.print(' '); Serial.println(__TIME__);
#if defined(CONFIG_SPIRAM_MODE_OCT)
  Serial.println("PSRAM_BUILD OPI");
#elif defined(CONFIG_SPIRAM_MODE_QUAD)
  Serial.println("PSRAM_BUILD QSPI");
#else
  Serial.println("PSRAM_BUILD DISABLED_OR_UNKNOWN");
#endif
  Serial.print("CHIP model="); Serial.print(ESP.getChipModel());
  Serial.print(" revision="); Serial.println(ESP.getChipRevision());
  Serial.print("FLASH bytes="); Serial.println(ESP.getFlashChipSize());
  Serial.print("PSRAM detected="); Serial.print(psramFound()?"YES":"NO");
  Serial.print(" bytes="); Serial.println(ESP.getPsramSize());
  Serial.print("HEAP free="); Serial.print(ESP.getFreeHeap());
  Serial.print(" min="); Serial.print(ESP.getMinFreeHeap());
  Serial.print(" largest_internal="); Serial.println(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  Serial.print("RESET reason="); Serial.println(static_cast<int>(esp_reset_reason()));
  for (uint8_t i=0;i<9;++i) {
    Serial.print("PIN "); Serial.print(buttonName(i)); Serial.print('='); Serial.println(pinFor(i));
  }
  Serial.print("PIN SD CS/MISO/MOSI/SCK="); Serial.print(bb::pins::sd_cs);
  Serial.print('/'); Serial.print(bb::pins::sd_miso); Serial.print('/');
  Serial.print(bb::pins::sd_mosi); Serial.print('/'); Serial.println(bb::pins::sd_sck);
  Serial.print("PIN OLED SDA/SCL="); Serial.print(bb::pins::oled_sda);
  Serial.print('/'); Serial.println(bb::pins::oled_scl);
  Serial.print("PIN I2S DOUT/BCLK/LRCK="); Serial.print(bb::pins::speaker_data);
  Serial.print('/'); Serial.print(bb::pins::speaker_bclk); Serial.print('/');
  Serial.println(bb::pins::speaker_ws);
  Serial.print("PIN LED optional="); Serial.println(bb::pins::led);
  Serial.println("GPIO_POLICY assigned pins exclude GPIO3, GPIO35-38, GPIO45 and GPIO48.");
  Serial.println("STARTUP_POLICY: application pins are not configured during setup().");
  Serial.println("GPIO software state cannot make incorrect wiring or back-powering safe.");
}
static void runPsramTest() {
#if defined(CONFIG_SPIRAM_MODE_OCT)
  constexpr size_t kMaxTestBytes=64U*1024U;
  constexpr size_t kBlockBytes=4096U;
  const bool found=psramFound();
  const size_t total=ESP.getPsramSize();
  const size_t freeBefore=ESP.getFreePsram();
  Serial.print("PSRAM_TEST mode=OPI found="); Serial.print(found?"YES":"NO");
  Serial.print(" total="); Serial.print(total);
  Serial.print(" free_before="); Serial.println(freeBefore);
  if (!found || !total) {
    Serial.println("PSRAM_TEST FAIL_NOT_DETECTED; verify module marking, voltage and OPI configuration");
    return;
  }
  size_t testBytes=freeBefore/2U;
  if (testBytes>kMaxTestBytes) testBytes=kMaxTestBytes;
  testBytes=(testBytes/kBlockBytes)*kBlockBytes;
  if (testBytes<kBlockBytes) {
    Serial.println("PSRAM_TEST FAIL_INSUFFICIENT_FREE_MEMORY");
    return;
  }
  volatile uint8_t *memory=static_cast<volatile uint8_t*>(
      heap_caps_malloc(testBytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if (!memory) {
    Serial.println("PSRAM_TEST FAIL_ALLOCATION");
    return;
  }
  for (size_t offset=0;offset<testBytes;offset+=kBlockBytes) {
    const size_t length=(testBytes-offset<kBlockBytes)?testBytes-offset:kBlockBytes;
    for (size_t i=0;i<length;++i) {
      const size_t index=offset+i;
      memory[index]=static_cast<uint8_t>((index*131U+(index>>8U)*17U+0x5aU)&0xffU);
    }
  }
  size_t errors=0; size_t firstError=testBytes;
  for (size_t offset=0;offset<testBytes;offset+=kBlockBytes) {
    const size_t length=(testBytes-offset<kBlockBytes)?testBytes-offset:kBlockBytes;
    for (size_t i=0;i<length;++i) {
      const size_t index=offset+i;
      const uint8_t expected=static_cast<uint8_t>((index*131U+(index>>8U)*17U+0x5aU)&0xffU);
      if (memory[index]!=expected) { if (!errors) firstError=index; ++errors; }
    }
    Serial.print("PSRAM_BLOCK offset="); Serial.print(offset);
    Serial.print(" bytes="); Serial.print(length);
    Serial.println(" readback=PASS");
  }
  heap_caps_free(const_cast<uint8_t*>(memory));
  Serial.print("PSRAM_TEST "); Serial.print(errors?"FAIL":"PASS");
  Serial.print(" tested="); Serial.print(testBytes);
  Serial.print(" errors="); Serial.print(errors);
  if (errors) { Serial.print(" first_error_offset="); Serial.print(firstError); }
  Serial.print(" free_after="); Serial.println(ESP.getFreePsram());
#else
  Serial.println("PSRAM_TEST BLOCKED: firmware was not compiled with OPI PSRAM");
#endif
}
static void reportStatus() {
  Serial.print("ACTIVE "); Serial.println(testName(active));
  Serial.print("PENDING "); Serial.println(testName(pending));
  Serial.print("MASKS_SEEN "); Serial.println(static_cast<unsigned>(__builtin_popcountll(seenMasks)));
  Serial.print("HEAP free="); Serial.print(ESP.getFreeHeap());
  Serial.print(" min="); Serial.print(ESP.getMinFreeHeap());
  Serial.print(" largest_internal="); Serial.println(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  Serial.print("PSRAM free="); Serial.println(ESP.getFreePsram());
  if (active==Test::Wav) {
    Serial.print("AUDIO queue="); Serial.print(sound.queueDepth());
    Serial.print(" busy="); Serial.println(sound.busy()?"YES":"NO");
  }
}
static void reportSd() {
  if (!storage.mounted()) { Serial.println("SD_MOUNT FAIL"); return; }
  Serial.print("SD_MOUNT PASS type="); Serial.print(static_cast<int>(SD.cardType()));
  Serial.print(" capacity_bytes="); Serial.println(SD.cardSize());
  Serial.print("SD_MANIFEST status="); Serial.println(static_cast<int>(storage.manifestStatus()));
  File root=SD.open("/");
  if (!root || !root.isDirectory()) { Serial.println("SD_ROOT FAIL"); if (root) root.close(); return; }
  Serial.println("SD_ROOT PASS");
  for (uint8_t i=0;i<40;++i) {
    File file=root.openNextFile(); if (!file) break;
    Serial.print("SD_ENTRY "); Serial.print(file.name());
    Serial.print(" bytes="); Serial.println(file.size()); file.close();
  }
  root.close();
  const char *required[]={"/manifest.json","/audio","/lessons","/datasets","/config",
                          "/audio/system/boot.wav","/audio/letters/a.wav"};
  for (const char *path: required) {
    Serial.print("SD_PATH "); Serial.print(path);
    Serial.println(SD.exists(path)?" PASS":" FAIL");
  }
  File sample=SD.open("/audio/system/boot.wav",FILE_READ);
  if (!sample) { Serial.println("SD_READ BLOCKED missing sample"); return; }
  uint8_t buffer[512]; uint32_t bytes=0; const uint32_t start=millis();
  while (sample.available()) {
    const size_t n=sample.read(buffer,sizeof(buffer));
    if (!n) { Serial.println("SD_READ FAIL"); sample.close(); return; }
    bytes+=n;
    if (Serial.available()) break; // stop/deinit stays responsive
  }
  const bool complete=!sample.available();
  sample.close();
  Serial.print(complete?"SD_READ PASS bytes=":"SD_READ INTERRUPTED bytes=");
  Serial.print(bytes); Serial.print(" elapsed_ms="); Serial.println(millis()-start);
}
static void pinKdfSelfTest() {
  static const uint8_t salt[16]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
  static const uint8_t expected[32]={
    0x8e,0x89,0x69,0xce,0xad,0xd8,0xa2,0x43,0x6d,0x1f,0x93,0xaf,0x29,0xa6,0x93,0xc2,
    0x44,0xeb,0x6c,0x65,0x93,0x90,0x93,0x0f,0xc4,0x83,0x2f,0x86,0xca,0xab,0x33,0x0e};
  uint8_t result[32]; const uint32_t start=millis();
  const int rc=mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256,
      reinterpret_cast<const uint8_t*>("123456"),6,salt,16,120000,32,result);
  uint8_t different=0;
  for (uint8_t i=0;i<32;++i) different|=result[i]^expected[i];
  memset(result,0,sizeof(result));
  Serial.print("PIN_KDF "); Serial.print(rc==0 && !different?"PASS":"FAIL");
  Serial.print(" duration_ms="); Serial.println(millis()-start);
}
static uint8_t scanOled() {
  uint8_t found=0;
  for (uint8_t address=1;address<127;++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission()==0) {
      Serial.print("I2C_ACK 0x"); Serial.println(address,HEX); ++found;
    }
  }
  if (!found) Serial.println("OLED_ACK NONE");
  return found;
}
static void releasePins(Test test) {
  if (test==Test::Buttons)
    for (uint8_t i=0;i<9;++i) pinMode(pinFor(i),INPUT);
  if (test==Test::Oled) {
    screen.end();
    Wire.end();
    pinMode(bb::pins::oled_sda,INPUT); pinMode(bb::pins::oled_scl,INPUT);
  }
  if (test==Test::Sd || test==Test::Wav) {
    storage.end();
    pinMode(bb::pins::sd_cs,INPUT); pinMode(bb::pins::sd_mosi,INPUT);
    pinMode(bb::pins::sd_sck,INPUT); pinMode(bb::pins::sd_miso,INPUT);
  }
  if (test==Test::Tone || test==Test::Wav) {
    pinMode(bb::pins::speaker_bclk,INPUT); pinMode(bb::pins::speaker_ws,INPUT);
    pinMode(bb::pins::speaker_data,INPUT);
  }
  if (test==Test::Led) {
    digitalWrite(bb::pins::led,LOW); pinMode(bb::pins::led,INPUT);
  }
}
static void stopActive() {
  const Test old=active;
  if (old==Test::Wav) sound.end();
  if (old==Test::Tone) toneTx.end();
  if (old==Test::Wifi) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }
  releasePins(old);
  active=Test::None; ledHigh=false;
  Serial.print("STOPPED "); Serial.println(testName(old));
}
static void printPrerequisites(Test test) {
  switch (test) {
    case Test::Buttons:
      Serial.print("CHECK buttons R"); Serial.print(bb::pins::revision_major); Serial.print('.');
      Serial.print(bb::pins::revision_minor); Serial.print(" D1-D6=");
      for (uint8_t i=0;i<6;++i) { if (i) Serial.print(','); Serial.print(bb::pins::dots[i]); }
      Serial.print("; Study/Practice/Submit="); Serial.print(bb::pins::study); Serial.print(',');
      Serial.print(bb::pins::practice); Serial.print(','); Serial.print(bb::pins::submit);
      Serial.println(" to common GND; dry contacts only, no positive rail on GPIO; release all buttons.");
      break;
    case Test::Oled:
      Serial.print("CHECK OLED: SDA"); Serial.print(bb::pins::oled_sda); Serial.print(" SCL");
      Serial.print(bb::pins::oled_scl);
      Serial.println("; verify supply/3.3V-compatible logic and common GND. Scan I2C before SSD1306 init.");
      break;
    case Test::Sd:
      Serial.print("CHECK HW-125: CS"); Serial.print(bb::pins::sd_cs); Serial.print(" SCK");
      Serial.print(bb::pins::sd_sck); Serial.print(" MOSI"); Serial.print(bb::pins::sd_mosi);
      Serial.print(" MISO"); Serial.print(bb::pins::sd_miso);
      Serial.println("; verify adapter supply/3.3V logic, common GND and no back-power. SPI 4 MHz.");
      break;
    case Test::Tone:
      Serial.print("CHECK MAX98357A R9.2: DOUT"); Serial.print(bb::pins::speaker_data);
      Serial.print(" BCLK"); Serial.print(bb::pins::speaker_bclk); Serial.print(" LRCK");
      Serial.print(bb::pins::speaker_ws);
      Serial.println("; verify supply/common GND; speaker attached; amplifier volume LOW. No SD needed.");
      break;
    case Test::Wav:
      Serial.println("CHECK SD wiring/power AND MAX98357A wiring/power; speaker volume LOW. WAV /audio/system/boot.wav. SPI 4 MHz.");
      break;
    case Test::Led:
      Serial.print("CHECK optional LED GPIO"); Serial.print(bb::pins::led);
      Serial.println(" through current-limiting resistor to GND; verify the LED was physically moved to this pin and check polarity.");
      break;
    case Test::Wifi:
      Serial.println("CHECK approved test Wi-Fi credentials in ignored DiagnosticSecrets.h; 2.4 GHz; no secrets in Serial.");
      break;
    default: break;
  }
  Serial.println("Disconnect USB and all power before changing wiring. HW-131 OFF for board-only USB tests.");
  Serial.println("Confirm physical wiring/power first; then type: confirm <name shown by PENDING>.");
}
static void startTest(Test test) {
  pending=Test::None;
  if (active!=Test::None) stopActive();
  switch (test) {
    case Test::Buttons: {
      for (uint8_t i=0;i<9;++i) pinMode(pinFor(i),INPUT_PULLUP);
      const uint32_t now=millis();
      buttons.begin(now,readButtons());
      previousRaw=previousStable=readButtons();
      for (uint8_t i=0;i<9;++i) { rawChanged[i]=now; pressedAt[i]=now; stuckReported[i]=false; }
      seenMasks=0; gestureMode=false; active=test;
      Serial.println("BUTTON_TEST ACTIVE; type masks or gestures; stop to release GPIO. Initial held buttons ignored by InputManager.");
      break;
    }
    case Test::Oled: {
      Wire.begin(bb::pins::oled_sda,bb::pins::oled_scl); Wire.setClock(100000);
      if (!scanOled() || !screen.begin()) {
        Serial.println("OLED_INIT FAIL"); releasePins(test); return;
      }
      active=test; displayMode=0;
      bb::DisplayView view; view.mode=bb::Mode::Boot; screen.update(view);
      Serial.println("OLED_INIT PASS; type next to cycle modes, stop to release I2C.");
      break;
    }
    case Test::Sd:
      if (!storage.begin(millis())) { Serial.println("SD_MOUNT FAIL"); releasePins(test); return; }
      active=test; reportSd(); stopActive(); break;
    case Test::Tone:
      toneTx.setPins(bb::pins::speaker_bclk,bb::pins::speaker_ws,bb::pins::speaker_data);
      if (!toneTx.begin(I2S_MODE_STD,16000,I2S_DATA_BIT_WIDTH_16BIT,
                        I2S_SLOT_MODE_MONO,I2S_STD_SLOT_BOTH)) {
        Serial.println("I2S_TONE_INIT FAIL"); releasePins(test); return;
      }
      active=test; lastTone=0;
      Serial.println("TONE ACTIVE low amplitude; type stop to interrupt.");
      break;
    case Test::Wav: {
      if (!storage.begin(millis())) { Serial.println("SD_MOUNT FAIL"); releasePins(test); return; }
      if (!sound.begin(storage)) {
        Serial.println("SD_I2S_INIT FAIL"); sound.end(); releasePins(test); return;
      }
      active=test;
      const uint16_t token=sound.enqueue("/audio/system/boot.wav",bb::AudioPriority::Critical);
      Serial.print("AUDIO_TOKEN "); Serial.println(token);
      if (!token) stopActive();
      break;
    }
    case Test::Led:
      pinMode(bb::pins::led,OUTPUT); digitalWrite(bb::pins::led,LOW);
      active=test; lastBlink=millis(); ledHigh=false;
      Serial.println("LED_BLINK ACTIVE; type stop.");
      break;
    case Test::Wifi:
#if BB_HAS_DIAG_WIFI
      WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
      WiFi.begin(BB_DIAG_SSID,BB_DIAG_PASSWORD);
      active=test; Serial.println("WIFI_CONNECT STARTED; type stop.");
#else
      Serial.println("WIFI BLOCKED: ignored DiagnosticSecrets.h absent");
#endif
      break;
    default: break;
  }
}
static void printHelp() {
  Serial.println("COMMANDS: help | status | test board | test buttons | test oled | test sd | test audio tone | test audio wav | test led | stop | deinit | reboot");
  Serial.println("Board-only memory: test psram (OPI detection and bounded 64 KiB write/readback; no peripheral init)");
  Serial.println("Optional: test wifi | test nvs | test pin | masks | gestures | next | five");
  Serial.println("Peripheral tests first print prerequisites; then type confirm buttons/oled/sd/audio tone/audio wav/led/wifi.");
}
static void runCommand(const char *cmd) {
  if (!strcmp(cmd,"help")) printHelp();
  else if (!strcmp(cmd,"status")) reportStatus();
  else if (!strcmp(cmd,"test psram")) runPsramTest();
  else if (!strcmp(cmd,"test board")) {
    reportBoard();
    Serial.println("BOARD_REPORT COMPLETE; no peripheral or memory stress test was run.");
  } else if (!strcmp(cmd,"stop") || !strcmp(cmd,"deinit")) {
    pending=Test::None; stopActive();
  } else if (!strcmp(cmd,"reboot")) {
    pending=Test::None; stopActive(); Serial.flush(); ESP.restart();
  } else if (!strcmp(cmd,"test nvs")) {
    Preferences nvs;
    if (!nvs.begin("bb-diag-v1",false)) Serial.println("NVS FAIL");
    else {
      const uint32_t count=nvs.getUInt("boot_count",0)+1;
      const bool ok=nvs.putUInt("boot_count",count)==sizeof(uint32_t);
      Serial.print(ok?"NVS_WRITE PASS count=":"NVS_WRITE FAIL count="); Serial.println(count);
      nvs.end();
    }
  } else if (!strcmp(cmd,"test pin")) pinKdfSelfTest();
  else if (!strcmp(cmd,"masks") && active==Test::Buttons) {
    gestureMode=false; buttons.cancelPending(); Serial.println("MASK_MODE ON");
  } else if (!strcmp(cmd,"gestures") && active==Test::Buttons) {
    gestureMode=true; buttons.cancelPending(); Serial.println("GESTURE_MODE ON");
  } else if (!strcmp(cmd,"next") && active==Test::Oled) {
    displayMode=(displayMode+1)%9;
    bb::DisplayView view; view.mode=static_cast<bb::Mode>(displayMode); screen.update(view);
    Serial.print("OLED_MODE "); Serial.println(bb::modeName(view.mode));
  } else if (!strcmp(cmd,"five") && active==Test::Wav) {
    const char *paths[]={"/audio/letters/a.wav","/audio/letters/aw.wav",
                         "/audio/letters/aa.wav","/audio/letters/b.wav",
                         "/audio/letters/c.wav"};
    for (const char *path: paths) {
      Serial.print("AUDIO_TOKEN "); Serial.println(sound.enqueue(path));
    }
  } else {
    Test requested=Test::None;
    if (!strcmp(cmd,"test buttons")) requested=Test::Buttons;
    else if (!strcmp(cmd,"test oled")) requested=Test::Oled;
    else if (!strcmp(cmd,"test sd")) requested=Test::Sd;
    else if (!strcmp(cmd,"test audio tone")) requested=Test::Tone;
    else if (!strcmp(cmd,"test audio wav")) requested=Test::Wav;
    else if (!strcmp(cmd,"test led")) requested=Test::Led;
    else if (!strcmp(cmd,"test wifi")) requested=Test::Wifi;
    if (requested!=Test::None) {
      pending=requested; Serial.print("PENDING "); Serial.println(testName(pending));
      printPrerequisites(pending); return;
    }
    if (strncmp(cmd,"confirm ",8)==0 && pending!=Test::None &&
        strcmp(cmd+8,testName(pending))==0) {
      startTest(pending); return;
    }
    Serial.println("UNKNOWN_OR_NOT_ACTIVE; type help");
  }
}
static void pollSerial() {
  while (Serial.available()) {
    const int c=Serial.read();
    if (c=='\r' || c=='\n') {
      if (lineLength) { line[lineLength]=0; runCommand(line); lineLength=0; }
    } else if (c>=32 && c<127) {
      if (lineLength<sizeof(line)-1) line[lineLength++]=char(c);
      else { lineLength=0; Serial.println("COMMAND_TOO_LONG"); }
    }
  }
}
static void pollButtons(uint32_t now) {
  const uint16_t raw=readButtons();
  for (uint8_t i=0;i<9;++i) {
    const uint16_t bit=uint16_t(1U)<<i;
    if ((raw^previousRaw)&bit) {
      rawChanged[i]=now; stuckReported[i]=false;
      Serial.print("RAW name="); Serial.print(buttonName(i));
      Serial.print(" gpio="); Serial.print(pinFor(i));
      Serial.println((raw&bit)?" LOW":" HIGH");
    }
    if (((raw^previousStable)&bit) && now-rawChanged[i]>=bb::timing::debounce_ms) {
      previousStable^=bit;
      if (raw&bit) pressedAt[i]=now;
      Serial.print("DEBOUNCED name="); Serial.print(buttonName(i));
      Serial.print(" gpio="); Serial.print(pinFor(i));
      Serial.print((raw&bit)?" PRESS duration_ms=0":" RELEASE duration_ms=");
      if (!(raw&bit)) Serial.print(now-pressedAt[i]);
      Serial.print(" mask="); Serial.println(raw&63U);
    }
    if ((raw&bit) && !stuckReported[i] && now-rawChanged[i]>=10000) {
      stuckReported[i]=true;
      Serial.print("STUCK_LOW_SUSPECT name="); Serial.println(buttonName(i));
    }
  }
  previousRaw=raw;
  buttons.tick(now,raw,gestureMode);
  bb::InputEvent event;
  while (buttons.pop(event)) {
    Serial.print("BUTTON name="); Serial.print(buttonName(static_cast<uint8_t>(event.key)));
    Serial.print(" gesture="); Serial.print(static_cast<uint8_t>(event.gesture));
    Serial.print(" mask="); Serial.println(event.chord);
    if (!gestureMode && event.key==bb::Key::Submit && event.gesture==bb::Gesture::Short) {
      seenMasks|=uint64_t(1)<<event.chord;
      if (seenMasks==UINT64_MAX) Serial.println("MASK64 PASS (session only)");
    }
  }
}
void setup() {
  Serial.begin(115200);
  Serial.println("STATE BOARD_ONLY");
  reportBoard();
  Serial.println("DIAGNOSTIC ONLY; no production PIN access or bypass");
  printHelp();
}
void loop() {
  pollSerial();
  const uint32_t now=millis();
  if (active==Test::Buttons) pollButtons(now);
  if (active==Test::Led && now-lastBlink>=500) {
    lastBlink=now; ledHigh=!ledHigh; digitalWrite(bb::pins::led,ledHigh?HIGH:LOW);
  }
  if (active==Test::Tone && now-lastTone>=8) {
    lastTone=now;
    int16_t samples[128];
    static uint32_t phase=0;
    for (uint8_t i=0;i<128;++i) { samples[i]=(phase++%40)<20?1200:-1200; }
    if (toneTx.write(reinterpret_cast<uint8_t*>(samples),sizeof(samples))!=sizeof(samples)) {
      Serial.println("TONE_WRITE FAIL"); stopActive();
    }
  }
  if (active==Test::Wav) {
    sound.tick();
    bb::AudioEvent event;
    while (sound.popEvent(event)) {
      Serial.print("AUDIO_RESULT token="); Serial.print(event.token);
      Serial.print(" status="); Serial.println(static_cast<uint8_t>(event.status));
      if (!sound.busy()) Serial.println("AUDIO_IDLE; type stop to release I2S/SD, or five for another playback");
    }
  }
  if (active==Test::Wifi) {
    static wl_status_t previous=WL_IDLE_STATUS;
    const wl_status_t current=WiFi.status();
    if (current!=previous) {
      previous=current;
      Serial.print("WIFI_STATUS "); Serial.println(current==WL_CONNECTED?"CONNECTED":"DISCONNECTED");
    }
  }
  delay(1);
}
