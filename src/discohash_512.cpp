// also known as BEBB4185
// Copyright 2020 Cris Stringfellow
// https://github.com/dosyago/discohash
#include <cstdio>
#include <inttypes.h>
#include <cstring>
#include <iostream>
#include "discohash.h"

constexpr int STATE = 64;
constexpr int STATEM = STATE-1;
constexpr int STATE64 = STATE >> 3;
constexpr int HSTATE64 = STATE64 >> 1;
constexpr int STATE64M = STATE64-1;
constexpr int HSTATE64M = HSTATE64-1;
// The state is declared as uint64_t and only viewed as bytes, never the other
// way round: typed access to a byte array is a strict-aliasing violation,
// which gcc -O3 miscompiles.
static uint64_t dcs[STATE64] = {0};
static uint8_t *const dcs8 = (uint8_t *)dcs;
constexpr uint64_t P = 0xFFFFFFFFFFFFFFFF - 58;
constexpr uint64_t Q = 13166748625691186689U;

  static inline uint64_t rot( uint64_t v, int n) 
  {
    n = n & 63U;
    if (n)
        v = (v >> n) | (v << (64-n));
    return v; 
  }

  static inline uint8_t rot8( uint8_t v, int n) 
  {
    n = n & 7U;
    if (n)
        v = (v >> n) | (v << (8-n));
    return v; 
  }

  static inline void mix(const int A)
  {
    const int B = A+1;
    dcs[A] *= P;
    dcs[A] = rot(dcs[A], 23);
    dcs[A] *= Q;
    
    dcs[B] ^= dcs[A];

    dcs[B] *= P;
    dcs[B] = rot(dcs[B], 23);
    dcs[B] *= Q;
  }

  // m8 may be unaligned, and may be the state itself
  static inline void round( const uint8_t * m8, int len )
  {
    int index = 0;
    int sindex = 0;
    uint64_t counter = 0xfaccadaccad09997;
    uint8_t counter8 = 137;

    for( int Len = len >> 3; index < Len; index++) {
      uint64_t m;
      memcpy(&m, m8 + 8*index, 8);
      dcs[sindex] += rot(m + index + counter + 1, 23);
      memcpy(&m, m8 + 8*index, 8); // reload: m8 may be the state
      counter += ~m + 1;
      switch(sindex) {
        case 1:
          mix(0);
          sindex++;
          break;
        case 3:
          mix(2);
          sindex++;
          break;
        case 5: 
          mix(4);
          sindex++;
          break;
        case 7:
          mix(6);
          sindex = 0;
          break;
        default:
          sindex++;
          break;
      }
    }

    mix(1);
    mix(3);
    mix(5);


    index <<= 3;
    sindex = index&(STATEM);
    for( ; index < len; index++) {
      dcs8[sindex] += rot8(m8[index] + index + counter8 + 1, 23);
      counter8 += ~m8[index] + 1;
      mix(index%STATE64M);
      if ( sindex >= STATEM ) {
        sindex = 0;
      } else {
        sindex++;
      }
    }

    mix(0);
    mix(1);
    mix(2);
    mix(3);
    mix(4);
    mix(5);
    mix(6);
  }

  void DISCoHAsH_512_64 ( const void * key, int len, unsigned seed, void * out )
  {
    const uint8_t *key8Arr = (uint8_t *)key;
    uint32_t seed32Arr[4];

    // the cali number from the Matrix (1999)
    seed32Arr[0] = 0xc5550690;
    seed32Arr[0] -= seed;
    seed32Arr[1] = 1 + seed;
    seed32Arr[2] = ~(1 - seed);
    seed32Arr[3] = (1+seed) * 0xf00dacca;

    // nothing up my sleeve
    dcs[0] = 0x123456789abcdef0;
    dcs[1] = 0x0fedcba987654321;
    dcs[2] = 0xaccadacca80081e5;
    dcs[3] = 0xf00baaf00f00baaa;
    dcs[4] = 0xbeefdeadbeefc0de;
    dcs[5] = 0xabad1deafaced00d;
    dcs[6] = 0xfaceb00cfacec0de;
    dcs[7] = 0xdeadc0dedeadbeef;

    round( key8Arr, len );
    round( (const uint8_t *)seed32Arr, 16 );
    round( dcs8, STATE );

    // 512-bit internal state 256-bit output
    uint64_t h[4] = {0}; // This will hold the final 256-bit output

    h[0] -= dcs[2];
    h[0] -= dcs[3];
    h[0] -= dcs[6];
    h[0] -= dcs[7];

    h[1] = dcs[2] ^ dcs[3] ^ dcs[6] ^ dcs[7];

    h[2] -= dcs[0];
    h[2] -= dcs[1];
    h[2] -= dcs[4];
    h[2] -= dcs[5];

    h[3] = dcs[0] ^ dcs[1] ^ dcs[4] ^ dcs[5];

    memcpy(out, h, sizeof(h));
  }
