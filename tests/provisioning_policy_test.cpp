#include <cassert>
#include "../firmware/ProvisioningPolicy.h"
#include "../firmware/StateMachine.h"

int main() {
  using namespace bb;
  assert(validBackendUrl("https://example.org/api"));
  assert(!validBackendUrl("http://example.org"));
  assert(!validBackendUrl("https://u@example.org"));
  assert(!validBackendUrl("https://example.org/#fragment"));
  assert(validDeviceId("device-1"));
  assert(!validDeviceId("device/1"));
  assert(validDeviceToken("device-token-0123456789"));
  assert(!validDeviceToken("short"));
  ProvisioningWindow window;
  window.open(0xffffff00U);
  assert(window.active(0xffffff10U,true));
  assert(!window.active(0xffffff10U,false));
  assert(!window.active(0xffffff00U+60000U,true));
  window.close(); assert(!window.active(0xffffff10U,true));
  StateMachine state;
  state.begin(0);
  assert(!state.handle({Key::Submit,Gesture::Long,0},1));
  assert(state.mode()==Mode::Login);
  state.localPinAuthenticated(2);
  assert(state.handle({Key::Submit,Gesture::Long,0},3));
  assert(state.mode()==Mode::Settings);
  assert(!state.allowDouble());
  assert(state.handle({Key::Practice,Gesture::Long,0},4));
  assert(state.mode()==Mode::Home);
  assert(state.handle({Key::Submit,Gesture::Long,0},5));
  state.tick(120006);
  assert(state.mode()==Mode::Locked);
  assert(!state.handle({Key::Submit,Gesture::Long,0},120007));
}
