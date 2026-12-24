#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <initializer_list>

namespace bb {
// PBKDF2-HMAC-SHA256 with one 32-byte output block. Same result as the library
// call, but the two HMAC key blocks are hashed once instead of in every round.
// Engine::compress(state,block,first) runs one SHA-256 block; state and block are
// kept in message byte order, and `first` starts from the standard initial value.
template <typename Engine>
void pbkdf2Sha256(Engine &engine,const uint8_t *password,size_t passwordBytes,
                  const uint8_t salt[16],uint32_t iterations,uint8_t out[32]) {
  constexpr uint32_t roundsPerTurn=1000; // then let TLS use the hash hardware
  alignas(4) uint8_t inner[32],outer[32],block[64],state[32],total[32];
  if (passwordBytes>64) return; // the PIN has 6 digits
  engine.acquire();
  for (uint8_t pad: {uint8_t(0x36),uint8_t(0x5c)}) {
    memset(block,pad,sizeof(block));
    for (size_t i=0;i<passwordBytes;++i) block[i]^=password[i];
    engine.compress(pad==0x36?inner:outer,block,true);
  }
  // First message: salt and block number 1; padded length 64+20 bytes.
  memset(block,0,sizeof(block));
  memcpy(block,salt,16); block[19]=1; block[20]=0x80; block[62]=0x02; block[63]=0xa0;
  memcpy(state,inner,32); engine.compress(state,block,false);
  // Every later message is one 32-byte hash; padded length 64+32 bytes.
  memset(block,0,sizeof(block));
  block[32]=0x80; block[62]=0x03;
  memcpy(block,state,32); memcpy(state,outer,32); engine.compress(state,block,false);
  memcpy(total,state,32);
  for (uint32_t round=1;round<iterations;++round) {
    if (round%roundsPerTurn==0) { engine.release(); engine.acquire(); }
    memcpy(block,state,32); memcpy(state,inner,32); engine.compress(state,block,false);
    memcpy(block,state,32); memcpy(state,outer,32); engine.compress(state,block,false);
    for (uint8_t i=0;i<32;++i) total[i]^=state[i];
  }
  engine.release();
  memcpy(out,total,32);
  for (volatile uint8_t *p: {inner,outer,state,total}) for (uint8_t i=0;i<32;++i) p[i]=0;
  for (uint8_t i=0;i<64;++i) static_cast<volatile uint8_t *>(block)[i]=0;
}
}
