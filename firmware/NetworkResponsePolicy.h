#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "MessageSender.h"

namespace bb {
// Backend contract: exactly {"unread":<non-negative integer>}, optional JSON whitespace.
// The response is bounded before this parser is called. No private message body is parsed.
// Message speech: whole 16-bit samples, at most 60 s at 16 kHz mono.
constexpr int maxMessageAudioBytes=1920000;
inline bool validMessageAudio(int size) {
  return size>=2 && size<=maxMessageAudioBytes && !(size&1);
}
// Bounded sequence number from a response header; 0 is not a valid message.
inline bool parseSequence(const char *text,uint32_t &result) {
  if (!text || !*text) return false;
  uint32_t value=0;
  for (uint8_t digits=0;*text;++text,++digits) {
    if (*text<'0' || *text>'9' || digits>=9) return false;
    value=value*10U+uint32_t(*text-'0');
  }
  result=value; return value>0;
}
inline bool validMessageId(const char *id) {
  if (!id || !*id) return false;
  size_t length=0;
  for (const char *p=id;*p;++p)
    if (++length>100 || !((*p>='a' && *p<='z') || (*p>='A' && *p<='Z') ||
                          (*p>='0' && *p<='9') || *p=='-' || *p=='_' || *p=='.')) return false;
  return true;
}
// Value of a string field made of identifier characters only, so quotes and
// escapes inside the value cannot occur.
inline bool parseIdentifierField(const char *body,const char *name,char *out,size_t capacity) {
  char key[40];
  const size_t nameLength=strlen(name);
  if (nameLength+3>sizeof(key)) return false;
  key[0]='"'; memcpy(key+1,name,nameLength); key[nameLength+1]='"'; key[nameLength+2]=0;
  const char *p=strstr(body,key);
  if (!p) return false;
  p+=nameLength+2;
  while (*p==' ') ++p;
  if (*p++!=':') return false;
  while (*p==' ') ++p;
  if (*p++!='"') return false;
  const char *end=strchr(p,'"');
  if (!end || size_t(end-p)>=capacity) return false;
  memcpy(out,p,size_t(end-p)); out[end-p]=0;
  return validMessageId(out);
}
// JSON text without the surrounding quotes. False if it does not fit or if the
// text holds a control character, which the composer never produces.
inline bool appendJsonText(char *out,size_t capacity,const char *text) {
  size_t used=strlen(out);
  for (;*text;++text) {
    if (uint8_t(*text)<32) return false;
    const bool escape=*text=='"' || *text=='\\';
    if (used+(escape?2:1)>=capacity) return false;
    if (escape) out[used++]='\\';
    out[used++]=*text;
  }
  out[used]=0; return true;
}
// Final answers of the send queue; everything else means "ask again".
inline SendResult sendResultFor(const char *status) {
  if (!strcmp(status,"OA_ACCEPTED")) return SendResult::Sent;
  if (!strcmp(status,"MOCK_ACCEPTED")) return SendResult::Mock;
  if (!strcmp(status,"FAILED")) return SendResult::Failed;
  if (!strcmp(status,"UNKNOWN")) return SendResult::Unknown;
  return SendResult::Pending;
}
inline bool parseUnreadCount(const char *data,size_t length,uint16_t &result) {
  if (!data || length<12 || length>128) return false;
  size_t pos=0;
  auto spaces=[&]() { while (pos<length && (data[pos]==' ' || data[pos]=='\n' ||
                                     data[pos]=='\r' || data[pos]=='\t')) ++pos; };
  spaces();
  if (pos>=length || data[pos++]!='{') return false;
  spaces();
  constexpr char key[]="\"unread\"";
  for (size_t i=0;i<sizeof(key)-1;++i)
    if (pos>=length || data[pos++]!=key[i]) return false;
  spaces();
  if (pos>=length || data[pos++]!=':') return false;
  spaces();
  if (pos>=length || data[pos]<'0' || data[pos]>'9') return false;
  uint32_t value=0;
  do {
    value=value*10U+uint8_t(data[pos++]-'0');
    if (value>65535U) return false;
  } while (pos<length && data[pos]>='0' && data[pos]<='9');
  spaces();
  if (pos>=length || data[pos++]!='}') return false;
  spaces();
  if (pos!=length) return false;
  result=uint16_t(value); return true;
}
// Reads exactly `size` bytes. A TLS client reports "nothing yet" as an error from
// read(), and servers may send the body after the headers, so poll available().
template <typename Stream,typename Clock,typename Wait>
size_t readBody(Stream &stream,char *out,size_t size,uint32_t timeoutMs,Clock now,Wait wait) {
  size_t got=0;
  const uint32_t started=now();
  while (got<size) {
    if (stream.available()>0) {
      const int count=stream.read(reinterpret_cast<uint8_t *>(out)+got,size-got);
      if (count<0) break;
      got+=size_t(count);
      if (!count) wait();
    } else if (!stream.connected()) break;
    else wait();
    if (got<size && uint32_t(now()-started)>=timeoutMs) break;
  }
  return got;
}
}
