#include <string.h>
#include "../firmware/NetworkResponsePolicy.h"
#include <cassert>
#include <cstring>
#include <initializer_list>

// Behaves like the ESP32 TLS client: read() fails while nothing has arrived.
struct LateStream {
  const char *data; size_t size,at; uint32_t arrives; size_t chunk; bool open; const uint32_t *time;
  int available() { return *time>=arrives?int(size-at):0; }
  bool connected() { return open; }
  int read(uint8_t *out,size_t wanted) {
    if (!available()) return -1;
    size_t count=size-at; if (count>wanted) count=wanted; if (count>chunk) count=chunk;
    memcpy(out,data+at,count); at+=count; return int(count);
  }
};
static size_t late(uint32_t arrives,size_t size,size_t chunk,bool open,char *out,uint32_t &time) {
  time=4294966000UL; // also covers the millis() wrap
  static const char text[]="{\"unread\":1}";
  uint32_t clock=0;
  LateStream stream{text,size,0,arrives,chunk,open,&clock};
  const size_t got=bb::readBody(stream,out,12,3000,[&]() { return time+clock; },[&]() { clock+=10; });
  time=clock; return got;
}

int main() {
  using namespace bb;
  uint16_t count=999;
  const char *good=" { \"unread\" : 42 } \n";
  assert(bb::parseUnreadCount(good,std::strlen(good),count) && count==42);
  const char *zero="{\"unread\":0}";
  assert(bb::parseUnreadCount(zero,std::strlen(zero),count) && count==0);
  for (const char *bad : {"{\"unread\":-1}", "{\"unread\":999999}",
                          "{\"unread\":1,\"body\":\"private\"}",
                          "{\"unread\":true}", "{\"unread\":1}garbage",
                          "{\"other\":1}", "[]"}) {
    assert(!bb::parseUnreadCount(bad,std::strlen(bad),count));
  }
  assert(!bb::parseUnreadCount(nullptr,0,count));
  uint32_t seq=0;
  assert(bb::parseSequence("12",seq) && seq==12 && !bb::parseSequence("0",seq));
  for (const char *bad : {"","-1","1x","12345678901"}) assert(!bb::parseSequence(bad,seq));
  assert(bb::validMessageId("a1-b") && !bb::validMessageId("") && !bb::validMessageId("../x"));
  assert(bb::validMessageAudio(1920000) && !bb::validMessageAudio(1920002) &&
         !bb::validMessageAudio(3) && !bb::validMessageAudio(0) && !bb::validMessageAudio(-1));
  char out[13]{}; uint32_t spent=0; uint16_t unread=0;
  assert(late(200,12,100,true,out,spent)==12 && bb::parseUnreadCount(out,12,unread) && unread==1);
  assert(late(0,12,5,true,out,spent)==12);          // several small records
  assert(late(5000,12,100,true,out,spent)==0 && spent>=3000 && spent<3100);
  assert(late(5000,12,100,false,out,spent)==0 && spent==0); // closed: no waiting
  assert(late(0,6,100,true,out,spent)==6 && spent>=3000);   // truncated body
  char field[24];
  assert(parseIdentifierField("{\"message_id\":\"ab1\",\"status\": \"QUEUED\"}","status",field,sizeof(field)) && !strcmp(field,"QUEUED"));
  assert(!parseIdentifierField("{\"status\":\"\"}","status",field,sizeof(field)));
  assert(!parseIdentifierField("{\"status\":\"AAAAAAAAAAAAAAAAAAAAAAAAAAAA\"}","status",field,sizeof(field)));
  assert(!parseIdentifierField("{\"status\":3}","status",field,sizeof(field)));
  assert(!parseIdentifierField("{\"status\":\"abc","status",field,sizeof(field)));
  char text[12]="x";
  assert(appendJsonText(text,sizeof(text),"a\"\\đ") && !strcmp(text,"xa\\\"\\\\đ"));
  assert(!appendJsonText(text,sizeof(text),"12345") && !appendJsonText(text,sizeof(text),"\n"));
  assert(sendResultFor("OA_ACCEPTED")==SendResult::Sent && sendResultFor("MOCK_ACCEPTED")==SendResult::Mock);
  assert(sendResultFor("FAILED")==SendResult::Failed && sendResultFor("UNKNOWN")==SendResult::Unknown);
  assert(sendResultFor("SUBMITTING")==SendResult::Pending);
}
