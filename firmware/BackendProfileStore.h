#pragma once
#include <Preferences.h>
#include <stddef.h>
#include <mbedtls/x509_crt.h>
#include <string.h>
#include "ProvisioningPolicy.h"

namespace bb {
struct BackendProfile {
  uint32_t magic=0x42425031UL;
  char url[192]{};
  char deviceId[65]{};
  char token[129]{};
  char caPem[2300]{};
  uint32_t checksum=0;
};
inline uint32_t backendProfileChecksum(const BackendProfile &value) {
  const uint8_t *bytes=reinterpret_cast<const uint8_t *>(&value);
  uint32_t hash=2166136261UL;
  for (size_t i=0;i<offsetof(BackendProfile,checksum);++i) hash=(hash^bytes[i])*16777619UL;
  return hash;
}
class BackendProfileStore {
 public:
  bool begin() {
    if (!prefs_.begin("braille-vn-v1",false)) return false;
    const size_t length=prefs_.getBytesLength("backend_config");
    if (!length) return true;
    if (length!=sizeof(profile_) ||
        prefs_.getBytes("backend_config",&profile_,sizeof(profile_))!=sizeof(profile_) ||
        profile_.magic!=0x42425031UL ||
        profile_.checksum!=backendProfileChecksum(profile_) ||
        !memchr(profile_.url,0,sizeof(profile_.url)) ||
        !memchr(profile_.deviceId,0,sizeof(profile_.deviceId)) ||
        !memchr(profile_.token,0,sizeof(profile_.token)) ||
        !memchr(profile_.caPem,0,sizeof(profile_.caPem)) ||
        !validBackendUrl(profile_.url) || !validDeviceId(profile_.deviceId) ||
        !validDeviceToken(profile_.token) || !validCaPem(profile_.caPem)) {
      configured_=false; return false;
    }
    configured_=true; return true;
  }
  bool configured() const { return configured_; }
  const BackendProfile *profile() const { return configured_?&profile_:nullptr; }
  bool provisionAuthenticated(const char *url,const char *deviceId,
                              const char *token,const char *caPem) {
    if (!validBackendUrl(url) || !validDeviceId(deviceId) ||
        !validDeviceToken(token) || !validCaPem(caPem)) return false;
    mbedtls_x509_crt ca;
    mbedtls_x509_crt_init(&ca);
    const int parsed=mbedtls_x509_crt_parse(&ca,reinterpret_cast<const unsigned char *>(caPem),
                                             strlen(caPem)+1);
    mbedtls_x509_crt_free(&ca);
    if (parsed!=0) return false;
    BackendProfile next{};
    strcpy(next.url,url); strcpy(next.deviceId,deviceId);
    strcpy(next.token,token); strcpy(next.caPem,caPem);
    next.checksum=backendProfileChecksum(next);
    if (prefs_.putBytes("backend_config",&next,sizeof(next))!=sizeof(next)) {
      memset(&next,0,sizeof(next)); return false;
    }
    profile_=next; configured_=true;
    memset(&next,0,sizeof(next)); return true;
  }
  bool forget() {
    if (prefs_.isKey("backend_config") && !prefs_.remove("backend_config")) return false;
    memset(profile_.token,0,sizeof(profile_.token));
    configured_=false; return true;
  }
 private:
  Preferences prefs_;
  BackendProfile profile_{};
  bool configured_=false;
};
}
