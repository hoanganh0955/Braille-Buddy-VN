#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "InboxReader.h"

namespace bb {
enum class SendResult : uint8_t { Idle, Pending, Sent, Mock, Failed, Unknown };
enum class SenderEvent : uint8_t { None, ReviewPlayed, ReviewFailed, PickFailed, Delivered };

// Reads the draft aloud and sends it once after a physical confirmation.
// The key makes a repeated request harmless: it stays the same until the text
// changes or the server gave a definite answer.
template <typename Network,typename Audio>
class MessageSender {
 public:
  MessageSender(Network &network,Audio &audio):network_(network),audio_(audio) {}
  // contact and text must stay valid and unchanged until stopReading().
  void read(const char *contact,const char *text,bool confirm) {
    stopReading();
    audio_.interrupt();
    audio_.testTone(); // immediate feedback: speech takes a few seconds
    contact_=contact; text_=text; confirm_=confirm; wanted_=true;
  }
  // Goes through the allowed contacts by name; the server wraps the index around.
  void browse(int step) {
    stopReading();
    audio_.interrupt();
    audio_.testTone();
    index_=step?int16_t(index_+step):0;
    browsing_=wanted_=true; confirm_=false;
  }
  // The person whose name is being read; empty while the name is loading.
  const char *candidate() const { return browsing_?speech_.contact:""; }
  void stopReading() {
    wanted_=waiting_=browsing_=false;
    if (!speech_.data) return;
    audio_.dropMemory(); // the player must let go of the buffer first
    network_.releaseMessage(speech_);
  }
  void draftChanged() { stopReading(); key_[0]=0; }
  void send(const char *contact,const char *text) {
    if (sending()) return;
    stopReading(); audio_.interrupt(); audio_.testTone();
    if (!key_[0]) network_.newKey(key_);
    contact_=contact; text_=text; sendWanted_=true;
  }
  bool sending() const { return sendWanted_ || sendWaiting_; }
  const char *delivery() const {
    if (sending()) return "SENDING";
    switch (last_) {
      case SendResult::Sent: return "SENT";
      case SendResult::Mock: return "MOCK";
      case SendResult::Failed: return "FAILED";
      case SendResult::Unknown: return "UNKNOWN";
      default: return "--";
    }
  }
  // Call every loop. While locked, a send result waits until the user is back.
  SenderEvent tick(bool unlocked) {
    if (wanted_ && (browsing_?network_.requestContact(index_,index_==0):
                              network_.requestSpeech(contact_,text_,confirm_))) { wanted_=false; waiting_=true; }
    MessageAudio incoming;
    const InboxFetch speech=network_.takeSpeech(incoming);
    if (speech!=InboxFetch::Idle && speech!=InboxFetch::Pending) {
      if (!waiting_) network_.releaseMessage(incoming); // stopped in the meantime
      else {
        waiting_=false;
        if (speech==InboxFetch::Ready) {
          speech_=incoming;
          audio_.interrupt();
          audio_.enqueueMemory(speech_.data,speech_.bytes);
        } else {
          audio_.enqueue(speech==InboxFetch::Empty?"/audio/system/contact_missing.wav":
                         speech==InboxFetch::NoSpeech?"/audio/system/tts_unavailable.wav":
                                                      "/audio/system/network_error.wav");
          if (browsing_) { browsing_=false; return SenderEvent::PickFailed; }
          if (confirm_) return SenderEvent::ReviewFailed;
        }
      }
    }
    if (speech_.data && audio_.takeMemoryCompleted() && confirm_) return SenderEvent::ReviewPlayed;
    if (!unlocked) return SenderEvent::None;
    if (sendWanted_ && network_.requestSend(key_,contact_,text_)) { sendWanted_=false; sendWaiting_=true; }
    if (!sendWaiting_) return SenderEvent::None;
    const SendResult result=network_.takeSend();
    if (result==SendResult::Idle || result==SendResult::Pending) return SenderEvent::None;
    sendWaiting_=false; last_=result;
    if (result==SendResult::Unknown) { // keep the key: asking again cannot send twice
      audio_.enqueue("/audio/system/message_unknown.wav");
      return SenderEvent::None;
    }
    key_[0]=0;
    if (result==SendResult::Failed) {
      audio_.enqueue("/audio/system/message_failed.wav");
      return SenderEvent::None;
    }
    audio_.enqueue("/audio/system/message_sent.wav");
    return SenderEvent::Delivered;
  }
 private:
  Network &network_;
  Audio &audio_;
  MessageAudio speech_{};
  const char *contact_="",*text_="";
  char key_[33]{};
  SendResult last_=SendResult::Idle;
  int16_t index_=0;
  bool browsing_=false,wanted_=false,waiting_=false,confirm_=false,sendWanted_=false,sendWaiting_=false;
};
}
