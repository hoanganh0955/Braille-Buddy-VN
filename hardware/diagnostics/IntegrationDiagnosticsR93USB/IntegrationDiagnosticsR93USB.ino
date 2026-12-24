#include <Arduino.h>
#include <ESP_I2S.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "../../../firmware/BrailleConfig.h"

// R9.3 is a diagnostic revision, not a GPIO revision. BOARD_ONLY startup is
// intentional: only Serial is started until an operator confirms a subsystem.
namespace {
constexpr uint32_t kBaud = 115200;
constexpr uint32_t kDebounceMs = 35;
constexpr uint32_t kTelemetryMs = 1000;
constexpr uint32_t kSampleRate = 16000;
constexpr uint16_t kToneAmplitude = 900;  // low PCM amplitude, not a power guarantee
constexpr size_t kToneFramesPerLoop = 64; // bounded I2S write (~4 ms at 16 kHz)

struct ButtonState { bool rawHigh=true, stableHigh=true; uint32_t changedAt=0; };
ButtonState buttonState[9];
const char *buttonNames[9] = {"DOT1","DOT2","DOT3","DOT4","DOT5","DOT6",
                              "STUDY","PRACTICE","SUBMIT"};
I2SClass i2s;
volatile bool buttonsEnabled=false, i2sEnabled=false, monitorEnabled=false, toneActive=false;
volatile bool writerRun=false, writerRunning=false;
bool i2sBegun=false;
TaskHandle_t writerHandle=nullptr;
uint8_t commandLength=0;
char commandLine[80]{};
uint32_t bootAt=0, lastTelemetry=0;
volatile uint32_t toneFrequency=0, toneFramesLeft=0;
volatile uint32_t buttonEvents=0, tonesPlayed=0, i2sErrors=0, initErrors=0;
uint32_t pendingAt=0;
uint16_t stableMask=0;
uint8_t pendingEnable=0; // 1=buttons, 2=I2S; expires after 30 seconds
void audioWriterTask(void *argument);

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

void printPins() {
  Serial.print("GPIO_REV="); Serial.print(bb::pins::revision_major); Serial.print('.');
  Serial.println(bb::pins::revision_minor);
  for (uint8_t i=0;i<9;++i) {
    Serial.print("PIN "); Serial.print(buttonNames[i]); Serial.print('=');
    Serial.println(buttonPin(i));
  }
  Serial.print("PIN I2S_DIN/BCLK/LRC="); Serial.print(bb::pins::speaker_data);
  Serial.print('/'); Serial.print(bb::pins::speaker_bclk); Serial.print('/');
  Serial.println(bb::pins::speaker_ws);
  Serial.println("BUTTONS INPUT_PULLUP active_low; contact_to_GND; common_GND required");
  Serial.println("INMP441 REMOVED; OLED/SD/WIFI DISABLED in this diagnostic");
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
  Serial.print(" i2s="); Serial.print(i2sEnabled?"ON":"OFF");
  Serial.print(" tone="); Serial.print(toneActive?"ON":"OFF");
  Serial.print(" button_events="); Serial.print(buttonEvents);
  Serial.print(" braille_mask="); Serial.print(stableMask & 0x3f);
  Serial.print(" tones="); Serial.print(tonesPlayed);
  Serial.print(" i2s_errors="); Serial.print(i2sErrors);
  Serial.print(" init_errors="); Serial.println(initErrors);
}

void status() {
  Serial.print("STATUS state="); Serial.print((buttonsEnabled||i2sEnabled)?"ACTIVE":"BOARD_ONLY");
  Serial.print(" buttons="); Serial.print(buttonsEnabled?"ON":"OFF");
  Serial.print(" i2s="); Serial.print(i2sEnabled?"ON":"OFF");
  Serial.print(" monitor="); Serial.print(monitorEnabled?"ON":"OFF");
  Serial.print(" tone="); Serial.println(toneActive?"ON":"OFF");
}

void printHelp() {
  Serial.println("COMMANDS help | status | pins | health");
  Serial.println("enable buttons -> PENDING; confirm buttons");
  Serial.println("enable i2s -> PENDING; confirm i2s (MAX98357A low-level test only)");
  Serial.println("tone <Hz 100..2000> <ms 1..2000> | stop audio | disable i2s");
  Serial.println("disable buttons | monitor start | monitor stop | stop all");
  Serial.println("No OLED/SD/Wi-Fi/microphone initialization in this firmware.");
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

bool beginI2s() {
  if (i2sEnabled) { Serial.println("I2S already enabled"); return true; }
  i2s.setPins(bb::pins::speaker_bclk,bb::pins::speaker_ws,bb::pins::speaker_data);
  if (!i2s.begin(I2S_MODE_STD,kSampleRate,I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_MONO,I2S_STD_SLOT_BOTH)) {
    ++initErrors;
    pinMode(bb::pins::speaker_bclk,INPUT);
    pinMode(bb::pins::speaker_ws,INPUT);
    pinMode(bb::pins::speaker_data,INPUT);
    Serial.println("I2S_INIT FAIL");
    return false;
  }
  i2sBegun=true;
  writerRun=true;
  writerRunning=true;
  if (xTaskCreate(audioWriterTask,"bb_i2s_tx",3072,nullptr,2,&writerHandle)!=pdPASS) {
    writerRun=false; writerRunning=false; writerHandle=nullptr;
    i2s.end(); i2sBegun=false;
    pinMode(bb::pins::speaker_bclk,INPUT);
    pinMode(bb::pins::speaker_ws,INPUT);
    pinMode(bb::pins::speaker_data,INPUT);
    ++initErrors;
    Serial.println("I2S_TASK_INIT FAIL; driver released");
    return false;
  }
  i2sEnabled=true;
  Serial.println("I2S_ACTIVE sample_rate=16000 bits=16 mono amplitude_pcm=900");
  return true;
}

void stopAudio() {
  if (toneActive) {
    toneActive=false;
    Serial.println("AUDIO_STOPPED; DMA tail may drain briefly");
  } else Serial.println("AUDIO already stopped");
}

void disableI2s() {
  stopAudio();
  writerRun=false;
  if (writerHandle) xTaskNotifyGive(writerHandle);
  const uint32_t waitStart=millis();
  while (writerRunning && uint32_t(millis()-waitStart)<1000) vTaskDelay(1);
  if (writerRunning) {
    ++initErrors;
    Serial.println("I2S_TASK_STOP TIMEOUT; driver left allocated safely");
    return;
  }
  if (i2sBegun) i2s.end();
  i2sBegun=false; i2sEnabled=false;
  pinMode(bb::pins::speaker_bclk,INPUT);
  pinMode(bb::pins::speaker_ws,INPUT);
  pinMode(bb::pins::speaker_data,INPUT);
  Serial.println("I2S DISABLED; driver ended and pins INPUT");
}

void stopAll() {
  pendingEnable=0;
  stopAudio();
  disableI2s();
  disableButtons();
  monitorEnabled=false;
  Serial.println("STOP_ALL complete; peripherals disabled");
}

void updateButtons(uint32_t now) {
  if (!buttonsEnabled) return;
  for (uint8_t i=0;i<9;++i) {
    ButtonState &state=buttonState[i];
    const bool high=digitalRead(buttonPin(i))==HIGH;
    if (high!=state.rawHigh) { state.rawHigh=high; state.changedAt=now; }
    if (state.stableHigh!=state.rawHigh && uint32_t(now-state.changedAt)>=kDebounceMs) {
      state.stableHigh=state.rawHigh;
      const uint16_t bit=uint16_t(1U)<<i;
      if (high) stableMask &= ~bit; else stableMask |= bit;
      ++buttonEvents;
      Serial.print("BUTTON event="); Serial.print(buttonNames[i]);
      Serial.print(high?" RELEASE":" PRESS");
      Serial.print(" gpio="); Serial.print(buttonPin(i));
      Serial.print(" braille_mask="); Serial.println(stableMask & 0x3f);
    }
  }
}

void audioWriterTask(void *argument) {
  (void)argument;
  double writerPhase=0.0;
  while (writerRun) {
    if (!toneActive || !toneFramesLeft) {
      ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(10));
      continue;
    }
  int16_t samples[kToneFramesPerLoop];
    const double step=6.283185307179586 * static_cast<double>(toneFrequency) / kSampleRate;
    const size_t frames=toneFramesLeft<kToneFramesPerLoop?toneFramesLeft:kToneFramesPerLoop;
    for (size_t i=0;i<frames;++i) {
      samples[i]=static_cast<int16_t>(sin(writerPhase)*kToneAmplitude);
      writerPhase+=step;
      if (writerPhase>=6.283185307179586) writerPhase-=6.283185307179586;
    }
    const size_t bytes=frames*sizeof(int16_t);
    if (i2s.write(reinterpret_cast<uint8_t*>(samples),bytes)!=bytes) {
      ++i2sErrors; toneActive=false; toneFramesLeft=0;
      Serial.println("I2S_WRITE FAIL; tone stopped");
      continue;
    }
    if (!toneActive) continue; // a stop command arrived while this short DMA block drained
    toneFramesLeft-=frames;
    if (!toneFramesLeft) {
      toneActive=false; ++tonesPlayed;
      Serial.println("TONE_DONE");
    }
  }
  writerRunning=false;
  writerHandle=nullptr;
  vTaskDelete(nullptr);
}

void command(const char *line) {
  if (!strcmp(line,"help")) printHelp();
  else if (!strcmp(line,"status")) status();
  else if (!strcmp(line,"pins")) printPins();
  else if (!strcmp(line,"health")) health();
  else if (!strcmp(line,"enable buttons")) {
    pendingEnable=1; pendingAt=millis();
    Serial.println("PENDING buttons; verify dry contacts to GND, common GND, exact R9.2 pins; type confirm buttons within 30 s");
  } else if (!strcmp(line,"confirm buttons")) {
    if (pendingEnable==1 && uint32_t(millis()-pendingAt)<=30000) enableButtons();
    else Serial.println("CONFIRM REJECTED; issue enable buttons first");
    pendingEnable=0;
  }
  else if (!strcmp(line,"enable i2s")) {
    pendingEnable=2; pendingAt=millis();
    Serial.print("PENDING i2s; DIN/BCLK/LRC="); Serial.print(bb::pins::speaker_data);
    Serial.print('/'); Serial.print(bb::pins::speaker_bclk); Serial.print('/');
    Serial.println(bb::pins::speaker_ws);
    Serial.println("Verify amplifier supply, common GND and speaker between SPK+ and SPK-; volume low; type confirm i2s within 30 s");
  } else if (!strcmp(line,"confirm i2s")) {
    if (pendingEnable==2 && uint32_t(millis()-pendingAt)<=30000) beginI2s();
    else Serial.println("CONFIRM REJECTED; issue enable i2s first");
    pendingEnable=0;
  }
  else if (!strcmp(line,"stop audio")) stopAudio();
  else if (!strcmp(line,"disable i2s")) disableI2s();
  else if (!strcmp(line,"disable buttons")) disableButtons();
  else if (!strcmp(line,"monitor start")) { monitorEnabled=true; lastTelemetry=millis(); Serial.println("MONITOR ACTIVE period_ms=1000"); }
  else if (!strcmp(line,"monitor stop")) { monitorEnabled=false; Serial.println("MONITOR STOPPED"); }
  else if (!strcmp(line,"stop all")) stopAll();
  else if (!strncmp(line,"tone ",5)) {
    unsigned frequency=0,duration=0;
    char extra=0;
    if (sscanf(line+5,"%u %u %c",&frequency,&duration,&extra)!=2 ||
        frequency<100 || frequency>2000 || duration<1 || duration>2000) {
      Serial.println("TONE REJECTED; usage tone <Hz 100..2000> <ms 1..2000>");
    } else if (!i2sEnabled) Serial.println("TONE BLOCKED; enable i2s first");
    else if (toneActive) Serial.println("TONE BUSY; use stop audio");
    else {
      toneFrequency=frequency; toneFramesLeft=(kSampleRate*duration)/1000U;
      toneActive=toneFramesLeft!=0;
      if (writerHandle) xTaskNotifyGive(writerHandle);
      Serial.print("TONE_START hz="); Serial.print(frequency);
      Serial.print(" duration_ms="); Serial.print(duration);
      Serial.print(" amplitude_pcm="); Serial.println(kToneAmplitude);
    }
  } else Serial.println("UNKNOWN_COMMAND; type help");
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
  Serial.println("BRAILLEBUDDY IntegrationDiagnostics R9.3-USB");
  Serial.println("STATE BOARD_ONLY; Serial only; no peripheral GPIO/driver init in setup");
  Serial.print("BUILD "); Serial.print(__DATE__); Serial.print(' '); Serial.println(__TIME__);
  printPins();
  status();
  printHelp();
}

void loop() {
  pollSerial();
  const uint32_t now=millis();
  if (pendingEnable && uint32_t(now-pendingAt)>30000) {
    pendingEnable=0;
    Serial.println("CONFIRM EXPIRED");
  }
  updateButtons(now);
  if (monitorEnabled && uint32_t(now-lastTelemetry)>=kTelemetryMs) {
    lastTelemetry=now;
    health();
  }
  delay(1);
}
