#include <cassert>
#include "../firmware/PinKdf.h"

// Plain FIPS 180-4 SHA-256 block function standing in for the chip's engine.
struct SoftwareSha {
  int held=0,turns=0;
  void acquire() { assert(!held); held=1; ++turns; }
  void release() { assert(held); held=0; }
  void compress(uint8_t state[32],const uint8_t block[64],bool first) {
    assert(held);
    static const uint32_t k[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    static const uint32_t iv[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    auto rd=[](const uint8_t *p) { return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3]; };
    auto rr=[](uint32_t x,int n) { return x>>n|x<<(32-n); };
    uint32_t h[8],v[8],w[64];
    for (int i=0;i<8;++i) v[i]=h[i]=first?iv[i]:rd(state+4*i);
    for (int i=0;i<64;++i) w[i]=i<16?rd(block+4*i):
      w[i-16]+(rr(w[i-15],7)^rr(w[i-15],18)^w[i-15]>>3)+w[i-7]+(rr(w[i-2],17)^rr(w[i-2],19)^w[i-2]>>10);
    for (int i=0;i<64;++i) {
      const uint32_t t1=v[7]+(rr(v[4],6)^rr(v[4],11)^rr(v[4],25))+((v[4]&v[5])^(~v[4]&v[6]))+k[i]+w[i];
      const uint32_t t2=(rr(v[0],2)^rr(v[0],13)^rr(v[0],22))+((v[0]&v[1])^(v[0]&v[2])^(v[1]&v[2]));
      for (int j=7;j>0;--j) v[j]=v[j-1];
      v[4]+=t1; v[0]=t1+t2;
    }
    for (int i=0;i<8;++i) { h[i]+=v[i]; for (int b=0;b<4;++b) state[4*i+b]=uint8_t(h[i]>>(24-8*b)); }
  }
};
struct Vector { uint8_t pin[6]; uint8_t salt[16]; uint32_t rounds; uint8_t expected[32]; };
static const Vector vectors[]={  // from Python hashlib.pbkdf2_hmac
  {{1,2,3,4,5,6},{200,211,222,233,244,255,10,21,32,43,54,65,76,87,98,109},1,{210,75,212,87,215,127,219,254,219,61,145,130,225,208,188,37,217,247,121,91,150,107,71,34,106,193,215,37,155,107,103,25}},
  {{0,0,0,0,0,0},{237,248,3,14,25,36,47,58,69,80,91,102,113,124,135,146},2,{158,119,219,182,217,32,183,81,166,95,239,204,86,186,66,127,239,80,201,157,198,144,72,245,150,51,155,47,20,68,217,159}},
  {{9,8,7,6,5,4},{18,29,40,51,62,73,84,95,106,117,128,139,150,161,172,183},1001,{145,224,39,161,215,154,31,68,162,241,185,48,238,123,61,174,128,170,230,241,130,64,14,177,249,57,55,132,82,0,11,109}},
  {{3,1,4,1,5,9},{55,66,77,88,99,110,121,132,143,154,165,176,187,198,209,220},120000,{228,127,72,193,138,178,182,89,79,167,240,72,6,109,159,68,25,27,115,255,182,75,173,39,72,252,60,87,33,84,103,45}},
};
int main() {
  for (const Vector &v: vectors) {
    SoftwareSha sha; uint8_t out[32]{};
    bb::pbkdf2Sha256(sha,v.pin,6,v.salt,v.rounds,out);
    assert(!memcmp(out,v.expected,32) && !sha.held);
    assert(sha.turns==int((v.rounds-1)/1000)+1); // the lock is shared regularly
  }
}
