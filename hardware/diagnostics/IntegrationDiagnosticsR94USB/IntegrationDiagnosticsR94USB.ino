#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <stdio.h>
#include <string.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_SH110X.h>
#include <new>
#include "../../../firmware/BrailleConfig.h"

// R9.4 is a diagnostic revision, not a GPIO revision. BOARD_ONLY startup is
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
uint8_t pendingEnable=0; // 1=buttons, 2=OLED; expires after 30 seconds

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
  Serial.println("I2C=100kHz; SSD1306/SH1106 controller must be selected explicitly after scan");
  Serial.println("I2S, SD, Wi-Fi, LED and microphone are not initialized by R9.4");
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
  Serial.print(" i2c_started="); Serial.print(i2cStarted?"YES":"NO");
  Serial.print(" i2c_errors="); Serial.print(i2cErrors);
  Serial.print(" init_errors="); Serial.print(initErrors);
  Serial.print(" button_events="); Serial.print(buttonEvents);
  Serial.print(" braille_mask="); Serial.println(stableMask & 0x3f);
}

void status() {
  Serial.print("STATUS state="); Serial.print((buttonsEnabled||oledEnabled)?"ACTIVE":"BOARD_ONLY");
  Serial.print(" buttons="); Serial.print(buttonsEnabled?"ON":"OFF");
  Serial.print(" oled="); Serial.print(oledEnabled?"ON":"OFF");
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
  Serial.println("BOARD_ONLY startup; no OLED/I2C/button driver initialization in setup");
}

void startI2cForScan() {
  if (i2cStarted) return;
  Wire.begin(bb::pins::oled_sda,bb::pins::oled_scl,100000);
  Wire.setClock(100000);
  i2cStarted=true;
}

void scanI2c() {
  startI2cForScan();
  foundMask=0; uint8_t count=0;
  Serial.println("I2C_SCAN begin bus_hz=100000");
  for (uint8_t address=0x08;address<=0x77;++address) {
    Wire.beginTransmission(address);
    const uint8_t result=Wire.endTransmission();
    if (result==0) {
      ++count;
      Serial.print("I2C_ACK address=0x"); if (address<16) Serial.print('0'); Serial.println(address,HEX);
      if (address==0x3c) foundMask|=1;
      if (address==0x3d) foundMask|=2;
    } else if (result>0 && result!=2) ++i2cErrors;
  }
  i2cScanned=true;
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
  oled->println("BRAILLE BUDDY VN R9.4");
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
  else if (!strcmp(line,"disable oled")) disableOled();
  else if (!strcmp(line,"disable buttons")) disableButtons();
  else if (!strcmp(line,"monitor start")) { monitorEnabled=true; lastTelemetry=millis(); Serial.println("MONITOR ACTIVE period_ms=1000"); }
  else if (!strcmp(line,"monitor stop")) { monitorEnabled=false; Serial.println("MONITOR STOPPED"); }
  else if (!strcmp(line,"stop all")) {
    pendingEnable=0; disableOled(); disableButtons(); monitorEnabled=false;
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
  Serial.println("BRAILLEBUDDY IntegrationDiagnostics R9.4-USB");
  Serial.println("STATE BOARD_ONLY; Serial only; no application peripheral initialization in setup");
  Serial.print("BUILD "); Serial.print(__DATE__); Serial.print(' '); Serial.println(__TIME__);
  printPins(); status(); printHelp();
}

void loop() {
  pollSerial();
  const uint32_t now=millis();
  if (pendingEnable && uint32_t(now-pendingAt)>30000) { pendingEnable=0; Serial.println("CONFIRM EXPIRED"); }
  updateButtons(now);
  if (displayTest && oledEnabled && uint32_t(now-lastTestPage)>=1500) {
    lastTestPage=now; testPage=static_cast<uint8_t>((testPage+1)%4); renderOledTestPage(testPage);
  }
  if (oledLive && oledEnabled && uint32_t(now-lastDisplayUpdate)>=1000) drawLive();
  if (monitorEnabled && uint32_t(now-lastTelemetry)>=kTelemetryMs) { lastTelemetry=now; health(); }
  delay(1);
}
