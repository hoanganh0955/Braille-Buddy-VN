#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <atomic>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include "BackendProfileStore.h"
#include "InboxReader.h"
#include "NetworkResponsePolicy.h"

namespace bb {
// Unread count, message speech and read acknowledgement. HTTP and TLS live in a bounded background task;
// study/input loop never waits for DNS, TCP, TLS or the backend.
class NetworkManager {
 public:
  enum class Status : uint8_t { Unconfigured, Offline, WaitingTime, Healthy,
                                TlsError, HttpError, ResponseError };
  bool begin(const BackendProfileStore &store) {
    const BackendProfile *source=store.profile();
    if (!source) return true; // Offline learning remains valid.
    profile_=*source;
    if (xTaskCreatePinnedToCore(taskEntry,"bb-net",8192,this,1,&task_,0)!=pdPASS) {
      status_=Status::ResponseError; return false;
    }
    return true;
  }
  Status status() const { return status_; }
  const char *statusName() const {
    switch (status_) {
      case Status::Unconfigured: return "UNCONFIGURED";
      case Status::Offline: return "OFFLINE";
      case Status::WaitingTime: return "WAITING_TIME";
      case Status::Healthy: return "HEALTHY";
      case Status::TlsError: return "TLS_ERROR";
      case Status::HttpError: return "HTTP_ERROR";
      case Status::ResponseError: return "RESPONSE_ERROR";
    }
    return "?";
  }
  void setUnlocked(bool value) {
    unlocked_=value;
    if (!value) unread_=0;
  }
  // InboxReader interface, called from loop() only.
  bool requestMessage(uint32_t after) {
    if (fetch_.load(std::memory_order_acquire)!=InboxFetch::Idle) return false;
    if (!task_) { fetch_.store(InboxFetch::Failed); return true; } // no server configured
    after_=after;
    fetch_.store(InboxFetch::Pending,std::memory_order_release);
    xTaskNotifyGive(task_); return true;
  }
  InboxFetch takeMessage(MessageAudio &out) {
    const InboxFetch result=fetch_.load(std::memory_order_acquire);
    if (result==InboxFetch::Idle || result==InboxFetch::Pending) return result;
    if (result==InboxFetch::Ready) { out=message_; message_=MessageAudio{}; }
    fetch_.store(InboxFetch::Idle,std::memory_order_release);
    return result;
  }
  void releaseMessage(MessageAudio &message) {
    if (message.data) heap_caps_free(message.data);
    message=MessageAudio{};
  }
  void acknowledge(const char *id) {
    if (!task_ || !validMessageId(id)) return;
    portENTER_CRITICAL(&ackLock_);
    strcpy(ackId_,id);
    portEXIT_CRITICAL(&ackLock_);
    xTaskNotifyGive(task_);
  }
  // MessageSender interface, called from loop() only. The outgoing text is shared,
  // so neither request starts while the other one is running.
  bool requestSpeech(const char *contact,const char *text,bool confirm) {
    if (!outgoingFree()) return false;
    if (!task_ || !setOutgoing(contact,text)) { speech_.store(InboxFetch::Failed); return true; }
    outConfirm_=confirm; listContacts_=false;
    speech_.store(InboxFetch::Pending,std::memory_order_release);
    xTaskNotifyGive(task_); return true;
  }
  bool requestContact(int16_t index,bool hint) {
    if (!outgoingFree()) return false;
    if (!task_) { speech_.store(InboxFetch::Failed); return true; }
    contactIndex_=index; outConfirm_=hint; listContacts_=true;
    speech_.store(InboxFetch::Pending,std::memory_order_release);
    xTaskNotifyGive(task_); return true;
  }
  InboxFetch takeSpeech(MessageAudio &out) {
    const InboxFetch result=speech_.load(std::memory_order_acquire);
    if (result==InboxFetch::Idle || result==InboxFetch::Pending) return result;
    if (result==InboxFetch::Ready) { out=speechAudio_; speechAudio_=MessageAudio{}; }
    speech_.store(InboxFetch::Idle,std::memory_order_release);
    return result;
  }
  void newKey(char out[33]) {
    for (uint8_t i=0;i<4;++i) snprintf(out+i*8,9,"%08lx",static_cast<unsigned long>(esp_random()));
  }
  bool requestSend(const char *key,const char *contact,const char *text) {
    if (!outgoingFree()) return false;
    if (!task_ || !validMessageId(key) || strlen(key)>=sizeof(outKey_) || !setOutgoing(contact,text)) {
      send_.store(SendResult::Failed); return true;
    }
    strcpy(outKey_,key);
    send_.store(SendResult::Pending,std::memory_order_release);
    xTaskNotifyGive(task_); return true;
  }
  SendResult takeSend() {
    const SendResult result=send_.load(std::memory_order_acquire);
    if (result!=SendResult::Idle && result!=SendResult::Pending)
      send_.store(SendResult::Idle,std::memory_order_release);
    return result;
  }
  uint8_t unreadCount() const { return unlocked_?unread_:0; }
 private:
  static void taskEntry(void *context) {
    static_cast<NetworkManager *>(context)->run();
  }
  void run() {
    bool timeStarted=false,polled=false;
    uint32_t polledAt=0;
    for (;;) {
      // The clock is public, so fetch it before login. SNTP moves to the next
      // server when one does not answer; pool.ntp.org alone proved unreliable.
      if (!timeStarted && WiFi.status()==WL_CONNECTED) {
        configTime(0,0,"time.google.com","time.cloudflare.com","pool.ntp.org");
        timeStarted=true;
      }
      if (!unlocked_) {
        status_=Status::Offline; polled=false; disconnect();
        failRequest(); ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(1000)); continue;
      }
      if (WiFi.status()!=WL_CONNECTED) {
        status_=Status::Offline; polled=false; disconnect();
        failRequest(); ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(1000)); continue;
      }
      // TLS certificate date checks need a plausible wall clock. Never call
      // setInsecure() or proceed when the clock is invalid.
      if (time(nullptr)<1704067200) {
        status_=Status::WaitingTime;
        failRequest(); ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(1000)); continue;
      }
      // One TLS session is kept open while unlocked, so asking often is cheap.
      // Acknowledge first, so that the next request and the count
      // already exclude the message just heard.
      if (sendAcknowledgement()) polled=false;
      if (fetch_.load(std::memory_order_acquire)==InboxFetch::Pending)
        fetch_.store(fetchMessage(),std::memory_order_release);
      if (speech_.load(std::memory_order_acquire)==InboxFetch::Pending)
        speech_.store(listContacts_?fetchContact():fetchSpeech(),std::memory_order_release);
      if (send_.load(std::memory_order_acquire)==SendResult::Pending)
        send_.store(sendMessage(),std::memory_order_release);
      const uint32_t interval=status_==Status::Healthy?pollIntervalMs:retryIntervalMs;
      if (!polled || uint32_t(millis()-polledAt)>=interval) {
        pollUnread(); polled=true; polledAt=millis();
      }
      const uint32_t elapsed=millis()-polledAt;
      ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(elapsed<pollIntervalMs?pollIntervalMs-elapsed:250));
    }
  }
  void failRequest() {
    InboxFetch pending=InboxFetch::Pending;
    fetch_.compare_exchange_strong(pending,InboxFetch::Failed);
    pending=InboxFetch::Pending;
    speech_.compare_exchange_strong(pending,InboxFetch::Failed);
    SendResult waiting=SendResult::Pending; // not posted yet, so nothing was sent
    send_.compare_exchange_strong(waiting,SendResult::Failed);
  }
  void disconnect() {
    if (!connected_) return;
    connected_=false;
    tls_.stop();
  }
  bool open(const String &path,uint16_t timeoutMs) {
    tls_.setCACert(profile_.caPem);
    tls_.setTimeout(timeoutMs);
    String url(profile_.url);
    if (url.endsWith("/")) url.remove(url.length()-1);
    url += path;
    http_.setReuse(true);
    if (!http_.begin(tls_,url)) return false;
    http_.setTimeout(timeoutMs);
    http_.addHeader("Authorization",String("Bearer ")+profile_.token);
    return true;
  }
  // Every request here may safely be repeated. The server can close an idle
  // connection at any time, so a failure on an old one gets one fresh attempt.
  int send(const char *method,const char *body=nullptr) {
    uint8_t *data=reinterpret_cast<uint8_t *>(const_cast<char *>(body)); // only read
    const size_t size=body?strlen(body):0;
    const bool reused=connected_;
    int code=http_.sendRequest(method,data,size);
    if (code<0 && reused) { tls_.stop(); code=http_.sendRequest(method,data,size); }
    connected_=code>0;
    if (!connected_) tls_.stop();
    return code;
  }
  // Reads a short answer that is not used, so that it cannot be mistaken for the
  // answer to the next request on this connection.
  void discardBody() {
    char body[256];
    const int size=http_.getSize();
    if (size==0) return;
    if (size<0 || size>int(sizeof(body)) ||
        readBody(tls_,body,size_t(size),1000,[]() { return uint32_t(millis()); },
                 []() { vTaskDelay(pdMS_TO_TICKS(5)); })!=size_t(size)) disconnect();
  }
  // True after the server confirmed. A failure is retried with the next poll.
  bool sendAcknowledgement() {
    char id[sizeof(ackId_)];
    portENTER_CRITICAL(&ackLock_);
    strcpy(id,ackId_);
    portEXIT_CRITICAL(&ackLock_);
    if (!id[0]) return false;
    if (!open(String("/v1/inbox/")+id+"/ack",3000)) return false;
    const int code=send("POST");
    if (code>0) discardBody();
    http_.end();
    if (code!=200 && code!=404) return false; // 404: the message is gone
    portENTER_CRITICAL(&ackLock_);
    if (!strcmp(id,ackId_)) ackId_[0]=0;
    portEXIT_CRITICAL(&ackLock_);
    return true;
  }
  InboxFetch fetchMessage() {
    // The server may need several seconds to turn the text into speech.
    if (!open(String("/v1/inbox/next-audio?after=")+after_,20000)) return InboxFetch::Failed;
    const char *wanted[]={"X-Message-Id","X-Message-Seq","X-Contact-Id"};
    http_.collectHeaders(wanted,3);
    const int code=send("GET");
    InboxFetch result=InboxFetch::Failed;
    if (code==204) result=InboxFetch::Empty;
    else if (code>0 && code!=200) {
      if (code==503) result=InboxFetch::NoSpeech;
      discardBody();
    } else if (code==200) {
      const String id=http_.header("X-Message-Id"),contact=http_.header("X-Contact-Id");
      MessageAudio next;
      if (validMessageId(id.c_str()) &&
          parseSequence(http_.header("X-Message-Seq").c_str(),next.seq) && readAudio(next)) {
        strcpy(next.id,id.c_str());
        if (validMessageId(contact.c_str())) strcpy(next.contact,contact.c_str());
        message_=next; result=InboxFetch::Ready;
      } else disconnect(); // do not leave an unread body on the connection
    }
    http_.end();
    return result;
  }
  bool readAudio(MessageAudio &out) {
    const int size=http_.getSize();
    if (!validMessageAudio(size)) return false;
    out.data=static_cast<uint8_t *>(heap_caps_malloc(size_t(size),MALLOC_CAP_SPIRAM));
    if (!out.data) return false;
    out.bytes=uint32_t(size);
    if (readBody(tls_,reinterpret_cast<char *>(out.data),size_t(size),30000,
            []() { return uint32_t(millis()); },[]() { vTaskDelay(pdMS_TO_TICKS(5)); })==size_t(size)) return true;
    heap_caps_free(out.data); out=MessageAudio{};
    return false;
  }
  bool outgoingFree() const {
    return speech_.load(std::memory_order_acquire)==InboxFetch::Idle &&
           send_.load(std::memory_order_acquire)==SendResult::Idle;
  }
  bool setOutgoing(const char *contact,const char *text) {
    if (strlen(contact)>=sizeof(outContact_) || strlen(text)>=sizeof(outText_)) return false;
    strcpy(outContact_,contact); strcpy(outText_,text); return true;
  }
  bool buildJson(const char *extra) {
    json_[0]=0;
    strcpy(json_,"{\"contact_id\":\"");
    if (!appendJsonText(json_,sizeof(json_),outContact_)) return false;
    strcat(json_,"\",\"body\":\"");
    if (!appendJsonText(json_,sizeof(json_)-120,outText_)) return false;
    strcat(json_,"\","); strcat(json_,extra); strcat(json_,"}"); // fits in the 120 bytes left
    return true;
  }
  InboxFetch fetchContact() {
    if (!open(String("/v1/contacts/speech?index=")+contactIndex_+(outConfirm_?"&hint=true":""),20000))
      return InboxFetch::Failed;
    const char *wanted[]={"X-Contact-Id"};
    http_.collectHeaders(wanted,1);
    const int code=send("GET");
    InboxFetch result=InboxFetch::Failed;
    if (code==204) result=InboxFetch::Empty;
    else if (code==200) {
      const String contact=http_.header("X-Contact-Id");
      MessageAudio next;
      if (validMessageId(contact.c_str()) && readAudio(next)) {
        strcpy(next.contact,contact.c_str());
        speechAudio_=next; result=InboxFetch::Ready;
      } else disconnect();
    } else if (code>0) {
      if (code==503) result=InboxFetch::NoSpeech;
      discardBody();
    }
    http_.end();
    return result;
  }
  InboxFetch fetchSpeech() {
    if (!buildJson(outConfirm_?"\"confirm\":true":"\"confirm\":false") ||
        !open("/v1/speech",20000)) return InboxFetch::Failed;
    http_.addHeader("Content-Type","application/json");
    const int code=send("POST",json_);
    InboxFetch result=InboxFetch::Failed;
    if (code==200) {
      MessageAudio next;
      if (readAudio(next)) { speechAudio_=next; result=InboxFetch::Ready; }
      else disconnect();
    } else if (code>0) {
      if (code==503) result=InboxFetch::NoSpeech;
      discardBody();
    }
    http_.end();
    return result;
  }
  // Reads {"message_id":...,"status":...}; Pending also stands for "no answer".
  SendResult readStatus(char id[101]) {
    char body[257]{},status[24];
    const int size=http_.getSize();
    if (size<1 || size>=int(sizeof(body)) ||
        readBody(tls_,body,size_t(size),3000,[]() { return uint32_t(millis()); },
                 []() { vTaskDelay(pdMS_TO_TICKS(5)); })!=size_t(size)) { disconnect(); return SendResult::Pending; }
    if (!parseIdentifierField(body,"message_id",id,101) ||
        !parseIdentifierField(body,"status",status,sizeof(status))) return SendResult::Pending;
    return sendResultFor(status);
  }
  // The server stores a key once, so repeating the POST cannot send twice.
  SendResult sendMessage() {
    char extra[80],id[101]{};
    snprintf(extra,sizeof(extra),"\"idempotency_key\":\"%s\"",outKey_);
    if (!buildJson(extra)) return SendResult::Failed;
    SendResult result=SendResult::Pending;
    bool uncertain=false;
    for (uint8_t attempt=0;attempt<3 && !id[0];++attempt) {
      if (attempt) vTaskDelay(pdMS_TO_TICKS(1000));
      const bool reused=connected_;
      if (!open("/v1/messages",8000)) continue;
      http_.addHeader("Content-Type","application/json");
      const int code=send("POST",json_);
      if (code==200) { uncertain=true; result=readStatus(id); }
      else {
        if (code>0) discardBody();
        // Only a refused first connection proves that the server got nothing.
        if (reused || code!=HTTPC_ERROR_CONNECTION_REFUSED) uncertain=true;
      }
      http_.end();
      if (code>=400 && code<500) return SendResult::Failed;
    }
    if (!id[0]) return uncertain?SendResult::Unknown:SendResult::Failed;
    const uint32_t started=millis();
    while (result==SendResult::Pending && uint32_t(millis()-started)<25000) {
      vTaskDelay(pdMS_TO_TICKS(700));
      if (!open(String("/v1/messages/")+id,3000)) continue;
      const int code=send("GET");
      char same[101];
      if (code==200) result=readStatus(same);
      else if (code>0) discardBody();
      http_.end();
    }
    return result==SendResult::Pending?SendResult::Unknown:result;
  }
  void pollUnread() {
    if (!open("/v1/inbox/unread-count",3000)) {
      status_=Status::TlsError;
    } else {
      const int code=send("GET");
      if (code<0) status_=Status::TlsError;
      else if (code!=200) { status_=Status::HttpError; discardBody(); }
      else {
        const int size=http_.getSize();
        if (size<1 || size>128) { status_=Status::ResponseError; disconnect(); }
        else {
          char body[129]{};
          const size_t got=readBody(tls_,body,size_t(size),3000,
              []() { return uint32_t(millis()); },[]() { vTaskDelay(pdMS_TO_TICKS(10)); });
          uint16_t count=0;
          if (got!=size_t(size) || !parseUnreadCount(body,got,count)) {
            status_=Status::ResponseError; disconnect();
          }
          else if (unlocked_) {
            unread_=uint8_t(count>255?255:count);
            status_=Status::Healthy;
          }
        }
      }
      http_.end();
    }
  }
  static constexpr uint32_t pollIntervalMs=5000,retryIntervalMs=15000;
  WiFiClientSecure tls_;  // used by the network task only
  HTTPClient http_;
  bool connected_=false;
  BackendProfile profile_{};
  std::atomic<InboxFetch> fetch_{InboxFetch::Idle};
  uint32_t after_=0;        // written before Pending is published
  MessageAudio message_{};  // written before Ready is published
  std::atomic<InboxFetch> speech_{InboxFetch::Idle};
  std::atomic<SendResult> send_{SendResult::Idle};
  MessageAudio speechAudio_{};
  char outKey_[33]{},outContact_[101]{},outText_[901]{}; // written before Pending
  char json_[1300]{};       // used by the network task only
  bool outConfirm_=false,listContacts_=false;
  int16_t contactIndex_=0;
  portMUX_TYPE ackLock_=portMUX_INITIALIZER_UNLOCKED;
  char ackId_[101]{};
  TaskHandle_t task_=nullptr;
  volatile Status status_=Status::Unconfigured;
  volatile bool unlocked_=false;
  volatile uint8_t unread_=0;
};
}
