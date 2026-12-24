#pragma once
#include <stdint.h>
#include <stddef.h>
// Not a KDF: a distinct output per PIN and salt is all the flow tests need.
inline int mbedtls_pkcs5_pbkdf2_hmac_ext(int,const uint8_t *pin,size_t pinSize,
    const uint8_t *salt,size_t saltSize,unsigned,uint32_t size,uint8_t *out) {
  uint32_t hash=2166136261UL;
  for (size_t i=0;i<pinSize;++i) hash=(hash^pin[i])*16777619UL;
  for (size_t i=0;i<saltSize;++i) hash=(hash^salt[i])*16777619UL;
  for (uint32_t i=0;i<size;++i) { hash=(hash^i)*16777619UL; out[i]=uint8_t(hash>>24); }
  return 0;
}
