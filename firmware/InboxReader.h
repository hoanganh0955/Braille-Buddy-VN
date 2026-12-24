#pragma once
#include <stddef.h>
#include <stdint.h>

namespace bb {
// One incoming message as 16 kHz mono PCM16. It lives in RAM only, never on SD.
struct MessageAudio {
  uint8_t *data=nullptr;
  uint32_t bytes=0,seq=0;
  char id[101]{},contact[101]{}; // contact: whom a reply goes to
};
enum class InboxFetch : uint8_t { Idle, Pending, Ready, Empty, NoSpeech, Failed };

// Study: hear (or repeat) the message. Practice: go to the next unread one.
// A message is acknowledged only after it has been played to the end.
template <typename Network,typename Audio>
class InboxReader {
 public:
  InboxReader(Network &network,Audio &audio):network_(network),audio_(audio) {}
  void listen() {
    if (loading()) { audio_.testTone(); return; }
    if (current_.data) play();
    else request();
  }
  void next() {
    if (loading()) { audio_.testTone(); return; }
    request();
  }
  bool loading() const { return wanted_ || waiting_; }
  bool loaded() const { return current_.data!=nullptr; }
  const char *contact() const { return current_.contact; }
  // Call every loop, in every mode: late results must be freed.
  void tick() {
    if (wanted_ && network_.requestMessage(after_)) { wanted_=false; waiting_=true; }
    MessageAudio incoming;
    const InboxFetch result=network_.takeMessage(incoming);
    if (result!=InboxFetch::Idle && result!=InboxFetch::Pending) {
      if (!waiting_) network_.releaseMessage(incoming);
      else {
        waiting_=false;
        if (result==InboxFetch::Ready) {
          current_=incoming; after_=incoming.seq; acknowledged_=false; play();
        } else if (result==InboxFetch::Empty) {
          after_=0; // skipped messages are offered again next time
          audio_.enqueue("/audio/system/inbox_empty.wav");
        } else audio_.enqueue(result==InboxFetch::NoSpeech?"/audio/system/tts_unavailable.wav":
                                                          "/audio/system/network_error.wav");
      }
    }
    if (current_.data && audio_.takeMemoryCompleted() && !acknowledged_) {
      network_.acknowledge(current_.id); acknowledged_=true;
    }
  }
  // Leaving the mode, locking or typing drops the private audio at once.
  void leave() {
    wanted_=waiting_=false; after_=0;
    release();
  }
 private:
  void request() {
    audio_.interrupt();
    release();
    audio_.testTone(); // immediate feedback: loading takes a few seconds
    wanted_=true;
  }
  void play() {
    audio_.interrupt();
    audio_.enqueueMemory(current_.data,current_.bytes);
  }
  void release() {
    if (!current_.data) return;
    audio_.dropMemory(); // the player must let go of the buffer first
    network_.releaseMessage(current_);
    current_=MessageAudio{};
  }
  Network &network_;
  Audio &audio_;
  MessageAudio current_{};
  uint32_t after_=0;
  bool wanted_=false,waiting_=false,acknowledged_=false;
};
}
