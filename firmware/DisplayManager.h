#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <string.h>
#include "BrailleConfig.h"
#include "StateMachine.h"

namespace bb {
struct DisplayView {
  Mode mode=Mode::Boot;
  bool wifi=false, idle=false, error=false;
  uint8_t lesson=0, progress=0, unread=0, pinEntered=0;
  uint16_t draftLength=0;
  bool pinChange=false;
  const char* messageStep="EDIT";
  const char* delivery="--";
  const char* inbox="--";
};

class DisplayManager {
 public:
  bool begin() {
    checkedAt_=millis();
    Wire.end(); // also clears a bus that timed out while the OLED was unpowered
    Wire.begin(pins::oled_sda,pins::oled_scl);
    Wire.setClock(100000);
    // SSD1306 output was confirmed by the user on the R9.2 hardware.
    uint8_t address=0;
    for (uint8_t candidate: {uint8_t(0x3c),uint8_t(0x3d)}) {
      Wire.beginTransmission(candidate);
      if (Wire.endTransmission()==0) { address=candidate; break; }
    }
    ready_=address && display_.begin(SSD1306_SWITCHCAPVCC,address,false,false);
    if (ready_) { address_=address; asleep_=false; dirty_=true; display_.clearDisplay(); display_.display(); }
    return ready_;
  }
  void end() {
    if (ready_) display_.ssd1306_command(SSD1306_DISPLAYOFF);
    ready_=false; asleep_=false; dirty_=true;
  }
  bool ready() const { return ready_; }
  void update(const DisplayView &view) {
    // The OLED may be powered later than the MCU or lose power. A single probe
    // keeps loop() responsive; a full redraw on a dead bus would block it.
    const uint32_t now=millis();
    if (uint32_t(now-checkedAt_)>=checkIntervalMs) {
      checkedAt_=now;
      if (!ready_) begin();
      else if (!present()) ready_=false;
    }
    if (!ready_) return;
    if (view.idle) {
      if (!asleep_) { display_.ssd1306_command(SSD1306_DISPLAYOFF); asleep_=true; }
      return;
    }
    if (asleep_) { display_.ssd1306_command(SSD1306_DISPLAYON); asleep_=false; dirty_=true; }
    if (!dirty_ && equal(view,last_)) return;
    if (!present()) { ready_=false; return; }
    last_=view; dirty_=false;
    display_.clearDisplay();
    display_.setTextColor(SSD1306_WHITE);
    display_.setTextSize(1);
    display_.setCursor(0,0);
    display_.print("MODE: "); display_.println(modeName(view.mode));
    display_.print("Wi-Fi: "); display_.println(view.wifi?"ON":"OFF");
    if (view.mode==Mode::Login || view.mode==Mode::Locked || view.pinChange) {
      if (view.pinChange) display_.println("CHANGE PIN");
      display_.print("PIN: ");
      for (uint8_t i=0;i<view.pinEntered && i<6;++i) display_.print('*');
      display_.println();
    } else if (view.mode==Mode::Message) {
      display_.print("Draft: "); display_.println(view.draftLength);
      display_.print("Step: ");
      display_.println(view.messageStep);
      display_.print("Unread: "); display_.println(view.unread);
      display_.print("Inbox: "); display_.println(view.inbox);
      display_.print("Delivery: "); display_.println(view.delivery?view.delivery:"--");
    } else {
      display_.print("Lesson: "); display_.println(view.lesson);
      display_.print("Progress: "); display_.println(view.progress);
      display_.print("Unread: "); display_.println(view.unread);
      display_.print("Delivery: "); display_.println(view.delivery?view.delivery:"--");
    }
    if (view.error) display_.println("ERROR");
    display_.display();
  }
  void showHardwareTest(const char *event,uint8_t mask,bool sdReady,bool audioReady) {
    if (!ready_) return;
    asleep_=false; dirty_=true;
    display_.clearDisplay(); display_.setTextColor(SSD1306_WHITE);
    display_.setTextSize(1); display_.setCursor(0,0);
    display_.println("BRAILLE BUDDY"); display_.println("HARDWARE TEST");
    display_.print("Button: "); display_.println(event?event:"-");
    display_.print("Mask: "); display_.println(mask);
    display_.print("SD: "); display_.println(sdReady?"READY":"MISSING");
    display_.print("Audio: "); display_.println(audioReady?"READY":"MISSING");
    display_.display();
  }
 private:
  static constexpr uint32_t checkIntervalMs=5000;
  bool present() { Wire.beginTransmission(address_); return Wire.endTransmission()==0; }
  static bool equal(const DisplayView &a,const DisplayView &b) {
    return a.mode==b.mode && a.wifi==b.wifi && a.error==b.error &&
           a.lesson==b.lesson && a.progress==b.progress &&
           a.pinChange==b.pinChange && a.unread==b.unread && a.pinEntered==b.pinEntered &&
           a.draftLength==b.draftLength &&
           strcmp(a.messageStep,b.messageStep)==0 && strcmp(a.inbox,b.inbox)==0 &&
           strcmp(a.delivery?a.delivery:"",b.delivery?b.delivery:"")==0;
  }
  Adafruit_SSD1306 display_{128,64,&Wire,-1};
  DisplayView last_{};
  uint32_t checkedAt_=0;
  uint8_t address_=0;
  bool ready_=false, asleep_=false, dirty_=true;
};
}
