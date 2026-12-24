#pragma once
#include <map>
#include <string>
#include <vector>
#include <string.h>
#include <stdint.h>
class Preferences {
 public:
  static std::map<std::string,std::vector<uint8_t>> &store() {
    static std::map<std::string,std::vector<uint8_t>> value; return value;
  }
  static bool &failWrites() { static bool value=false; return value; }
  bool begin(const char *,bool) { return true; }
  bool isKey(const char *key) { return store().count(key)!=0; }
  size_t getBytesLength(const char *key) { return isKey(key)?store()[key].size():0; }
  size_t getBytes(const char *key,void *out,size_t size) {
    if (getBytesLength(key)!=size) return 0;
    memcpy(out,store()[key].data(),size); return size;
  }
  size_t putBytes(const char *key,const void *in,size_t size) {
    if (failWrites()) return 0;
    const uint8_t *bytes=static_cast<const uint8_t*>(in);
    store()[key]=std::vector<uint8_t>(bytes,bytes+size); return size;
  }
  bool remove(const char *key) { return !failWrites() && store().erase(key)!=0; }
};
