#pragma once
#include <stdint.h>
#include "BrailleConfig.h"

namespace bb {
enum class Key : uint8_t { Study=6, Practice=7, Submit=8 };
enum class Gesture : uint8_t { Short, Double, Long };
struct InputEvent { Key key; Gesture gesture; uint8_t chord; };

// pressed bit i corresponds to dot i+1; 6/7/8 are Study/Practice/Submit.
// The caller samples GPIOs every loop. Events are bounded and dropped on overflow.
class InputManager {
 public:
  void begin(uint32_t now, uint16_t pressed) {
    for (uint8_t i=0; i<9; ++i) {
      buttons_[i].raw = buttons_[i].stable = (pressed >> i) & 1U;
      buttons_[i].changed = now;
      buttons_[i].down = now;
      buttons_[i].longSent = false;
    }
    armed_ = false; releasedAt_ = now; suppress_ = true;
    pending_ = false; head_ = tail_ = 0; chord_ = rawChord_ = 0;
  }

  void suppressUntilRelease() {
    suppress_ = true; armed_ = false; pending_ = false;
    released_ = false;
    head_ = tail_ = 0;
  }
  void cancelPending() { pending_ = false; }
  bool armed() const { return armed_ && !suppress_; }

  void tick(uint32_t now, uint16_t pressed, bool allowDouble) {
    if (suppress_) {
      // A wake or boot gesture is fully consumed, including its release.
      if (pressed == 0) {
        if (!released_) { released_ = true; releasedAt_ = now; }
        if (uint32_t(now-releasedAt_) >= timing::debounce_ms) {
          suppress_ = false; armed_ = true;
          for (auto &b: buttons_) { b.raw = b.stable = false; b.changed = now; }
        }
      } else released_ = false;
      return;
    }
    if (pending_ && (!allowDouble || uint32_t(now-pendingAt_) > timing::double_ms)) {
      push({Key::Submit, Gesture::Short, 0}); pending_ = false;
    }
    for (uint8_t i=0; i<9; ++i) {
      Button &b = buttons_[i];
      const bool raw = (pressed >> i) & 1U;
      if (raw != b.raw) {
        b.raw = raw; b.changed = now;
        if (i==8 && raw) rawChord_=uint8_t(pressed&0x3fU);
      }
      if (raw != b.stable && uint32_t(now-b.changed) >= timing::debounce_ms) {
        b.stable = raw;
        if (i<6) {
          if (pending_) { push({Key::Submit,Gesture::Short,0}); pending_=false; }
        } else if (raw) {
          b.down = now; b.longSent = false;
          if (i==8) chord_ = uint8_t(rawChord_|stableDots());
          if (i!=8 && pending_) { push({Key::Submit,Gesture::Short,0}); pending_=false; }
        } else if (!b.longSent) {
          if (i==8) submitShort(now, allowDouble);
          else push({static_cast<Key>(i),Gesture::Short,0});
        }
      }
      if (i>=6 && b.stable && !b.longSent && uint32_t(now-b.down)>=timing::long_ms) {
        b.longSent = true;
        if (pending_) { push({Key::Submit,Gesture::Short,0}); pending_=false; }
        push({static_cast<Key>(i),Gesture::Long,i==8 ? chord_ : uint8_t(0)});
      }
    }
  }

  bool pop(InputEvent &out) {
    if (head_==tail_) return false;
    out=queue_[tail_]; tail_=(tail_+1)%capacity; return true;
  }

 private:
  struct Button { bool raw=false, stable=false, longSent=false; uint32_t changed=0, down=0; };
  static constexpr uint8_t capacity=8;
  Button buttons_[9]; InputEvent queue_[capacity]{};
  uint8_t head_=0, tail_=0, chord_=0, rawChord_=0;
  bool armed_=false, suppress_=true, released_=false, pending_=false;
  uint32_t releasedAt_=0, pendingAt_=0;

  uint8_t stableDots() const {
    uint8_t result=0;
    for (uint8_t i=0;i<6;++i) if (buttons_[i].stable) result |= uint8_t(1U<<i);
    return result;
  }
  void push(InputEvent e) {
    const uint8_t next=(head_+1)%capacity;
    if (next!=tail_) { queue_[head_]=e; head_=next; }
  }
  void submitShort(uint32_t now, bool allowDouble) {
    if (chord_ || !allowDouble) { 
      if (pending_) { push({Key::Submit,Gesture::Short,0}); pending_=false; }
      push({Key::Submit,Gesture::Short,chord_}); return;
    }
    if (pending_ && uint32_t(now-pendingAt_)<=timing::double_ms) {
      pending_=false; push({Key::Submit,Gesture::Double,0});
    } else { pending_=true; pendingAt_=now; }
  }
};
}
