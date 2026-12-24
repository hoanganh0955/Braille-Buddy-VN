#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace bb {
inline bool validBackendUrl(const char *url) {
  if (!url || strncmp(url,"https://",8)!=0) return false;
  const size_t size=strlen(url);
  if (size<12 || size>190) return false;
  for (const char *p=url;*p;++p)
    if ((uint8_t)*p<=32 || (uint8_t)*p>=127 || *p=='#' || *p=='@') return false;
  return true;
}
inline bool validDeviceId(const char *id) {
  if (!id || !*id || strlen(id)>64) return false;
  for (const char *p=id;*p;++p)
    if (!( (*p>='a'&&*p<='z') || (*p>='A'&&*p<='Z') ||
           (*p>='0'&&*p<='9') || *p=='-' || *p=='_' )) return false;
  return true;
}
inline bool validDeviceToken(const char *token) {
  if (!token) return false;
  const size_t size=strlen(token);
  if (size<16 || size>128) return false;
  for (const char *p=token;*p;++p)
    if ((uint8_t)*p<33 || (uint8_t)*p>126) return false;
  return true;
}
inline bool validCaPem(const char *pem) {
  if (!pem) return false;
  const size_t size=strlen(pem);
  return size>=80 && size<2300 &&
         strstr(pem,"-----BEGIN CERTIFICATE-----")!=nullptr &&
         strstr(pem,"-----END CERTIFICATE-----")!=nullptr;
}
class ProvisioningWindow {
 public:
  void open(uint32_t now) { started_=now; active_=true; }
  void close() { active_=false; }
  bool active(uint32_t now,bool authenticatedSettings) const {
    return active_ && authenticatedSettings && uint32_t(now-started_)<60000U;
  }
 private:
  uint32_t started_=0;
  bool active_=false;
};
}
