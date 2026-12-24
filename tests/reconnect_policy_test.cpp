#include <assert.h>
#include "../firmware/ReconnectPolicy.h"
using namespace bb;
int main() {
  ReconnectPolicy retry;
  retry.reset(100);
  assert(retry.ready(100));
  retry.failed(100);
  assert(!retry.ready(1099) && retry.ready(1100));
  assert(retry.nextDelayMs()==2000);
  retry.failed(1100);
  assert(!retry.ready(3099) && retry.ready(3100));
  for (int i=0;i<12;++i) retry.failed(3100+i*60000U);
  assert(retry.nextDelayMs()==60000);
  retry.reset(999999);
  assert(retry.nextDelayMs()==1000 && retry.ready(999999));
  // millis() wraps; signed relative comparisons remain valid for <2^31 ms.
  retry.reset(0xfffffff0UL);
  retry.failed(0xfffffff0UL);
  assert(!retry.ready(0x000003d7UL));
  assert(retry.ready(0x000003d8UL));
}
