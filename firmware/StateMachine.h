#pragma once
#include <stdint.h>
#include "InputManager.h"

namespace bb {
enum class Mode : uint8_t { Boot, Login, Home, Study, Practice, Message, AiReview, Settings, Locked };

class StateMachine {
 public:
  void begin(uint32_t now) { mode_=Mode::Login; previous_=Mode::Home; lastInput_=now; idle_=false; lessonSelecting_=false; }
  Mode mode() const { return mode_; }
  bool idle() const { return idle_; }
  bool lessonSelecting() const { return mode_==Mode::Study && lessonSelecting_; }
  void confirmLessonSelection() { if (mode_==Mode::Study) lessonSelecting_=false; }
  void beginLessonSelection() { if (mode_==Mode::Study) lessonSelecting_=true; }
  void finishStudy() { if (mode_==Mode::Study) { mode_=Mode::Home; lessonSelecting_=false; } }
  bool exitMessage(uint32_t now) {
    if (mode_!=Mode::Message) return false;
    mode_=previous_; lastInput_=now; idle_=false; return true;
  }
  // Too many wrong PIN entries while changing the PIN.
  void lock(uint32_t now) { mode_=Mode::Locked; lessonSelecting_=false; lastInput_=now; idle_=false; }
  void noteLocalActivity(uint32_t now) { lastInput_=now; idle_=false; }
  bool allowDouble() const {
    return mode_==Mode::Home || (mode_==Mode::Study && !lessonSelecting_) ||
           mode_==Mode::Practice || mode_==Mode::Message;
  }
  // Called only by an authenticated local PIN manager, never by serial/network/voice.
  void localPinAuthenticated(uint32_t now) { mode_=Mode::Home; lastInput_=now; idle_=false; }
  void tick(uint32_t now,bool audioBusy=false) {
    if (mode_!=Mode::Login && mode_!=Mode::Locked && uint32_t(now-lastInput_)>=timing::lock_ms) {
      mode_=Mode::Locked; idle_=true;
    } else if (audioBusy) idle_=false;
    else if (uint32_t(now-lastInput_)>=timing::idle_ms) idle_=true;
  }
  // Returns true when a mode transition invalidates pending input gestures.
  bool handle(InputEvent e, uint32_t now) {
    if (idle_) { idle_=false; lastInput_=now; return false; }
    lastInput_=now;
    const Mode before=mode_;
    if (mode_==Mode::Login || mode_==Mode::Locked) return false;
    if (e.key==Key::Submit && e.gesture==Gesture::Double && e.chord==0 && allowDouble()) {
      if (mode_==Mode::Message) mode_=previous_;
      else { previous_=mode_; mode_=Mode::Message; }
    } else if (mode_==Mode::Home && e.gesture==Gesture::Short) {
      if (e.key==Key::Study) { mode_=Mode::Study; lessonSelecting_=true; }
      else if (e.key==Key::Practice) mode_=Mode::Practice;
    } else if (mode_==Mode::Home && e.gesture==Gesture::Long &&
               e.key==Key::Submit && e.chord==0) {
      mode_=Mode::Settings;
    } else if (mode_==Mode::Settings && e.gesture==Gesture::Long &&
               e.key==Key::Practice) {
      mode_=Mode::Home;
    } else if ((mode_==Mode::Study || mode_==Mode::Practice) &&
               e.key==Key::Practice && e.gesture==Gesture::Long) {
      mode_=Mode::Home; lessonSelecting_=false;
    } else if (mode_==Mode::Practice && e.key==Key::Study && e.gesture==Gesture::Short) {
      mode_=Mode::Study; lessonSelecting_=true;
    } else if (mode_==Mode::Study && e.key==Key::Study && e.gesture==Gesture::Long) {
      lessonSelecting_=true;
    }
    return before!=mode_;
  }
 private:
  Mode mode_=Mode::Boot, previous_=Mode::Home;
  uint32_t lastInput_=0;
  bool idle_=false,lessonSelecting_=false;
};

inline const char* modeName(Mode mode) {
  switch (mode) {
    case Mode::Boot: return "BOOT";
    case Mode::Login: return "LOGIN";
    case Mode::Home: return "HOME";
    case Mode::Study: return "STUDY";
    case Mode::Practice: return "PRACTICE";
    case Mode::Message: return "MESSAGE";
    case Mode::AiReview: return "AI REVIEW";
    case Mode::Settings: return "SETTINGS";
    case Mode::Locked: return "LOCKED";
  }
  return "ERROR";
}
}
