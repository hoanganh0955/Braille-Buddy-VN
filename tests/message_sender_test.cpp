#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include "../firmware/MessageSender.h"
using namespace bb;

struct FakeNetwork {
  InboxFetch speech=InboxFetch::Idle; SendResult sendState=SendResult::Idle;
  int speeches=0,live=0,keys=0; bool confirm=false; MessageAudio ready;
  std::vector<std::string> sent; // key|contact|text
  bool freeSlot() const { return speech==InboxFetch::Idle && sendState==SendResult::Idle; }
  bool requestSpeech(const char *,const char *,bool c) {
    if (!freeSlot()) return false;
    speech=InboxFetch::Pending; confirm=c; ++speeches; return true;
  }
  int index=-1; bool hint=false;
  bool requestContact(int16_t i,bool h) {
    if (!freeSlot()) return false;
    speech=InboxFetch::Pending; index=i; hint=h; return true;
  }
  InboxFetch takeSpeech(MessageAudio &out) {
    const InboxFetch r=speech;
    if (r==InboxFetch::Idle || r==InboxFetch::Pending) return r;
    out=ready; ready=MessageAudio{}; speech=InboxFetch::Idle; return r;
  }
  void releaseMessage(MessageAudio &m) { if (m.data) { delete[] m.data; --live; } m=MessageAudio{}; }
  void newKey(char out[33]) { std::strcpy(out,("key"+std::to_string(++keys)).c_str()); }
  bool requestSend(const char *key,const char *contact,const char *text) {
    if (!freeSlot()) return false;
    sendState=SendResult::Pending; sent.push_back(std::string(key)+"|"+contact+"|"+text); return true;
  }
  SendResult takeSend() {
    const SendResult r=sendState;
    if (r!=SendResult::Pending) sendState=SendResult::Idle;
    return r;
  }
  void spoken() { ready.data=new uint8_t[4]; ++live; ready.bytes=4; speech=InboxFetch::Ready; }
};
struct FakeAudio {
  const uint8_t *memory=nullptr; bool done=false; std::string prompt;
  void interrupt() { memory=nullptr; }
  bool testTone() { return true; }
  uint16_t enqueue(const char *path) { prompt=path; return 1; }
  uint16_t enqueueMemory(const uint8_t *data,uint32_t) { memory=data; done=false; return 1; }
  void dropMemory() { memory=nullptr; done=false; }
  bool takeMemoryCompleted() { const bool value=done; done=false; return value; }
};

int main() {
  FakeNetwork net; FakeAudio audio; MessageSender<FakeNetwork,FakeAudio> sender(net,audio);
  // The confirmation opens only after the whole review was played.
  sender.read("me","xin",true);
  assert(sender.tick(true)==SenderEvent::None && net.speeches==1 && net.confirm);
  net.spoken(); assert(sender.tick(true)==SenderEvent::None && audio.memory);
  audio.done=true; assert(sender.tick(true)==SenderEvent::ReviewPlayed);
  assert(sender.tick(true)==SenderEvent::None && net.sent.empty());
  // One send, even with repeated presses.
  sender.send("me","xin"); assert(net.live==0 && !audio.memory);
  sender.send("me","xin"); sender.tick(true); sender.send("me","xin"); sender.tick(true);
  assert(net.sent.size()==1 && net.sent[0]=="key1|me|xin" && !std::strcmp(sender.delivery(),"SENDING"));
  // An unclear result keeps the key, so asking again cannot send twice.
  net.sendState=SendResult::Unknown; assert(sender.tick(true)==SenderEvent::None);
  assert(audio.prompt=="/audio/system/message_unknown.wav" && !sender.sending());
  sender.send("me","xin"); sender.tick(true); assert(net.sent.back()=="key1|me|xin");
  // Locked: the result waits for the user.
  net.sendState=SendResult::Sent; audio.prompt.clear();
  assert(sender.tick(false)==SenderEvent::None && audio.prompt.empty());
  assert(sender.tick(true)==SenderEvent::Delivered && !std::strcmp(sender.delivery(),"SENT"));
  assert(audio.prompt=="/audio/system/message_sent.wav");
  // The next message, a definite failure and an edited draft get new keys.
  sender.send("me","hai"); sender.tick(true); assert(net.sent.back()=="key2|me|hai");
  net.sendState=SendResult::Failed; assert(sender.tick(true)==SenderEvent::None);
  assert(audio.prompt=="/audio/system/message_failed.wav");
  sender.send("me","hai"); sender.tick(true); assert(net.sent.back()=="key3|me|hai");
  net.sendState=SendResult::Unknown; sender.tick(true); sender.draftChanged();
  sender.send("me","ba"); sender.tick(true); assert(net.sent.back()=="key4|me|ba");
  net.sendState=SendResult::Mock; assert(sender.tick(true)==SenderEvent::Delivered);
  assert(!std::strcmp(sender.delivery(),"MOCK"));
  // Plain reading never opens a confirmation; stopping frees late audio.
  sender.read("","a",false); sender.tick(true); net.spoken(); sender.tick(true);
  audio.done=true; assert(sender.tick(true)==SenderEvent::None);
  sender.read("me","a",true); assert(net.live==0); sender.tick(true); sender.stopReading();
  net.spoken(); assert(sender.tick(true)==SenderEvent::None && net.live==0 && !audio.memory);
  sender.read("me","a",true); sender.tick(true); net.speech=InboxFetch::NoSpeech;
  assert(sender.tick(true)==SenderEvent::ReviewFailed);
  assert(audio.prompt=="/audio/system/tts_unavailable.wav" && net.sent.size()==5);
  // Going through the names; only a name that has arrived can be chosen.
  sender.browse(0); sender.tick(true); assert(net.index==0 && net.hint && !*sender.candidate());
  net.spoken(); std::strcpy(net.ready.contact,"lan"); sender.tick(true);
  assert(!std::strcmp(sender.candidate(),"lan"));
  audio.done=true; assert(sender.tick(true)==SenderEvent::None);
  sender.browse(1); assert(!*sender.candidate() && net.live==0);
  sender.browse(1); sender.tick(true); assert(net.index==2 && !net.hint);
  sender.browse(-1); net.spoken(); std::strcpy(net.ready.contact,"old"); sender.tick(true); // late answer
  assert(!*sender.candidate() && net.live==0); sender.tick(true); assert(net.index==1);
  net.speech=InboxFetch::Empty; assert(sender.tick(true)==SenderEvent::PickFailed);
  assert(audio.prompt=="/audio/system/contact_missing.wav");
}
