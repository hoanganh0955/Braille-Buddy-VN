#pragma once
#include <stdint.h>

namespace bb {
class ReconnectPolicy {
 public:
  void reset(uint32_t now) { delay_=1000; next_=now; }
  void failed(uint32_t now) {
    next_=now+delay_;
    delay_=delay_<60000 ? (delay_>30000?60000:delay_*2) : 60000;
  }
  bool ready(uint32_t now) const { return int32_t(now-next_)>=0; }
  uint32_t nextDelayMs() const { return delay_; }
 private:
  uint32_t next_=0,delay_=1000;
};
}
