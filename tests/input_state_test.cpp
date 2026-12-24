#include <assert.h>
#include "../firmware/InputManager.h"
#include "../firmware/StateMachine.h"
using namespace bb;

static void settle(InputManager &m,uint32_t &t,uint16_t bits,bool doubles=true) {
  m.tick(t,bits,doubles); t+=36; m.tick(t,bits,doubles); t+=1;
}
static InputEvent next(InputManager &m) { InputEvent e{}; assert(m.pop(e)); return e; }
static void empty(InputManager &m) { InputEvent e{}; assert(!m.pop(e)); }

int main() {
  InputManager m; uint32_t t=0;
  m.begin(t,0); settle(m,t,0); assert(m.armed());
  // A held boot button is suppressed until release.
  m.begin(t,1U<<8); settle(m,t,1U<<8); empty(m);
  settle(m,t,0); assert(m.armed()); empty(m);
  // Debounced chord is captured on Submit down, surviving dot release.
  settle(m,t,1); settle(m,t,1|(1U<<8)); settle(m,t,1U<<8); settle(m,t,0);
  auto e=next(m); assert(e.key==Key::Submit && e.gesture==Gesture::Short && e.chord==1); empty(m);
  // Two empty clicks become one Double; neither yields Short.
  settle(m,t,1U<<8); settle(m,t,0); settle(m,t,1U<<8); settle(m,t,0);
  e=next(m); assert(e.gesture==Gesture::Double); empty(m);
  // A single empty click waits for the window to close.
  settle(m,t,1U<<8); settle(m,t,0); empty(m); t+=351; m.tick(t,0,true);
  e=next(m); assert(e.gesture==Gesture::Short && e.chord==0); empty(m);
  // Long does not emit Short on release.
  settle(m,t,1U<<8); t+=2001; m.tick(t,1U<<8,true);
  e=next(m); assert(e.gesture==Gesture::Long); settle(m,t,0); empty(m);
  // Chord intervening after first click resolves that click and commits chord.
  settle(m,t,1U<<8); settle(m,t,0);
  settle(m,t,1); e=next(m); assert(e.gesture==Gesture::Short && e.chord==0);
  settle(m,t,1|(1U<<8)); settle(m,t,1); e=next(m);
  assert(e.gesture==Gesture::Short && e.chord==1); empty(m);
  settle(m,t,0);
  StateMachine s; s.begin(t); assert(s.mode()==Mode::Login);
  s.localPinAuthenticated(t); assert(s.mode()==Mode::Home);
  s.handle({Key::Study,Gesture::Short,0},t+1);
  assert(s.mode()==Mode::Study && s.lessonSelecting() && !s.allowDouble());
  s.handle({Key::Submit,Gesture::Double,0},t+1);
  assert(s.mode()==Mode::Study);
  s.confirmLessonSelection(); assert(s.allowDouble());
  s.handle({Key::Submit,Gesture::Double,0},t+2); assert(s.mode()==Mode::Message);
  s.handle({Key::Submit,Gesture::Double,0},t+3); assert(s.mode()==Mode::Study);
  s.tick(t+120004); assert(s.mode()==Mode::Locked && s.idle());
  s.handle({Key::Study,Gesture::Short,0},t+120005); assert(s.mode()==Mode::Locked);
  StateMachine audioLock;
  audioLock.begin(0); audioLock.localPinAuthenticated(0);
  audioLock.tick(60001,true); assert(!audioLock.idle());
  audioLock.tick(120001,true); assert(audioLock.mode()==Mode::Locked);
  // Exhaustively check snapshot of every six-dot mask. Empty Submit is a
  // short only in contexts where double recognition is disabled.
  for (uint16_t mask=0; mask<64; ++mask) {
    InputManager each; uint32_t clock=0;
    each.begin(clock,0); settle(each,clock,0);
    settle(each,clock,mask);
    settle(each,clock,mask|(1U<<8));
    settle(each,clock,1U<<8); // release all dots before Submit
    settle(each,clock,0,mask!=0);
    const auto cell=next(each);
    assert(cell.key==Key::Submit && cell.gesture==Gesture::Short && cell.chord==mask);
    empty(each);
  }
  // A wake gesture is consumed in full, even if held past the long threshold.
  InputManager wake; uint32_t clock=0;
  wake.begin(clock,0); settle(wake,clock,0);
  wake.suppressUntilRelease();
  settle(wake,clock,1U<<8); clock+=2500; wake.tick(clock,1U<<8,true);
  settle(wake,clock,0); assert(wake.armed()); empty(wake);
  // Long Study and Practice suppress their release-time Short.
  for (uint8_t key=6;key<=7;++key) {
    InputManager hold; uint32_t at=0;
    hold.begin(at,0); settle(hold,at,0);
    settle(hold,at,1U<<key); at+=2001; hold.tick(at,1U<<key,true);
    const auto longEvent=next(hold);
    assert(longEvent.key==static_cast<Key>(key) && longEvent.gesture==Gesture::Long);
    settle(hold,at,0); empty(hold);
  }
  // A dot transition between two empty clicks prevents a Double.
  InputManager interrupted; uint32_t at=0;
  interrupted.begin(at,0); settle(interrupted,at,0);
  settle(interrupted,at,1U<<8); settle(interrupted,at,0);
  settle(interrupted,at,1); settle(interrupted,at,0);
  assert(next(interrupted).gesture==Gesture::Short);
  settle(interrupted,at,1U<<8); settle(interrupted,at,0); empty(interrupted);
  at+=351; interrupted.tick(at,0,true);
  assert(next(interrupted).gesture==Gesture::Short); empty(interrupted);
  // Release dots inside Submit's 35 ms debounce. The raw press snapshot must
  // still commit a chord and must never become an empty mode-switch click.
  InputManager race; uint32_t raceTime=0;
  race.begin(raceTime,0); settle(race,raceTime,0);
  settle(race,raceTime,3);
  race.tick(raceTime,3|(1U<<8),true);
  race.tick(raceTime+1,1U<<8,true);
  race.tick(raceTime+36,1U<<8,true);
  raceTime+=37;
  settle(race,raceTime,0);
  const auto captured=next(race);
  assert(captured.key==Key::Submit && captured.gesture==Gesture::Short && captured.chord==3);
  empty(race);
  // Wire InputManager events into the state machine: two rapid chords stay in
  // HOME, while two empty Submit clicks enter MESSAGE and another pair exits.
  InputManager pipeline; StateMachine mode; uint32_t when=0;
  pipeline.begin(when,0); settle(pipeline,when,0);
  mode.begin(when); mode.localPinAuthenticated(when);
  for (int i=0;i<2;++i) {
    settle(pipeline,when,1);
    settle(pipeline,when,1U|(1U<<8));
    settle(pipeline,when,1U);
    settle(pipeline,when,0);
    InputEvent event{};
    while (pipeline.pop(event)) mode.handle(event,when);
    assert(mode.mode()==Mode::Home);
  }
  for (int pairs=0;pairs<2;++pairs) {
    settle(pipeline,when,1U<<8); settle(pipeline,when,0);
    settle(pipeline,when,1U<<8); settle(pipeline,when,0);
    InputEvent event{};
    while (pipeline.pop(event)) {
      if (mode.handle(event,when)) pipeline.cancelPending();
    }
    assert(mode.mode()==(pairs==0?Mode::Message:Mode::Home));
  }
  // Auto-lock clears an unfinished empty Submit click before it can be
  // delivered into the PIN context after the double-click window expires.
  InputManager boundary; StateMachine locked; uint32_t edge=0;
  boundary.begin(edge,0); settle(boundary,edge,0);
  locked.begin(edge); locked.localPinAuthenticated(edge);
  settle(boundary,edge,1U<<8); settle(boundary,edge,0); empty(boundary);
  locked.tick(edge+120001);
  assert(locked.mode()==Mode::Locked);
  boundary.suppressUntilRelease();
  edge+=120002; settle(boundary,edge,0);
  boundary.tick(edge+400,0,true); empty(boundary);
  // Login success consumes any already queued next gesture before HOME opens.
  InputManager loginBoundary; uint32_t loginTime=0;
  loginBoundary.begin(loginTime,0); settle(loginBoundary,loginTime,0);
  settle(loginBoundary,loginTime,1U<<8); settle(loginBoundary,loginTime,0,false);
  loginBoundary.suppressUntilRelease();
  settle(loginBoundary,loginTime,0); empty(loginBoundary);
  // Study leaves Practice directly for lesson selection; long Practice still
  // returns HOME.
  StateMachine leave; leave.begin(0); leave.localPinAuthenticated(0);
  assert(leave.handle({Key::Practice,Gesture::Short,0},1) && leave.mode()==Mode::Practice);
  assert(leave.handle({Key::Study,Gesture::Short,0},2));
  assert(leave.mode()==Mode::Study && leave.lessonSelecting());
  assert(leave.handle({Key::Practice,Gesture::Long,0},3) && leave.mode()==Mode::Home);
}
