#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <cJSON.h>
#include <mbedtls/sha256.h>
#include "BrailleConfig.h"
#include "ResourcePolicy.h"

namespace bb {
class StorageManager {
 public:
  enum class ManifestStatus : uint8_t { Missing, Valid, Invalid, IoError };
  bool begin(uint32_t now) {
    if (!spiStarted_) {
      SPI.begin(pins::sd_sck,pins::sd_miso,pins::sd_mosi,pins::sd_cs);
      pinMode(pins::sd_cs,OUTPUT); digitalWrite(pins::sd_cs,HIGH);
      spiStarted_=true;
    }
    return mount(now);
  }
  bool setSpiClockHz(uint32_t value) {
    if (spiStarted_ || value<1000000 || value>25000000) return false;
    clockHz_=value; return true;
  }
  bool tick(uint32_t now) {
    if (mounted_ || uint32_t(now-lastAttempt_)<remountIntervalMs) return mounted_;
    SD.end();
    return mount(now);
  }
  bool mounted() const { return mounted_; }
  void end() {
    if (spiStarted_) { SD.end(); SPI.end(); }
    spiStarted_=false; mounted_=false; approved_=false;
    manifestStatus_=ManifestStatus::Missing;
  }
  ManifestStatus manifestStatus() const { return manifestStatus_; }
  bool contentApproved() const { return manifestStatus_==ManifestStatus::Valid && approved_; }
  void noteIoFailure() {
    mounted_=false; manifestStatus_=ManifestStatus::IoError; approved_=false;
  }
  File openAudio(const char *path) {
    if (!mounted_ || !safeResourcePath(path,true)) return File();
    File f=SD.open(path,FILE_READ);
    if (!f) return File();
    if (f.isDirectory() || f.size()<44 || f.size()>maxAudioFileBytes) {
      f.close(); return File();
    }
    return f;
  }
  // Small JSON resources only. Caller owns the returned cJSON tree.
  cJSON *readJson(const char *path,uint32_t cap=maxJsonFileBytes,bool checkIntegrity=true) {
    if (!mounted_ || !safeResourcePath(path) || cap>maxManifestBytes) return nullptr;
    if (checkIntegrity && !verifyFile(path,cap)) return nullptr;
    File f=SD.open(path,FILE_READ);
    if (!f) return nullptr;
    const uint32_t size=f.size();
    if (f.isDirectory() || size==0 || size>cap) { f.close(); return nullptr; }
    char *buffer=static_cast<char*>(malloc(size+1));
    if (!buffer) { f.close(); return nullptr; }
    const size_t got=f.readBytes(buffer,size);
    f.close();
    if (got!=size) { free(buffer); noteIoFailure(); return nullptr; }
    buffer[size]=0;
    cJSON *root=cJSON_ParseWithLengthOpts(buffer,size+1,nullptr,1);
    free(buffer);
    return root;
  }
  bool verifyFile(const char *path,uint32_t cap=maxJsonFileBytes) {
    if (!mounted_ || !safeResourcePath(path) || cap>maxManifestBytes) return false;
    cJSON *manifest=readJson("/manifest.json",maxManifestBytes,false);
    if (!manifest) return false;
    const cJSON *files=cJSON_GetObjectItemCaseSensitive(manifest,"files");
    const cJSON *match=nullptr;
    if (cJSON_IsArray(files)) {
      cJSON *item=nullptr;
      cJSON_ArrayForEach(item,files) {
        const cJSON *name=cJSON_GetObjectItemCaseSensitive(item,"path");
        if (cJSON_IsString(name) && strcmp(name->valuestring,path)==0) { match=item; break; }
      }
    }
    const cJSON *size=match?cJSON_GetObjectItemCaseSensitive(match,"size"):nullptr;
    const cJSON *digest=match?cJSON_GetObjectItemCaseSensitive(match,"sha256"):nullptr;
    if (!cJSON_IsNumber(size) || size->valuedouble<1 || size->valuedouble>cap ||
        !cJSON_IsString(digest) || strlen(digest->valuestring)!=64) {
      cJSON_Delete(manifest); return false;
    }
    File file=SD.open(path,FILE_READ);
    if (!file || file.isDirectory() || file.size()!=uint32_t(size->valuedouble)) {
      if (file) file.close(); cJSON_Delete(manifest); return false;
    }
    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    bool okay=mbedtls_sha256_starts(&sha,0)==0;
    uint8_t chunk[512],result[32];
    while (okay && file.available()) {
      const size_t expected=file.available()<int(sizeof(chunk))?file.available():sizeof(chunk);
      const size_t got=file.read(chunk,expected);
      okay=got==expected && mbedtls_sha256_update(&sha,chunk,got)==0;
    }
    okay=okay && mbedtls_sha256_finish(&sha,result)==0;
    mbedtls_sha256_free(&sha);
    file.close();
    if (okay) {
      static const char hex[]="0123456789abcdef";
      for (uint8_t i=0;i<32;++i)
        if (digest->valuestring[2*i]!=hex[result[i]>>4] ||
            digest->valuestring[2*i+1]!=hex[result[i]&15]) { okay=false; break; }
    }
    cJSON_Delete(manifest);
    return okay;
  }
 private:
  static constexpr uint32_t remountIntervalMs=5000;
  bool mount(uint32_t now) {
    lastAttempt_=now;
    mounted_=SD.begin(pins::sd_cs,SPI,clockHz_) && SD.cardType()!=CARD_NONE;
    approved_=false;
    if (!mounted_) { manifestStatus_=ManifestStatus::Missing; return false; }
    cJSON *manifest=readJson("/manifest.json",maxManifestBytes,false);
    if (!manifest) { manifestStatus_=ManifestStatus::Invalid; return true; }
    const cJSON *schema=cJSON_GetObjectItemCaseSensitive(manifest,"firmware_schema");
    const cJSON *version=cJSON_GetObjectItemCaseSensitive(manifest,"package_version");
    const cJSON *status=cJSON_GetObjectItemCaseSensitive(manifest,"dataset_status");
    const cJSON *files=cJSON_GetObjectItemCaseSensitive(manifest,"files");
    const cJSON *production=cJSON_GetObjectItemCaseSensitive(manifest,"production_ready");
    const bool valid=cJSON_IsNumber(schema) && schema->valueint==1 &&
        cJSON_IsNumber(version) && (version->valueint==1 || version->valueint==2) &&
        cJSON_IsString(status) &&
        cJSON_IsArray(files) && cJSON_GetArraySize(files)<=128;
    if (valid) approved_=strcmp(status->valuestring,"INSTRUCTOR_APPROVED")==0 &&
                         cJSON_IsTrue(production);
    manifestStatus_=valid?ManifestStatus::Valid:ManifestStatus::Invalid;
    cJSON_Delete(manifest);
    return true;
  }
  uint32_t clockHz_=pins::sd_clock_hz,lastAttempt_=0;
  bool spiStarted_=false,mounted_=false,approved_=false;
  ManifestStatus manifestStatus_=ManifestStatus::Missing;
};
}
