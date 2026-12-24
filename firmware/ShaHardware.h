#pragma once
#include <hal/sha_ll.h>
#include <sha/sha_core.h>

namespace bb {
// Direct use of the ESP32-S3 SHA block, under the lock that mbedTLS also takes.
struct ShaHardware {
  void acquire() { esp_sha_acquire_hardware(); sha_ll_set_mode(SHA2_256); }
  void release() { esp_sha_release_hardware(); }
  void compress(uint8_t state[32],const uint8_t block[64],bool first) {
    if (!first) sha_ll_write_digest(SHA2_256,state,8);
    sha_ll_fill_text_block(block,16);
    if (first) sha_ll_start_block(SHA2_256);
    else sha_ll_continue_block(SHA2_256);
    while (sha_ll_busy()) {}
    sha_ll_read_digest(SHA2_256,state,8);
  }
};
}
