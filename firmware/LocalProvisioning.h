#pragma once
#include <Arduino.h>
#include <cJSON.h>
#include <initializer_list>
#include <string.h>
#include "ProvisioningPolicy.h"
#include "WiFiManager.h"
#include "BackendProfileStore.h"

namespace bb {
// USB Serial is optional setup transport only. Physical PIN unlock and a
// long Submit in HOME open a 60-second SETTINGS window. Never echo payloads.
class LocalProvisioning {
 public:
  void open(uint32_t now) {
    clear();
    for (size_t i=0;i<4096 && Serial.available();++i) Serial.read();
    window_.open(now);
    Serial.println("SETTINGS READY 60S");
  }
  void close() { window_.close(); clear(); }
  void tick(uint32_t now,bool authenticatedSettings,
            WiFiManager &wifi,BackendProfileStore &backend) {
    if (!window_.active(now,authenticatedSettings)) {
      close();
      for (uint8_t i=0;i<64 && Serial.available();++i) Serial.read();
      return;
    }
    for (uint8_t i=0;i<64 && Serial.available();++i) {
      const int value=Serial.read();
      if (value<0) break;
      if (value=='\n') {
        if (!overflow_ && used_) process(wifi,backend);
        else Serial.println("ERR INVALID");
        clear();
      } else if (value=='\r') continue;
      else if (used_<sizeof(line_)-1 && !overflow_) line_[used_++]=char(value);
      else overflow_=true;
    }
  }
 private:
  static const char *field(const cJSON *object,const char *key) {
    const cJSON *item=cJSON_GetObjectItemCaseSensitive(object,key);
    return cJSON_IsString(item)?item->valuestring:nullptr;
  }
  void process(WiFiManager &wifi,BackendProfileStore &backend) {
    cJSON *root=cJSON_ParseWithLength(line_,used_);
    bool okay=false;
    const char *kind=field(root,"kind");
    if (kind && strcmp(kind,"wifi")==0)
      okay=wifi.provisionAuthenticated(field(root,"ssid"),field(root,"password"));
    else if (kind && strcmp(kind,"backend")==0)
      okay=backend.provisionAuthenticated(field(root,"url"),field(root,"device_id"),
                                           field(root,"device_token"),field(root,"ca_pem"));
    for (const char *name: {"password","device_token","ca_pem"}) {
      cJSON *secret=cJSON_GetObjectItemCaseSensitive(root,name);
      if (cJSON_IsString(secret) && secret->valuestring)
        memset(secret->valuestring,0,strlen(secret->valuestring));
    }
    cJSON_Delete(root);
    Serial.println(okay?"OK":"ERR INVALID");
  }
  void clear() { memset(line_,0,sizeof(line_)); used_=0; overflow_=false; }
  ProvisioningWindow window_;
  char line_[4097]{};
  size_t used_=0;
  bool overflow_=false;
};
}
