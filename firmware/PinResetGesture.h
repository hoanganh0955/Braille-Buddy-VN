#pragma once
#include <stdint.h>

namespace bb {
// Forgotten-PIN recovery without a display, network or PC. Hold Study, Practice
// and Submit (no dots) for 10 s to hear the warning, release everything, then
// hold the same three for 3 s to confirm. Works on raw button bits.
class PinResetGesture {
 public:
  enum class Event : uint8_t { None, Warn, Confirmed, Cancelled };
  static constexpr uint16_t buttons=0x1C0;
  static constexpr uint32_t warnMs=10000,confirmMs=3000,windowMs=60000;
  Event tick(uint32_t now,uint16_t pressed,bool allowed) {
    if (!allowed) { reset(); return Event::None; }
    const bool held=pressed==buttons;
    if (!held) holding_=false;
    else if (!holding_) { holding_=true; since_=now; }
    const uint32_t duration=holding_?uint32_t(now-since_):0;
    if (stage_==Stage::Idle) {
      if (!holding_ || duration<warnMs) return Event::None;
      stage_=Stage::Release; warnedAt_=now; return Event::Warn;
    }
    if ((pressed&0x3fU) || uint32_t(now-warnedAt_)>=windowMs) {
      reset(); return Event::Cancelled;
    }
    if (stage_==Stage::Release) {
      if (!pressed) stage_=Stage::Confirm;
      return Event::None;
    }
    if (holding_ && duration>=confirmMs) { reset(); return Event::Confirmed; }
    return Event::None;
  }
  bool active() const { return stage_!=Stage::Idle; }
 private:
  enum class Stage : uint8_t { Idle, Release, Confirm };
  void reset() { stage_=Stage::Idle; holding_=false; }
  Stage stage_=Stage::Idle;
  bool holding_=false;
  uint32_t since_=0,warnedAt_=0;
};
}
