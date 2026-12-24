#pragma once
#include <Preferences.h>
#include "OfflineLearning.h"

namespace bb {
class NvsProgressStore : public ProgressStore {
 public:
  bool begin() {
#if defined(BB_ALLOW_SOURCE_VERIFIED_CONTENT)
    return prefs_.begin("bb-progress-dev",false);
#else
    return prefs_.begin("braille-vn-v1",false);
#endif
  }
  LoadResult load(Progress &out) override {
    const size_t length=prefs_.getBytesLength("progress");
    if (length==0) return LoadResult::Missing;
    if (length!=sizeof(out) ||
        prefs_.getBytes("progress",&out,sizeof(out))!=sizeof(out))
      return LoadResult::Corrupt;
    return LoadResult::Loaded;
  }
  bool save(const Progress &value) override {
    return prefs_.putBytes("progress",&value,sizeof(value))==sizeof(value);
  }
 private:
  Preferences prefs_;
};
}
