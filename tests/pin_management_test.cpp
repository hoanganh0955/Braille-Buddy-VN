#include <assert.h>
#include "../firmware/AuthenticationManager.h"
#include "../firmware/PinResetGesture.h"
#include "../firmware/StateMachine.h"
using namespace bb;
using Result=AuthenticationManager::Result;
using Reset=PinResetGesture::Event;

static InputEvent digit(char value) {
  const uint8_t masks[10]={26,1,3,9,25,17,11,27,19,10};
  return {Key::Submit,Gesture::Short,masks[value-'0']};
}
static Result login(AuthenticationManager &a,const char *pin,uint32_t now=0) {
  Result r=Result::None; for (;*pin;++pin) r=a.consume(digit(*pin),now); return r;
}
static Result change(AuthenticationManager &a,const char *pin,uint32_t now=0) {
  Result r=Result::None; for (;*pin;++pin) r=a.consumeChange(digit(*pin),now); return r;
}
static bool opens(const char *pin) { // as after a restart
  AuthenticationManager a; assert(a.begin(0)); return login(a,pin)==Result::Unlocked;
}

int main() {
  AuthenticationManager a; assert(a.begin(0));
  assert(!a.beginChange() && !a.canReset());
  assert(login(a,"111111")==Result::SetupRepeat);
  assert(login(a,"222222")==Result::SetupMismatch && !a.configured());
  assert(login(a,"123450")==Result::SetupRepeat);
  assert(login(a,"123450")==Result::Unlocked && a.configured());
  assert(opens("123450") && !opens("123451") && opens("123450"));

  // Successful change.
  assert(a.beginChange() && a.changing());
  assert(change(a,"123450")==Result::OldAccepted);
  assert(change(a,"987654")==Result::SetupRepeat);
  assert(opens("123450")); // interrupted here, the old PIN still works
  assert(change(a,"987654")==Result::Changed && !a.changing());
  assert(opens("987654") && !opens("123450") && opens("987654"));

  // Mismatch asks for the new PIN again; cancelling keeps the current PIN.
  assert(a.beginChange() && change(a,"987654")==Result::OldAccepted);
  assert(change(a,"111111")==Result::SetupRepeat);
  assert(change(a,"222222")==Result::SetupMismatch && a.changing());
  assert(change(a,"111")==Result::DigitAccepted);
  a.cancelChange(); assert(!a.changing() && a.entered()==0 && opens("987654"));

  // Invalid cells and corrections do not consume a digit.
  assert(a.beginChange());
  assert(a.consumeChange({Key::Submit,Gesture::Short,4},0)==Result::InvalidDigit && a.entered()==0);
  a.consumeChange(digit('9'),0);
  a.consumeChange({Key::Study,Gesture::Long,0},0); assert(a.entered()==0);
  a.cancelChange();

  // A failed write leaves the old PIN in place.
  assert(a.beginChange() && change(a,"987654")==Result::OldAccepted);
  assert(change(a,"555555")==Result::SetupRepeat);
  Preferences::failWrites()=true;
  assert(change(a,"555555")==Result::StorageError && !a.changing());
  assert(!a.resetPin() && a.configured());
  Preferences::failWrites()=false;
  assert(opens("987654"));

  // Guessing the old PIN through the change screen hits the same lockout.
  assert(a.begin(0) && a.beginChange());
  for (int i=0;i<4;++i) assert(change(a,"000000",1000)==Result::Wrong && a.changing());
  assert(change(a,"000000",1000)==Result::Locked && !a.changing());
  assert(a.locked(60000) && login(a,"987654",60000)==Result::Locked);
  assert(login(a,"987654",61001)==Result::Unlocked);

  // Reset removes only the PIN record and allows fresh setup; other keys stay.
  Preferences::store()["progress"]={1,2,3};
  assert(a.canReset() && a.resetPin() && !a.configured());
  assert(!Preferences::store().count("pin_record") && Preferences::store().count("progress"));
  AuthenticationManager fresh; assert(fresh.begin(0) && !fresh.configured());
  assert(login(fresh,"246800")==Result::SetupRepeat && login(fresh,"246800")==Result::Unlocked);
  // A damaged record fails closed but can be reset.
  Preferences::store()["pin_record"][5]^=1;
  AuthenticationManager damaged; assert(!damaged.begin(0) && damaged.canReset());
  assert(login(damaged,"246800")==Result::StorageError);
  assert(damaged.resetPin() && login(damaged,"135790")==Result::SetupRepeat);

  const uint16_t all=PinResetGesture::buttons;
  auto warned=[&](PinResetGesture &g) {
    assert(g.tick(0,all,true)==Reset::None && g.tick(9999,all,true)==Reset::None);
    assert(g.tick(10000,all,true)==Reset::Warn);
  };
  { PinResetGesture g; warned(g); // keeping the buttons down never confirms
    assert(g.tick(20000,all,true)==Reset::None && g.tick(59999,all,true)==Reset::None); }
  { PinResetGesture g; warned(g); g.tick(11000,0,true); g.tick(12000,all,true);
    assert(g.tick(14999,all,true)==Reset::None && g.tick(15000,all,true)==Reset::Confirmed && !g.active()); }
  { PinResetGesture g; warned(g); g.tick(11000,0,true);
    assert(g.tick(12000,1,true)==Reset::Cancelled && !g.active()); }
  { PinResetGesture g; warned(g); g.tick(11000,0,true);
    assert(g.tick(70000,0,true)==Reset::Cancelled); }
  { PinResetGesture g; warned(g); g.tick(11000,0,true); // an interrupted hold restarts
    g.tick(12000,all,true); g.tick(14000,0x0C0,true); g.tick(14100,all,true);
    assert(g.tick(17000,all,true)==Reset::None && g.tick(17100,all,true)==Reset::Confirmed); }
  { PinResetGesture g; g.tick(0,0x0C0,true); assert(g.tick(20000,0x0C0,true)==Reset::None);
    g.tick(20001,all|1,true); assert(g.tick(40000,all|1,true)==Reset::None);
    assert(g.tick(60000,all,false)==Reset::None && g.tick(80000,all,false)==Reset::None); }
  { PinResetGesture g; warned(g); assert(g.tick(10001,0,false)==Reset::None && !g.active()); }

  StateMachine s; s.begin(0); s.localPinAuthenticated(0); s.lock(5);
  assert(s.mode()==Mode::Locked && !s.idle());
}
