#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <stdio.h>
#include <string.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_SH110X.h>
#include <new>
#include <SPI.h>
#include <SD.h>
#include <ESP_I2S.h>
#include <math.h>
#include <cJSON.h>
#include <mbedtls/sha256.h>
#include "../../../firmware/BrailleConfig.h"

// R9.6 = R9.5 plus adjustable tone and WAV playback from microSD.
// It is a diagnostic revision, not a GPIO revision. BOARD_ONLY startup is
// intentional: only Serial is started until an operator explicitly requests a subsystem.
namespace {
constexpr uint32_t kBaud = 115200;
constexpr uint32_t kDebounceMs = 35;
constexpr uint32_t kTelemetryMs = 1000;

struct ButtonState { bool rawHigh=true, stableHigh=true; uint32_t changedAt=0; };
ButtonState buttonState[9];
const char *buttonNames[9] = {"DOT1","DOT2","DOT3","DOT4","DOT5","DOT6",
                              "STUDY","PRACTICE","SUBMIT"};
enum class OledController : uint8_t { Unknown, SSD1306, SH1106 };
Adafruit_SSD1306 *ssd1306=nullptr;
Adafruit_SH1106G *sh1106=nullptr;
Adafruit_GFX *oled=nullptr;
OledController oledController=OledController::Unknown;
uint8_t oledAddress=0;
bool i2cStarted=false, i2cScanned=false, oledEnabled=false, oledLive=false;
bool oledInvert=false, buttonsEnabled=false, monitorEnabled=false;
bool displayTest=false;
uint8_t foundMask=0; // bit0=0x3C, bit1=0x3D
uint8_t modeIndex=0, testPage=0;
bool submitDown=false;
uint32_t i2cErrors=0, initErrors=0, lastDisplayUpdate=0, lastTestPage=0;
volatile uint32_t buttonEvents=0;
uint8_t commandLength=0;
char commandLine[80]{};
uint32_t bootAt=0, lastTelemetry=0;
uint32_t pendingAt=0;
uint16_t stableMask=0;
uint8_t pendingEnable=0; // 1=buttons, 2=OLED, 3=SD, 4=I2S; expires after 30 seconds

// microSD is opened read-only; this sketch never formats, writes or deletes.
constexpr uint32_t kMaxManifestBytes = 32768;
bool sdEnabled=false;
cJSON *sdManifest=nullptr;
const cJSON *sdItem=nullptr;
File sdFile;
mbedtls_sha256_context sdSha;
bool sdVerifying=false, sdFileOpen=false;
uint32_t sdOk=0, sdBad=0, sdWavOk=0, sdBytes=0, sdVerifyStart=0, sdMaxReadUs=0;
uint8_t sdChunk[4096];

// Audio runs in one task so OLED refreshes in loop() cannot starve I2S.
constexpr uint32_t kSampleRate = 16000;
constexpr uint16_t kMaxToneAmplitude = 8000; // about -12 dBFS
struct AudioJob { bool wav=false; uint32_t hz=0, ms=0; uint16_t amplitude=0; uint8_t volume=0; char path[72]{}; };
I2SClass i2s;
AudioJob audioJob;
TaskHandle_t audioTaskHandle=nullptr;
volatile bool i2sEnabled=false, audioRun=false, audioRunning=false, audioBusy=false, audioStop=false;
volatile uint32_t i2sErrors=0, audioDone=0;

uint8_t buttonPin(uint8_t index) {
  if (index<6) return bb::pins::dots[index];
  return index==6 ? bb::pins::study : index==7 ? bb::pins::practice : bb::pins::submit;
}

const char *resetName(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_SW: return "SW";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_SDIO: return "SDIO";
    default: return "OTHER";
  }
}

const char *controllerName() {
  return oledController==OledController::SSD1306?"SSD1306":
         oledController==OledController::SH1106?"SH1106":"UNKNOWN";
}

void clearOledBuffer() {
  if (ssd1306) ssd1306->clearDisplay();
  else if (sh1106) sh1106->clearDisplay();
}
void flushOled() {
  if (ssd1306) ssd1306->display();
  else if (sh1106) sh1106->display();
}
void setOledInvert(bool value) {
  if (ssd1306) ssd1306->invertDisplay(value);
  else if (sh1106) sh1106->invertDisplay(value);
}

void printPins() {
  Serial.print("GPIO_REV="); Serial.print(bb::pins::revision_major); Serial.print('.');
  Serial.println(bb::pins::revision_minor);
  for (uint8_t i=0;i<9;++i) {
    Serial.print("PIN "); Serial.print(buttonNames[i]); Serial.print('=');
    Serial.println(buttonPin(i));
  }
  Serial.print("PIN OLED_SDA/SCL="); Serial.print(bb::pins::oled_sda);
  Serial.print('/'); Serial.println(bb::pins::oled_scl);
  Serial.println("BUTTONS INPUT_PULLUP active_low; contact_to_GND; common_GND required");
  Serial.print("PIN SD CS/SCK/MOSI/MISO="); Serial.print(bb::pins::sd_cs);
  Serial.print('/'); Serial.print(bb::pins::sd_sck); Serial.print('/');
  Serial.print(bb::pins::sd_mosi); Serial.print('/'); Serial.println(bb::pins::sd_miso);
  Serial.print("PIN I2S_DIN/BCLK/LRC="); Serial.print(bb::pins::speaker_data);
  Serial.print('/'); Serial.print(bb::pins::speaker_bclk); Serial.print('/'); Serial.println(bb::pins::speaker_ws);
  Serial.println("I2C=100kHz; SSD1306/SH1106 controller must be selected explicitly after scan");
  Serial.println("Wi-Fi, LED and microphone are not initialized by R9.6; SD and I2S only after confirm");
}

void health() {
  Serial.print("HEALTH uptime_ms="); Serial.print(millis()-bootAt);
  const esp_reset_reason_t reason=esp_reset_reason();
  Serial.print(" reset="); Serial.print(resetName(reason)); Serial.print('(');
  Serial.print(static_cast<int>(reason)); Serial.print(')');
  Serial.print(" heap_free="); Serial.print(ESP.getFreeHeap());
  Serial.print(" heap_min="); Serial.print(ESP.getMinFreeHeap());
  Serial.print(" heap_largest_internal=");
  Serial.print(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  Serial.print(" psram_found="); Serial.print(psramFound()?"YES":"NO");
  Serial.print(" psram_total="); Serial.print(ESP.getPsramSize());
  Serial.print(" psram_free="); Serial.print(ESP.getFreePsram());
  Serial.print(" temp_c_trend_only="); Serial.print(temperatureRead(),1);
  Serial.print(" buttons="); Serial.print(buttonsEnabled?"ON":"OFF");
  Serial.print(" oled="); Serial.print(oledEnabled?"ON":"OFF");
  Serial.print(" sd="); Serial.print(sdEnabled?"ON":"OFF");
  Serial.print(" i2s="); Serial.print(i2sEnabled?"ON":"OFF");
  Serial.print(" audio="); Serial.print(audioBusy?"BUSY":"IDLE");
  Serial.print(" i2s_errors="); Serial.print(i2sErrors);
  Serial.print(" audio_done="); Serial.print(audioDone);
  Serial.print(" sd_verifying="); Serial.print(sdVerifying?"YES":"NO");
  Serial.print(" i2c_started="); Serial.print(i2cStarted?"YES":"NO");
  Serial.print(" i2c_errors="); Serial.print(i2cErrors);
  Serial.print(" init_errors="); Serial.print(initErrors);
  Serial.print(" button_events="); Serial.print(buttonEvents);
  Serial.print(" braille_mask="); Serial.println(stableMask & 0x3f);
}

void status() {
  Serial.print("STATUS state="); Serial.print((buttonsEnabled||oledEnabled||sdEnabled||i2sEnabled)?"ACTIVE":"BOARD_ONLY");
  Serial.print(" buttons="); Serial.print(buttonsEnabled?"ON":"OFF");
  Serial.print(" oled="); Serial.print(oledEnabled?"ON":"OFF");
  Serial.print(" sd="); Serial.print(sdEnabled?"ON":"OFF");
  Serial.print(" i2s="); Serial.print(i2sEnabled?"ON":"OFF");
  Serial.print(" oled_controller="); Serial.print(controllerName());
  Serial.print(" oled_address=0x"); if (oledAddress<16) Serial.print('0'); Serial.print(oledAddress,HEX);
  Serial.print(" i2c_started="); Serial.print(i2cStarted?"YES":"NO");
  Serial.print(" i2c_scanned="); Serial.print(i2cScanned?"YES":"NO");
  Serial.print(" live="); Serial.print(oledLive?"ON":"OFF");
  Serial.print(" monitor="); Serial.println(monitorEnabled?"ON":"OFF");
}

void printHelp() {
  Serial.println("COMMANDS help | status | pins | health | scan i2c");
  Serial.println("oled type ssd1306|sh1106 (select from confirmed module marking)");
  Serial.println("enable buttons -> PENDING; confirm buttons");
  Serial.println("enable oled -> PENDING; confirm oled (requires I2C ACK and selected controller)");
  Serial.println("oled test | oled text | oled clear | oled invert | oled live");
  Serial.println("disable oled | disable buttons | monitor start | monitor stop | stop all");
  Serial.println("enable sd -> PENDING; confirm sd | sd info | sd verify | sd stop | disable sd (read-only)");
  Serial.println("enable i2s -> PENDING; confirm i2s | tone <Hz 100..4000> <ms 1..5000> <amp 1..8000>");
  Serial.println("play </audio/...wav> <volume 1..100> | stop audio | disable i2s");
  Serial.println("BOARD_ONLY startup; no OLED/I2C/button/SD/I2S driver initialization in setup");
}

void startI2cForScan() {
  if (i2cStarted) return;
  const bool begun=Wire.begin(bb::pins::oled_sda,bb::pins::oled_scl,100000);
  Serial.print("I2C_BEGIN result="); Serial.println(begun?"OK":"FAIL");
  Wire.setClock(100000);
  i2cStarted=true;
}

void scanI2c() {
  startI2cForScan();
  foundMask=0; uint8_t count=0;
  uint8_t codes[6]={}; const uint32_t scanStart=millis();
  Serial.println("I2C_SCAN begin bus_hz=100000");
  for (uint8_t address=0x08;address<=0x77;++address) {
    Wire.beginTransmission(address);
    const uint8_t result=Wire.endTransmission();
    ++codes[result<5?result:5];
    if (result==0) {
      ++count;
      Serial.print("I2C_ACK address=0x"); if (address<16) Serial.print('0'); Serial.println(address,HEX);
      if (address==0x3c) foundMask|=1;
      if (address==0x3d) foundMask|=2;
    } else if (result>0 && result!=2) ++i2cErrors;
  }
  i2cScanned=true;
  Serial.print("I2C_CODES ack="); Serial.print(codes[0]);
  Serial.print(" nack="); Serial.print(codes[2]+codes[3]);
  Serial.print(" other="); Serial.print(codes[1]+codes[4]);
  Serial.print(" timeout="); Serial.print(codes[5]);
  Serial.print(" elapsed_ms="); Serial.println(millis()-scanStart);
  if (!count) Serial.println("I2C_SCAN no ACK; no display driver initialized");
  Serial.print("I2C_SCAN done devices="); Serial.print(count);
  Serial.print(" oled_3c="); Serial.print((foundMask&1)?"ACK":"NO");
  Serial.print(" oled_3d="); Serial.println((foundMask&2)?"ACK":"NO");
}

void oledPage(const char *title,const char *mode,const char *footer,bool border) {
  if (!oled || !oledEnabled) return;
  clearOledBuffer(); oled->setTextColor(SSD1306_WHITE); oled->setTextSize(1); oled->setCursor(0,0);
  if (border) oled->drawRect(0,0,128,64,SSD1306_WHITE);
  oled->setCursor(5,5); oled->println(title);
  oled->setCursor(5,20); oled->println(mode);
  oled->setCursor(5,36); oled->println(footer);
  flushOled();
}

void drawLive() {
  if (!oled || !oledEnabled) return;
  clearOledBuffer(); oled->setTextColor(SSD1306_WHITE); oled->setTextSize(1); oled->setCursor(0,0);
  oled->println("BRAILLE BUDDY VN R9.6");
  oled->print("MODE: "); oled->println(modeIndex==0?"STUDY":"PRACTICE");
  oled->print("MASK: 0x"); if ((stableMask&0x3f)<16) oled->print('0'); oled->println(stableMask&0x3f,HEX);
  oled->print("S/P/Submit: "); oled->print(buttonState[6].stableHigh?"0":"1"); oled->print('/');
  oled->print(buttonState[7].stableHigh?"0":"1"); oled->print('/'); oled->println(submitDown?"1":"0");
  oled->print("Uptime: "); oled->print((millis()-bootAt)/1000); oled->println(" s");
  oled->print("Events: "); oled->println(buttonEvents);
  flushOled(); lastDisplayUpdate=millis();
}

bool initializeOled() {
  if (oledEnabled) { Serial.println("OLED already enabled"); return true; }
  if (!i2cScanned || !foundMask) { Serial.println("OLED_INIT BLOCKED; run scan i2c and require 0x3C/0x3D ACK"); return false; }
  if (oledController==OledController::Unknown) { Serial.println("OLED_INIT BLOCKED; identify module controller and run oled type ssd1306|sh1106"); return false; }
  oledAddress=(foundMask&1)?0x3c:0x3d;
  if (oledController==OledController::SSD1306) {
    ssd1306=new(std::nothrow) Adafruit_SSD1306(128,64,&Wire,-1);
    if (ssd1306 && ssd1306->begin(SSD1306_SWITCHCAPVCC,oledAddress,false,false)) oled=ssd1306;
  } else {
    sh1106=new(std::nothrow) Adafruit_SH1106G(128,64,&Wire,-1,100000,100000);
    if (sh1106 && sh1106->begin(oledAddress,false)) oled=sh1106;
  }
  if (!oled) {
    delete ssd1306; ssd1306=nullptr; delete sh1106; sh1106=nullptr;
    ++initErrors; ++i2cErrors;
    Serial.println("OLED_INIT FAIL; selected driver did not initialize; resources released");
    return false;
  }
  oledEnabled=true; oledLive=false; displayTest=false; setOledInvert(false);
  oledPage("BRAILLE BUDDY VN","OLED TEST","I2C driver initialized",true);
  Serial.print("OLED_ACTIVE controller="); Serial.print(controllerName());
  Serial.print(" address=0x"); Serial.println(oledAddress,HEX);
  return true;
}

void disableOled() {
  if (oled) { clearOledBuffer(); flushOled(); }
  oledEnabled=false; oledLive=false; displayTest=false;
  delete ssd1306; ssd1306=nullptr; delete sh1106; sh1106=nullptr; oled=nullptr;
  if (i2cStarted) { Wire.end(); i2cStarted=false; }
  pinMode(bb::pins::oled_sda,INPUT); pinMode(bb::pins::oled_scl,INPUT);
  i2cScanned=false; foundMask=0; oledAddress=0;
  Serial.println("OLED DISABLED; driver/I2C ended; SDA/SCL INPUT");
}

void renderOledTestPage(uint8_t page) {
  if (page==0) oledPage("BRAILLE BUDDY VN","OLED TEST","Border and text",true);
  else if (page==1) oledPage("OLED TEST","MODE: STUDY","Display page 2/3",false);
  else if (page==2) oledPage("OLED TEST","MODE: PRACTICE","Display page 3/4",false);
  else {
    clearOledBuffer(); oled->setTextColor(SSD1306_WHITE);
    for (int16_t y=0;y<64;y+=8) for (int16_t x=0;x<128;x+=8)
      if (((x/8)+(y/8))%2==0) oled->fillRect(x,y,4,4,SSD1306_WHITE);
    oled->drawRect(0,0,128,64,SSD1306_WHITE); oled->setCursor(36,28);
    oled->println("BRIGHT/DARK"); flushOled();
  }
}

void enableButtons() {
  if (buttonsEnabled) { Serial.println("BUTTONS already enabled"); return; }
  for (uint8_t i=0;i<9;++i) {
    const uint8_t pin=buttonPin(i);
    pinMode(pin,INPUT_PULLUP);
    const bool high=digitalRead(pin)==HIGH;
    buttonState[i]={high,high,millis()};
    if (high) stableMask &= ~(uint16_t(1U)<<i);
    else stableMask |= uint16_t(1U)<<i; // held-at-enable is sampled, not synthesized as a new press
  }
  buttonsEnabled=true;
  Serial.println("BUTTONS ACTIVE; held-at-enable state is baseline; no initial press event");
}

void disableButtons() {
  if (!buttonsEnabled) { Serial.println("BUTTONS already disabled"); return; }
  for (uint8_t i=0;i<9;++i) pinMode(buttonPin(i),INPUT);
  buttonsEnabled=false;
  stableMask=0;
  Serial.println("BUTTONS DISABLED; pins INPUT");
}

void updateButtons(uint32_t now) {
  if (!buttonsEnabled) return;
  bool changed=false;
  for (uint8_t i=0;i<9;++i) {
    ButtonState &state=buttonState[i];
    const bool high=digitalRead(buttonPin(i))==HIGH;
    if (high!=state.rawHigh) { state.rawHigh=high; state.changedAt=now; }
    if (state.stableHigh!=state.rawHigh && uint32_t(now-state.changedAt)>=kDebounceMs) {
      state.stableHigh=state.rawHigh; changed=true;
      const uint16_t bit=uint16_t(1U)<<i;
      if (high) stableMask &= ~bit; else stableMask |= bit;
      if (i==6 && !high) modeIndex=0;
      if (i==7 && !high) modeIndex=1;
      if (i==8) submitDown=!high;
      ++buttonEvents;
      Serial.print("BUTTON event="); Serial.print(buttonNames[i]);
      Serial.print(high?" RELEASE":" PRESS");
      Serial.print(" gpio="); Serial.print(buttonPin(i));
      Serial.print(" braille_mask="); Serial.print(stableMask & 0x3f);
      Serial.print(" mode="); Serial.println(modeIndex==0?"STUDY":"PRACTICE");
    }
  }
  if (changed && oledEnabled && oledLive) drawLive();
}

uint16_t le16(const uint8_t *b) { return uint16_t(b[0]|(b[1]<<8)); }
uint32_t le32(const uint8_t *b) { return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24); }

bool writeSamples(const int16_t *samples,size_t count) {
  const size_t bytes=count*sizeof(int16_t);
  if (i2s.write(reinterpret_cast<const uint8_t*>(samples),bytes)==bytes) return true;
  ++i2sErrors; return false;
}

const char *runTone(const AudioJob &job,int16_t *buffer,size_t capacity,uint32_t &frames) {
  const uint32_t total=kSampleRate*job.ms/1000, ramp=total<320?total/2:160;
  const float step=6.2831853f*job.hz/kSampleRate; float phase=0;
  while (frames<total) {
    if (audioStop) return "STOPPED";
    const size_t count=total-frames<capacity?total-frames:capacity;
    for (size_t i=0;i<count;++i) {
      const uint32_t at=frames+i, edge=at<total-1-at?at:total-1-at;
      const float gain=edge<ramp?float(edge)/ramp:1.0f; // 10 ms ramps avoid clicks
      buffer[i]=static_cast<int16_t>(sinf(phase)*job.amplitude*gain);
      phase+=step; if (phase>=6.2831853f) phase-=6.2831853f;
    }
    if (!writeSamples(buffer,count)) return "I2S_WRITE_FAIL";
    frames+=count;
  }
  return "OK";
}

const char *runWav(const AudioJob &job,int16_t *buffer,size_t capacity,uint32_t &frames,uint32_t &maxReadUs) {
  File file=SD.open(job.path,FILE_READ);
  if (!file || file.isDirectory()) return "FILE_MISSING";
  uint8_t h[44];
  // The validated package uses canonical 44-byte headers; anything else is rejected.
  if (file.read(h,44)!=44 || memcmp(h,"RIFF",4) || memcmp(h+8,"WAVEfmt ",8) || memcmp(h+36,"data",4) ||
      le16(h+20)!=1 || le16(h+22)!=1 || le32(h+24)!=kSampleRate || le16(h+34)!=16 ||
      le32(h+40)==0 || (le32(h+40)&1) || le32(h+40)>file.size()-44) { file.close(); return "WAV_INVALID"; }
  uint32_t left=le32(h+40); const char *result="OK";
  while (left) {
    if (audioStop) { result="STOPPED"; break; }
    const size_t want=left<capacity*2?left:capacity*2;
    const uint32_t start=micros();
    const size_t got=file.read(reinterpret_cast<uint8_t*>(buffer),want);
    const uint32_t took=micros()-start; if (took>maxReadUs) maxReadUs=took;
    if (got!=want) { result="SD_READ_FAIL"; break; }
    for (size_t i=0;i<got/2;++i) buffer[i]=static_cast<int16_t>(int32_t(buffer[i])*job.volume/100);
    if (!writeSamples(buffer,got/2)) { result="I2S_WRITE_FAIL"; break; }
    left-=got; frames+=got/2;
  }
  file.close(); return result;
}

void audioTask(void *) {
  static int16_t buffer[512];
  while (audioRun) {
    ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(50));
    if (!audioBusy) continue;
    uint32_t frames=0,maxReadUs=0; const uint32_t start=millis();
    const char *result=audioJob.wav?runWav(audioJob,buffer,512,frames,maxReadUs):runTone(audioJob,buffer,512,frames);
    memset(buffer,0,sizeof(buffer));
    for (uint8_t i=0;i<4;++i) writeSamples(buffer,512); // flush DMA with silence
    if (!strcmp(result,"OK")) ++audioDone;
    char line[160];
    snprintf(line,sizeof(line),"AUDIO_DONE result=%s frames=%lu audio_ms=%lu elapsed_ms=%lu max_read_us=%lu",result,
             (unsigned long)frames,(unsigned long)(frames*1000ULL/kSampleRate),(unsigned long)(millis()-start),(unsigned long)maxReadUs);
    audioBusy=false;
    Serial.println(line);
  }
  audioRunning=false; vTaskDelete(nullptr);
}

void releaseI2sPins() {
  pinMode(bb::pins::speaker_bclk,INPUT); pinMode(bb::pins::speaker_ws,INPUT); pinMode(bb::pins::speaker_data,INPUT);
}

void enableI2s() {
  if (i2sEnabled) { Serial.println("I2S already enabled"); return; }
  i2s.setPins(bb::pins::speaker_bclk,bb::pins::speaker_ws,bb::pins::speaker_data);
  if (!i2s.begin(I2S_MODE_STD,kSampleRate,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_MONO,I2S_STD_SLOT_BOTH)) {
    ++initErrors; releaseI2sPins(); Serial.println("I2S_INIT FAIL"); return;
  }
  audioStop=audioBusy=false; audioRun=audioRunning=true;
  if (xTaskCreate(audioTask,"bb_audio",6144,nullptr,3,&audioTaskHandle)!=pdPASS) {
    audioRun=audioRunning=false; audioTaskHandle=nullptr; i2s.end(); ++initErrors; releaseI2sPins();
    Serial.println("I2S_TASK_INIT FAIL; driver released"); return;
  }
  i2sEnabled=true;
  Serial.println("I2S_ACTIVE sample_rate=16000 bits=16 mono both_slots");
}

bool stopAudio() {
  audioStop=true;
  const uint32_t start=millis();
  while (audioBusy && uint32_t(millis()-start)<1500) delay(2);
  return !audioBusy;
}

bool disableI2s() {
  if (i2sEnabled) {
    stopAudio(); audioRun=false; xTaskNotifyGive(audioTaskHandle);
    const uint32_t start=millis();
    while (audioRunning && uint32_t(millis()-start)<1500) delay(2);
    if (audioRunning) { ++initErrors; Serial.println("I2S_TASK_STOP TIMEOUT; driver left allocated"); return false; }
    audioTaskHandle=nullptr; i2s.end(); i2sEnabled=false;
  }
  releaseI2sPins(); Serial.println("I2S DISABLED; driver ended; pins INPUT"); return true;
}

bool audioReady() {
  if (!i2sEnabled) { Serial.println("AUDIO BLOCKED; enable i2s first"); return false; }
  if (audioBusy) { Serial.println("AUDIO BLOCKED; busy, use stop audio"); return false; }
  return true;
}

void startAudio() {
  audioStop=false; audioBusy=true; xTaskNotifyGive(audioTaskHandle);
}

void toneCommand(const char *arguments) {
  unsigned hz=0,ms=0,amplitude=0; char extra=0;
  if (sscanf(arguments,"%u %u %u %c",&hz,&ms,&amplitude,&extra)!=3 || hz<100 || hz>4000 ||
      ms<1 || ms>5000 || amplitude<1 || amplitude>kMaxToneAmplitude) {
    Serial.println("AUDIO BLOCKED; usage tone <Hz 100..4000> <ms 1..5000> <amp 1..8000>"); return;
  }
  if (!audioReady()) return;
  audioJob=AudioJob{}; audioJob.hz=hz; audioJob.ms=ms; audioJob.amplitude=amplitude;
  Serial.print("TONE_START hz="); Serial.print(hz); Serial.print(" ms="); Serial.print(ms);
  Serial.print(" amplitude_pcm="); Serial.println(amplitude);
  startAudio();
}

void playCommand(const char *arguments) {
  char path[72]{}; unsigned volume=0; char extra=0;
  if (sscanf(arguments,"%71s %u %c",path,&volume,&extra)!=2 || volume<1 || volume>100 ||
      strncmp(path,"/audio/",7) || strstr(path,"..")) {
    Serial.println("AUDIO BLOCKED; usage play </audio/...wav> <volume 1..100>"); return;
  }
  if (!sdEnabled || sdVerifying) { Serial.println("AUDIO BLOCKED; SD must be enabled and not verifying"); return; }
  if (!audioReady()) return;
  audioJob=AudioJob{}; audioJob.wav=true; audioJob.volume=volume; strcpy(audioJob.path,path);
  Serial.print("PLAY_START path="); Serial.print(path); Serial.print(" volume="); Serial.println(volume);
  startAudio();
}

void stopSdVerify(const char *result) {
  if (sdFileOpen) { sdFile.close(); mbedtls_sha256_free(&sdSha); sdFileOpen=false; }
  if (sdManifest) { cJSON_Delete(sdManifest); sdManifest=nullptr; }
  sdItem=nullptr;
  if (!sdVerifying) return;
  sdVerifying=false;
  const uint32_t elapsed=millis()-sdVerifyStart;
  Serial.print("SD_VERIFY "); Serial.print(result);
  Serial.print(" ok="); Serial.print(sdOk); Serial.print(" bad="); Serial.print(sdBad);
  Serial.print(" wav_ok="); Serial.print(sdWavOk); Serial.print(" bytes="); Serial.print(sdBytes);
  Serial.print(" elapsed_ms="); Serial.print(elapsed);
  Serial.print(" max_read_us="); Serial.println(sdMaxReadUs);
}

cJSON *loadSdManifest() {
  File file=SD.open("/manifest.json",FILE_READ);
  if (!file) { Serial.println("SD_MANIFEST MISSING"); return nullptr; }
  const uint32_t size=file.size();
  if (file.isDirectory() || size==0 || size>kMaxManifestBytes) {
    file.close(); Serial.println("SD_MANIFEST BAD_SIZE"); return nullptr;
  }
  char *text=static_cast<char*>(malloc(size+1));
  if (!text) { file.close(); Serial.println("SD_MANIFEST NO_MEMORY"); return nullptr; }
  const size_t got=file.read(reinterpret_cast<uint8_t*>(text),size); file.close();
  if (got!=size) { free(text); Serial.println("SD_MANIFEST READ_FAIL"); return nullptr; }
  text[size]=0;
  cJSON *root=cJSON_Parse(text); free(text);
  const cJSON *files=root?cJSON_GetObjectItemCaseSensitive(root,"files"):nullptr;
  if (!cJSON_IsArray(files) || cJSON_GetArraySize(files)==0) {
    cJSON_Delete(root); Serial.println("SD_MANIFEST INVALID"); return nullptr;
  }
  Serial.print("SD_MANIFEST OK bytes="); Serial.print(size);
  Serial.print(" files="); Serial.println(cJSON_GetArraySize(files));
  return root;
}

void sdInfo() {
  if (!sdEnabled) { Serial.println("SD_INFO BLOCKED; enable sd first"); return; }
  if (sdVerifying || audioBusy) { Serial.println("SD_INFO BLOCKED; sd verify or audio is running"); return; }
  const uint8_t type=SD.cardType();
  Serial.print("SD_INFO type="); Serial.print(type==CARD_MMC?"MMC":type==CARD_SD?"SDSC":type==CARD_SDHC?"SDHC":"UNKNOWN");
  Serial.print(" capacity_bytes="); Serial.println(SD.cardSize());
  File root=SD.open("/");
  if (!root || !root.isDirectory()) { Serial.println("SD_ROOT FAIL"); return; }
  for (uint8_t i=0;i<30;++i) {
    File entry=root.openNextFile(); if (!entry) break;
    Serial.print("SD_ENTRY "); Serial.print(entry.name());
    Serial.println(entry.isDirectory()?"/":""); entry.close();
  }
  root.close();
  cJSON *manifest=loadSdManifest(); cJSON_Delete(manifest);
  Serial.println("SD_INFO DONE");
}

void enableSd() {
  if (sdEnabled) { Serial.println("SD already enabled"); return; }
  SPI.begin(bb::pins::sd_sck,bb::pins::sd_miso,bb::pins::sd_mosi,bb::pins::sd_cs);
  // Last argument false: never format, including when mount fails.
  const bool mounted=SD.begin(bb::pins::sd_cs,SPI,bb::pins::sd_clock_hz,"/sd",5,false);
  if (!mounted || SD.cardType()==CARD_NONE) {
    SD.end(); SPI.end();
    pinMode(bb::pins::sd_cs,INPUT); pinMode(bb::pins::sd_sck,INPUT);
    pinMode(bb::pins::sd_mosi,INPUT); pinMode(bb::pins::sd_miso,INPUT);
    Serial.println("SD_MOUNT FAIL; card, FAT32, wiring or adapter power; resources released");
    return;
  }
  sdEnabled=true;
  Serial.print("SD_MOUNT PASS spi_hz="); Serial.println(bb::pins::sd_clock_hz);
}

void disableSd() {
  if (audioBusy && !stopAudio()) { Serial.println("SD DISABLE BLOCKED; audio did not stop"); return; }
  stopSdVerify("STOPPED");
  if (sdEnabled) { SD.end(); SPI.end(); sdEnabled=false; }
  pinMode(bb::pins::sd_cs,INPUT); pinMode(bb::pins::sd_sck,INPUT);
  pinMode(bb::pins::sd_mosi,INPUT); pinMode(bb::pins::sd_miso,INPUT);
  Serial.println("SD DISABLED; SPI ended; pins INPUT");
}

void startSdVerify() {
  if (!sdEnabled) { Serial.println("SD_VERIFY BLOCKED; enable sd first"); return; }
  if (audioBusy) { Serial.println("SD_VERIFY BLOCKED; audio is running"); return; }
  if (sdVerifying) { Serial.println("SD_VERIFY already running"); return; }
  sdManifest=loadSdManifest();
  if (!sdManifest) { Serial.println("SD_VERIFY FAIL manifest"); return; }
  sdItem=cJSON_GetObjectItemCaseSensitive(sdManifest,"files")->child;
  sdOk=sdBad=sdWavOk=sdBytes=sdMaxReadUs=0; sdVerifyStart=millis(); sdVerifying=true;
  Serial.println("SD_VERIFY RUNNING; one chunk per loop, buttons and OLED stay live");
}

void sdFileResult(const char *path,const char *error) {
  if (sdFileOpen) { sdFile.close(); mbedtls_sha256_free(&sdSha); sdFileOpen=false; }
  if (error) {
    ++sdBad; Serial.print("SD_FILE BAD "); Serial.print(path); Serial.print(' '); Serial.println(error);
  } else {
    ++sdOk; const size_t length=strlen(path);
    if (length>4 && !strcmp(path+length-4,".wav")) ++sdWavOk;
  }
  sdItem=sdItem->next;
}

void updateSdVerify() {
  if (!sdVerifying) return;
  if (!sdItem) { stopSdVerify(sdBad?"DONE_WITH_ERRORS":"DONE"); return; }
  const cJSON *path=cJSON_GetObjectItemCaseSensitive(sdItem,"path");
  const cJSON *size=cJSON_GetObjectItemCaseSensitive(sdItem,"size");
  const cJSON *digest=cJSON_GetObjectItemCaseSensitive(sdItem,"sha256");
  if (!cJSON_IsString(path) || path->valuestring[0]!='/' || !cJSON_IsNumber(size) ||
      !cJSON_IsString(digest) || strlen(digest->valuestring)!=64) {
    sdFileResult("(manifest entry)","INVALID_ENTRY"); return;
  }
  const char *name=path->valuestring;
  if (!sdFileOpen) {
    sdFile=SD.open(name,FILE_READ);
    if (!sdFile) { sdFileResult(name,"MISSING"); return; }
    if (sdFile.isDirectory() || sdFile.size()!=static_cast<size_t>(size->valuedouble)) {
      sdFile.close(); sdFileResult(name,"SIZE"); return;
    }
    mbedtls_sha256_init(&sdSha); mbedtls_sha256_starts(&sdSha,0); sdFileOpen=true; return;
  }
  const size_t remaining=sdFile.size()-sdFile.position();
  if (remaining) {
    const size_t want=remaining<sizeof(sdChunk)?remaining:sizeof(sdChunk);
    const uint32_t start=micros();
    const size_t got=sdFile.read(sdChunk,want);
    const uint32_t took=micros()-start; if (took>sdMaxReadUs) sdMaxReadUs=took;
    if (got!=want) { sdFileResult(name,"READ"); return; }
    mbedtls_sha256_update(&sdSha,sdChunk,got); sdBytes+=got; return;
  }
  uint8_t hash[32]; char hex[65]; mbedtls_sha256_finish(&sdSha,hash);
  for (uint8_t i=0;i<32;++i) snprintf(hex+2*i,3,"%02x",hash[i]);
  sdFileResult(name,strcmp(hex,digest->valuestring)?"SHA256":nullptr);
}

void command(const char *line) {
  if (!strcmp(line,"help")) printHelp();
  else if (!strcmp(line,"status")) status();
  else if (!strcmp(line,"pins")) printPins();
  else if (!strcmp(line,"health")) health();
  else if (!strcmp(line,"scan i2c")) scanI2c();
  else if (!strncmp(line,"oled type ",10)) {
    if (oledEnabled) Serial.println("OLED_TYPE BLOCKED; disable oled first");
    else if (!strcmp(line+10,"ssd1306")) { oledController=OledController::SSD1306; Serial.println("OLED_TYPE selected=SSD1306; selection is operator-supplied, not auto-detected"); }
    else if (!strcmp(line+10,"sh1106")) { oledController=OledController::SH1106; Serial.println("OLED_TYPE selected=SH1106; selection is operator-supplied, not auto-detected"); }
    else Serial.println("OLED_TYPE invalid; use oled type ssd1306 or oled type sh1106");
  }
  else if (!strcmp(line,"enable buttons")) { pendingEnable=1; pendingAt=millis(); Serial.println("PENDING buttons; verify dry contacts to GND, common GND and exact R9.2 pins; type confirm buttons within 30 s"); }
  else if (!strcmp(line,"confirm buttons")) {
    if (pendingEnable==1 && uint32_t(millis()-pendingAt)<=30000) enableButtons();
    else Serial.println("CONFIRM REJECTED; issue enable buttons first"); pendingEnable=0;
  }
  else if (!strcmp(line,"enable oled")) { pendingEnable=2; pendingAt=millis(); Serial.println("PENDING oled; I2C scan must show 0x3C/0x3D ACK and controller selection must match module; type confirm oled within 30 s"); }
  else if (!strcmp(line,"confirm oled")) {
    if (pendingEnable==2 && uint32_t(millis()-pendingAt)<=30000) initializeOled();
    else Serial.println("CONFIRM REJECTED; issue enable oled first"); pendingEnable=0;
  }
  else if (!strcmp(line,"oled test")) {
    if (!oledEnabled) Serial.println("OLED TEST BLOCKED; enable and confirm oled first");
    else { displayTest=true; oledLive=false; testPage=0; renderOledTestPage(testPage); lastTestPage=millis(); Serial.println("OLED_TEST ACTIVE; nonblocking 3-page cycle"); }
  }
  else if (!strcmp(line,"oled text")) {
    if (!oledEnabled) Serial.println("OLED TEXT BLOCKED; enable oled first");
    else { displayTest=false; oledLive=false; oledPage("BRAILLE BUDDY VN","OLED TEST","MODE: STUDY / PRACTICE",true); Serial.println("OLED_TEXT rendered"); }
  }
  else if (!strcmp(line,"oled clear")) {
    if (!oledEnabled) Serial.println("OLED CLEAR BLOCKED; enable oled first");
    else { displayTest=false; oledLive=false; clearOledBuffer(); flushOled(); Serial.println("OLED_CLEARED"); }
  }
  else if (!strcmp(line,"oled invert")) {
    if (!oledEnabled) Serial.println("OLED INVERT BLOCKED; enable oled first");
    else { oledInvert=!oledInvert; setOledInvert(oledInvert); Serial.print("OLED_INVERT="); Serial.println(oledInvert?"ON":"OFF"); }
  }
  else if (!strcmp(line,"oled live")) {
    if (!oledEnabled) Serial.println("OLED LIVE BLOCKED; enable oled first");
    else { displayTest=false; oledLive=true; drawLive(); Serial.println("OLED_LIVE ACTIVE; button/mode/mask/uptime view"); }
  }
  else if (!strcmp(line,"enable sd")) { pendingEnable=3; pendingAt=millis(); Serial.println("PENDING sd; verify adapter supply, common GND and CS9/SCK10/MOSI11/MISO12; type confirm sd within 30 s"); }
  else if (!strcmp(line,"confirm sd")) {
    if (pendingEnable==3 && uint32_t(millis()-pendingAt)<=30000) enableSd();
    else Serial.println("CONFIRM REJECTED; issue enable sd first");
    pendingEnable=0;
  }
  else if (!strcmp(line,"enable i2s")) { pendingEnable=4; pendingAt=millis(); Serial.println("PENDING i2s; verify amplifier supply, common GND, DIN18/BCLK8/LRC6, speaker only across SPK+/SPK-; type confirm i2s within 30 s"); }
  else if (!strcmp(line,"confirm i2s")) {
    if (pendingEnable==4 && uint32_t(millis()-pendingAt)<=30000) enableI2s();
    else Serial.println("CONFIRM REJECTED; issue enable i2s first");
    pendingEnable=0;
  }
  else if (!strncmp(line,"tone ",5)) toneCommand(line+5);
  else if (!strncmp(line,"play ",5)) playCommand(line+5);
  else if (!strcmp(line,"stop audio")) Serial.println(stopAudio()?"AUDIO STOPPED":"AUDIO STOP TIMEOUT");
  else if (!strcmp(line,"disable i2s")) disableI2s();
  else if (!strcmp(line,"sd info")) sdInfo();
  else if (!strcmp(line,"sd verify")) startSdVerify();
  else if (!strcmp(line,"sd stop")) stopSdVerify("STOPPED");
  else if (!strcmp(line,"disable sd")) disableSd();
  else if (!strcmp(line,"disable oled")) disableOled();
  else if (!strcmp(line,"disable buttons")) disableButtons();
  else if (!strcmp(line,"monitor start")) { monitorEnabled=true; lastTelemetry=millis(); Serial.println("MONITOR ACTIVE period_ms=1000"); }
  else if (!strcmp(line,"monitor stop")) { monitorEnabled=false; Serial.println("MONITOR STOPPED"); }
  else if (!strcmp(line,"stop all")) {
    pendingEnable=0; disableI2s(); disableSd(); disableOled(); disableButtons(); monitorEnabled=false;
    Serial.println("STOP_ALL complete; peripherals disabled");
  }
  else Serial.println("UNKNOWN_COMMAND; type help");
}

void pollSerial() {
  while (Serial.available()) {
    const int value=Serial.read();
    if (value=='\r' || value=='\n') {
      if (commandLength) { commandLine[commandLength]=0; command(commandLine); commandLength=0; }
    } else if (value>=32 && value<127) {
      if (commandLength<sizeof(commandLine)-1) commandLine[commandLength++]=static_cast<char>(value);
      else { commandLength=0; Serial.println("COMMAND_TOO_LONG"); }
    }
  }
}
} // namespace

void setup() {
  Serial.begin(kBaud);
  bootAt=millis();
  Serial.println("BRAILLEBUDDY IntegrationDiagnostics R9.6-USB");
  Serial.println("STATE BOARD_ONLY; Serial only; no application peripheral initialization in setup");
  Serial.print("BUILD "); Serial.print(__DATE__); Serial.print(' '); Serial.println(__TIME__);
  printPins(); status(); printHelp();
}

void loop() {
  pollSerial();
  const uint32_t now=millis();
  if (pendingEnable && uint32_t(now-pendingAt)>30000) { pendingEnable=0; Serial.println("CONFIRM EXPIRED"); }
  updateButtons(now);
  updateSdVerify();
  if (displayTest && oledEnabled && uint32_t(now-lastTestPage)>=1500) {
    lastTestPage=now; testPage=static_cast<uint8_t>((testPage+1)%4); renderOledTestPage(testPage);
  }
  if (oledLive && oledEnabled && uint32_t(now-lastDisplayUpdate)>=1000) drawLive();
  if (monitorEnabled && uint32_t(now-lastTelemetry)>=kTelemetryMs) { lastTelemetry=now; health(); }
  delay(1);
}
