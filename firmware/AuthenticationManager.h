#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>
#include <string.h>
#include "InputManager.h"
#if CONFIG_IDF_TARGET_ESP32S3
#include "PinKdf.h"
#include "ShaHardware.h"
#endif

namespace bb {
// Prototype PIN verifier. NVS is not encrypted unless flash encryption is
// provisioned separately. Never print digits, masks, salt or verifier.
class AuthenticationManager {
 public:
  enum class Result : uint8_t { None, DigitAccepted, InvalidDigit, SetupRepeat, SetupMismatch, Unlocked, Wrong, Locked, StorageError,
                               EntryFull, OldAccepted, Changed };
  bool begin(uint32_t now) {
    opened_=ready_=prefs_.begin("braille-vn-v1",false);
    if (!ready_) return false;
    const size_t bytes=prefs_.getBytesLength("pin_record");
    if (bytes==0) {
      // A partial record from an older prototype must not enable fresh setup.
      if (prefs_.isKey("pin_version") || prefs_.isKey("pin_salt") ||
          prefs_.isKey("pin_check")) { ready_=false; return false; }
      return true;
    }
    if (bytes!=sizeof(record_) ||
        prefs_.getBytes("pin_record",&record_,sizeof(record_))!=sizeof(record_) ||
        record_.magic!=recordMagic || record_.version!=1 ||
        record_.crc!=checksum(record_)) { ready_=false; return false; }
    configured_=true;
    // No trusted time: a reboot during lockout restarts the full interval.
    if (record_.failures>=5) lockUntil_=now+60000U;
    return true;
  }
  bool configured() const { return configured_; }
  bool locked(uint32_t now) const { return record_.failures>=5 && int32_t(lockUntil_-now)>0; }
  Result consume(InputEvent e,uint32_t now) {
    if (!ready_) return Result::StorageError;
    if (locked(now)) return Result::Locked;
    if (record_.failures>=5) {
      Record next=record_; next.failures=0;
      if (!save(next)) return Result::StorageError;
    }
    if (e.gesture==Gesture::Long && e.key==Key::Practice) { clearEntry(); return Result::None; }
    const Result entry=enterDigit(e);
    if (entry!=Result::EntryFull) return entry;
    if (configured_) return verifyEntry(now);
    if (!repeat_) { keepFirst(); return Result::SetupRepeat; }
    if (!matchesFirst()) return Result::SetupMismatch;
    const Result saved=storeEntry();
    if (saved==Result::Unlocked) configured_=true;
    return saved;
  }

  // PIN change from an unlocked SETTINGS screen: old PIN, then the new one
  // twice. The stored record is replaced only by the final successful write.
  bool beginChange() {
    if (!ready_ || !configured_) return false;
    cancelChange(); change_=Change::Old; return true;
  }
  void cancelChange() {
    if (change_==Change::None) return;
    change_=Change::None; clearEntry(); clearFirst();
  }
  bool changing() const { return change_!=Change::None; }
  Result consumeChange(InputEvent e,uint32_t now) {
    if (change_==Change::None || !ready_) return Result::StorageError;
    const Result entry=enterDigit(e);
    if (entry!=Result::EntryFull) return entry;
    if (change_==Change::Old) {
      const Result checked=verifyEntry(now); // shares the five-failure lockout
      if (checked==Result::Unlocked) { change_=Change::New; return Result::OldAccepted; }
      if (checked!=Result::Wrong) cancelChange();
      return checked;
    }
    if (!repeat_) { keepFirst(); return Result::SetupRepeat; }
    if (!matchesFirst()) return Result::SetupMismatch;
    const Result saved=storeEntry();
    cancelChange();
    return saved==Result::Unlocked?Result::Changed:saved;
  }

  // Forgotten PIN. The caller erases private data first, so an interrupted
  // reset still leaves the PIN protecting whatever remains.
  bool canReset() const { return configured_ || !ready_; }
  bool resetPin() {
    if (!opened_) return false;
    for (const char *key: {"pin_version","pin_salt","pin_check","pin_record"})
      if (prefs_.isKey(key) && !prefs_.remove(key)) return false;
    cancelChange(); clearEntry(); clearFirst();
    record_=Record{}; configured_=false; lockUntil_=0; ready_=true;
    return true;
  }
  uint8_t entered() const { return length_; }
 private:
  struct Record {
    uint32_t magic=0;
    uint8_t version=0;
    uint8_t salt[16]{};
    uint8_t verifier[32]{};
    uint8_t failures=0;
    uint32_t crc=0;
  };
  static constexpr uint32_t recordMagic=0x42565032UL;
  static uint32_t checksum(const Record &record) {
    uint32_t hash=2166136261UL;
    auto add=[&hash](uint8_t byte) { hash=(hash^byte)*16777619UL; };
    for (uint8_t shift=0;shift<32;shift+=8) add(uint8_t(record.magic>>shift));
    add(record.version);
    for (uint8_t byte: record.salt) add(byte);
    for (uint8_t byte: record.verifier) add(byte);
    add(record.failures);
    return hash;
  }
  bool save(Record &next) {
    next.crc=checksum(next);
    if (prefs_.putBytes("pin_record",&next,sizeof(next))!=sizeof(next)) return false;
    record_=next;
    return true;
  }
  Result enterDigit(InputEvent e) {
    if (e.gesture==Gesture::Long && e.key==Key::Study) {
      if (length_) digits_[--length_]=0;
      return Result::None;
    }
    if (e.key!=Key::Submit || e.gesture!=Gesture::Short) return Result::None;
    const int8_t digit=decodePinDigit(e.chord);
    if (digit<0) return Result::InvalidDigit;
    digits_[length_++]=uint8_t(digit);
    return length_<6?Result::DigitAccepted:Result::EntryFull;
  }
  void clearFirst() { memset(first_,0,sizeof(first_)); repeat_=false; }
  void keepFirst() { memcpy(first_,digits_,6); clearEntry(); repeat_=true; }
  bool matchesFirst() {
    uint8_t mismatch=0;
    for (uint8_t i=0;i<6;++i) mismatch |= first_[i]^digits_[i];
    if (mismatch) clearEntry();
    clearFirst();
    return mismatch==0;
  }
  Result storeEntry() {
    Record next{};
    next.magic=recordMagic; next.version=1;
    esp_fill_random(next.salt,sizeof(next.salt));
    uint8_t derived[32];
    const bool ok=derive(digits_,next.salt,derived);
    if (ok) memcpy(next.verifier,derived,sizeof(next.verifier));
    memset(derived,0,sizeof(derived)); clearEntry();
    return ok && save(next)?Result::Unlocked:Result::StorageError;
  }
  Result verifyEntry(uint32_t now) {
    uint8_t derived[32];
    const bool ok=derive(digits_,record_.salt,derived);
    clearEntry();
    if (!ok) { memset(derived,0,sizeof(derived)); return Result::StorageError; }
    uint8_t difference=0;
    for (uint8_t i=0;i<sizeof(record_.verifier);++i) difference |= derived[i]^record_.verifier[i];
    memset(derived,0,sizeof(derived));
    Record next=record_;
    if (!difference) {
      next.failures=0;
      return save(next)?Result::Unlocked:Result::StorageError;
    }
    ++next.failures;
    if (!save(next)) return Result::StorageError;
    if (record_.failures>=5) { lockUntil_=now+60000U; return Result::Locked; }
    return Result::Wrong;
  }
  // PIN input convention only; not a Vietnamese Braille catalog.
  static int8_t decodePinDigit(uint8_t mask) {
    constexpr uint8_t masks[10]={26,1,3,9,25,17,11,27,19,10};
    for (int8_t i=0;i<10;++i) if (masks[i]==mask) return i;
    return -1;
  }
  static constexpr uint32_t iterations=120000; // part of the stored record format
  static bool library(const uint8_t digits[6],const uint8_t salt[16],uint32_t rounds,uint8_t out[32]) {
    return mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256,digits,6,salt,16,rounds,32,out)==0;
  }
  static bool derive(const uint8_t digits[6],const uint8_t salt[16],uint8_t out[32]) {
    // Iteration count must be measured on target hardware before acceptance.
#ifdef BB_ENABLE_DIAGNOSTICS
    const uint32_t started=millis();
#endif
    bool ok=false;
#if CONFIG_IDF_TARGET_ESP32S3
    // The fast path must agree with the library first, so that a stored PIN can
    // never be rejected (or a new one stored) because of a hardware difference.
    uint8_t expected[32],actual[32];
    ShaHardware hardware;
    pbkdf2Sha256(hardware,digits,6,salt,3,actual);
    const bool trusted=library(digits,salt,3,expected) && !memcmp(expected,actual,32);
    memset(expected,0,sizeof(expected)); memset(actual,0,sizeof(actual));
    if (trusted) { pbkdf2Sha256(hardware,digits,6,salt,iterations,out); ok=true; }
#ifdef BB_ENABLE_DIAGNOSTICS
    Serial.print("DIAG pin_kdf="); Serial.println(trusted?"FAST":"LIBRARY");
#endif
#endif
    if (!ok) ok=library(digits,salt,iterations,out);
#ifdef BB_ENABLE_DIAGNOSTICS
    Serial.print("DIAG pin_kdf_ms="); Serial.println(millis()-started);
#endif
    return ok;
  }
  void clearEntry() { memset(digits_,0,sizeof(digits_)); length_=0; }
  enum class Change : uint8_t { None, Old, New };
  Preferences prefs_;
  Change change_=Change::None;
  bool opened_=false, ready_=false, configured_=false, repeat_=false;
  Record record_{};
  uint8_t digits_[6]{}, first_[6]{}, length_=0;
  uint32_t lockUntil_=0;
};
}
