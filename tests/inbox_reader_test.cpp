#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include "../firmware/InboxReader.h"
using namespace bb;

struct FakeNetwork {
  bool busy=false; uint32_t after=99; int requests=0,live=0;
  InboxFetch result=InboxFetch::Idle; MessageAudio ready;
  std::vector<std::string> acks;
  bool requestMessage(uint32_t value) { if (busy) return false; busy=true; after=value; ++requests; return true; }
  InboxFetch takeMessage(MessageAudio &out) {
    if (result==InboxFetch::Idle) return busy?InboxFetch::Pending:InboxFetch::Idle;
    const InboxFetch r=result; out=ready; ready=MessageAudio{}; result=InboxFetch::Idle; busy=false; return r;
  }
  void releaseMessage(MessageAudio &m) { if (m.data) { delete[] m.data; --live; } m=MessageAudio{}; }
  void acknowledge(const char *id) { acks.push_back(id); }
  void arrive(uint32_t seq,const char *id) {
    ready.data=new uint8_t[4]; ++live; ready.bytes=4; ready.seq=seq; std::strcpy(ready.id,id);
    result=InboxFetch::Ready;
  }
};
struct FakeAudio {
  const uint8_t *memory=nullptr; bool done=false; int tones=0,plays=0; std::string prompt;
  void interrupt() { memory=nullptr; }
  bool testTone() { ++tones; return true; }
  uint16_t enqueue(const char *path) { prompt=path; return 1; }
  uint16_t enqueueMemory(const uint8_t *data,uint32_t) { memory=data; done=false; ++plays; return 1; }
  void dropMemory() { memory=nullptr; done=false; }
  bool takeMemoryCompleted() { const bool value=done; done=false; return value; }
};

int main() {
  FakeNetwork net; FakeAudio audio; InboxReader<FakeNetwork,FakeAudio> inbox(net,audio);
  inbox.tick(); assert(net.requests==0);
  inbox.listen(); assert(audio.tones==1 && inbox.loading());
  inbox.tick(); assert(net.requests==1 && net.after==0);
  inbox.listen(); inbox.next(); inbox.tick(); assert(net.requests==1); // impatient presses
  net.arrive(5,"m5"); inbox.tick();
  assert(audio.memory && inbox.loaded() && net.acks.empty());          // not read yet
  audio.done=true; inbox.tick(); inbox.tick();
  assert(net.acks.size()==1 && net.acks[0]=="m5");
  inbox.listen(); assert(audio.plays==2 && net.requests==1);           // replay without network
  audio.done=true; inbox.tick(); assert(net.acks.size()==1);           // acknowledged once
  inbox.next(); assert(!audio.memory && net.live==0);
  inbox.tick(); assert(net.after==5);
  net.arrive(6,"m6"); inbox.tick();
  inbox.next(); inbox.tick(); assert(net.acks.size()==1 && net.after==6); // skipped: stays unread
  net.result=InboxFetch::Empty; inbox.tick();
  assert(audio.prompt=="/audio/system/inbox_empty.wav" && !inbox.loading());
  inbox.listen(); inbox.tick(); assert(net.after==0);                  // skipped one comes back
  inbox.leave(); net.arrive(6,"m6"); inbox.tick();                     // late result after locking
  assert(net.live==0 && !audio.memory && !inbox.loaded());
  // Left and returned while an old request was still running.
  inbox.listen(); inbox.tick(); inbox.leave(); inbox.listen(); inbox.tick();
  net.arrive(6,"old"); inbox.tick(); assert(!inbox.loaded() && net.live==0);
  inbox.tick(); net.arrive(6,"m6"); inbox.tick(); assert(inbox.loaded());
  inbox.leave(); assert(!audio.memory && net.live==0);
  audio.done=true; inbox.tick(); assert(net.acks.size()==1);
  inbox.listen(); inbox.tick(); net.result=InboxFetch::Failed; inbox.tick();
  assert(audio.prompt=="/audio/system/network_error.wav");
  inbox.listen(); inbox.tick(); net.result=InboxFetch::NoSpeech; inbox.tick();
  assert(audio.prompt=="/audio/system/tts_unavailable.wav");
}
