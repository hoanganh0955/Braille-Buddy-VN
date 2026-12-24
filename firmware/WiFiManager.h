#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <string.h>
#include "ReconnectPolicy.h"

namespace bb {
struct WifiProfile {
  uint32_t magic=0x42565731UL;
  char ssid[33]{};
  char password[65]{};
  uint32_t checksum=0;
};
inline uint32_t wifiProfileChecksum(const WifiProfile &profile) {
  uint32_t hash=2166136261UL;
  auto add=[&hash](uint8_t byte) { hash=(hash^byte)*16777619UL; };
  for (uint8_t shift=0;shift<32;shift+=8) add(uint8_t(profile.magic>>shift));
  for (char byte: profile.ssid) add(uint8_t(byte));
  for (char byte: profile.password) add(uint8_t(byte));
  return hash;
}
class WiFiManager {
 public:
  bool begin(uint32_t now) {
    if (!prefs_.begin("braille-vn-v1",false)) return false;
    const size_t length=prefs_.getBytesLength("wifi_profile");
    if (length==0) return true; // Offline mode is valid.
    if (length!=sizeof(profile_) ||
        prefs_.getBytes("wifi_profile",&profile_,sizeof(profile_))!=sizeof(profile_) ||
        profile_.magic!=0x42565731UL ||
        profile_.checksum!=wifiProfileChecksum(profile_) ||
        profile_.ssid[32]!='\0' || profile_.password[64]!='\0' ||
        !profile_.ssid[0]) return false;
    configured_=true;
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.setSleep(true);
    backoff_.reset(now);
    return true;
  }
  bool configured() const { return configured_; }
  bool connected() const { return configured_ && WiFi.status()==WL_CONNECTED; }
  void tick(uint32_t now) {
    if (!configured_) return;
    if (WiFi.status()==WL_CONNECTED) {
      if (phase_!=Phase::Connected) backoff_.reset(now);
      phase_=Phase::Connected; return;
    }
    if (phase_==Phase::Connected) {
      backoff_.failed(now); phase_=Phase::Backoff;
    }
    if (phase_==Phase::Connecting && uint32_t(now-attemptStarted_)>=10000) {
      WiFi.disconnect(false);
      backoff_.failed(now); phase_=Phase::Backoff;
    }
    if (phase_!=Phase::Connecting && backoff_.ready(now)) {
      WiFi.begin(profile_.ssid,profile_.password); // asynchronous STA connect
      attemptStarted_=now; phase_=Phase::Connecting;
    }
  }
  // Call only from a future authenticated SETTINGS flow. No Serial/API caller
  // is wired to this method in the production sketch.
  bool provisionAuthenticated(const char *ssid,const char *password) {
    if (!ssid || !password || strlen(ssid)>32 || strlen(password)>64 || !ssid[0]) return false;
    WifiProfile next{};
    strcpy(next.ssid,ssid); strcpy(next.password,password);
    next.checksum=wifiProfileChecksum(next);
    if (prefs_.putBytes("wifi_profile",&next,sizeof(next))!=sizeof(next)) {
      memset(&next,0,sizeof(next)); return false;
    }
    profile_=next; configured_=true; phase_=Phase::Backoff;
    memset(&next,0,sizeof(next));
    backoff_.reset(millis()); return true;
  }
  // Removes our profile and the copy the Wi-Fi driver keeps in its own NVS area.
  bool forget() {
    if (prefs_.isKey("wifi_profile")) {
      WiFi.mode(WIFI_STA);
      if (!WiFi.disconnect(true,true)) return false;
      if (!prefs_.remove("wifi_profile")) return false;
    }
    memset(profile_.ssid,0,sizeof(profile_.ssid));
    memset(profile_.password,0,sizeof(profile_.password));
    configured_=false; phase_=Phase::Backoff;
    return true;
  }
 private:
  enum class Phase : uint8_t { Backoff, Connecting, Connected };
  Preferences prefs_;
  WifiProfile profile_{};
  ReconnectPolicy backoff_;
  Phase phase_=Phase::Backoff;
  uint32_t attemptStarted_=0;
  bool configured_=false;
};
}
