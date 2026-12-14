/* SPDX-License-Identifier: BSD-2-Clause */

/* Copyright (C) 2026 embedded brains GmbH & Co. KG */

/* The hash algorithm SHA-256 of FIPS PUB 180-4 section 6.2 */

#include <string.h>

#include "nopinion.h"

/* FIPS PUB 180-4 section 4.2.2 */
static const uint32_t k[ 64 ] = {
  0x428a2f98,
  0x71374491,
  0xb5c0fbcf,
  0xe9b5dba5,
  0x3956c25b,
  0x59f111f1,
  0x923f82a4,
  0xab1c5ed5,
  0xd807aa98,
  0x12835b01,
  0x243185be,
  0x550c7dc3,
  0x72be5d74,
  0x80deb1fe,
  0x9bdc06a7,
  0xc19bf174,
  0xe49b69c1,
  0xefbe4786,
  0x0fc19dc6,
  0x240ca1cc,
  0x2de92c6f,
  0x4a7484aa,
  0x5cb0a9dc,
  0x76f988da,
  0x983e5152,
  0xa831c66d,
  0xb00327c8,
  0xbf597fc7,
  0xc6e00bf3,
  0xd5a79147,
  0x06ca6351,
  0x14292967,
  0x27b70a85,
  0x2e1b2138,
  0x4d2c6dfc,
  0x53380d13,
  0x650a7354,
  0x766a0abb,
  0x81c2c92e,
  0x92722c85,
  0xa2bfe8a1,
  0xa81a664b,
  0xc24b8b70,
  0xc76c51a3,
  0xd192e819,
  0xd6990624,
  0xf40e3585,
  0x106aa070,
  0x19a4c116,
  0x1e376c08,
  0x2748774c,
  0x34b0bcb5,
  0x391c0cb3,
  0x4ed8aa4a,
  0x5b9cca4f,
  0x682e6ff3,
  0x748f82ee,
  0x78a5636f,
  0x84c87814,
  0x8cc70208,
  0x90befffa,
  0xa4506ceb,
  0xbef9a3f7,
  0xc67178f2
};

static uint32_t rotr( uint32_t x, int n )
{
  return ( x >> n ) | ( x << ( 32 - n ) );
}

/* FIPS PUB 180-4 section 6.2.2 for one message block of 64 bytes */
static void compress( uint32_t *h, const uint8_t *block )
{
  uint32_t w[ 64 ];
  uint32_t a = h[ 0 ];
  uint32_t b = h[ 1 ];
  uint32_t c = h[ 2 ];
  uint32_t d = h[ 3 ];
  uint32_t e = h[ 4 ];
  uint32_t f = h[ 5 ];
  uint32_t g = h[ 6 ];
  uint32_t hh = h[ 7 ];
  int      t;

  for ( t = 0; t < 16; ++t ) {
    w[ t ] = get_be32( block + 4 * t );
  }

  for ( t = 16; t < 64; ++t ) {
    uint32_t s0 = rotr( w[ t - 15 ], 7 ) ^ rotr( w[ t - 15 ], 18 ) ^
                  ( w[ t - 15 ] >> 3 );
    uint32_t s1 = rotr( w[ t - 2 ], 17 ) ^ rotr( w[ t - 2 ], 19 ) ^
                  ( w[ t - 2 ] >> 10 );

    w[ t ] = s1 + w[ t - 7 ] + s0 + w[ t - 16 ];
  }

  for ( t = 0; t < 64; ++t ) {
    uint32_t s1 = rotr( e, 6 ) ^ rotr( e, 11 ) ^ rotr( e, 25 );
    uint32_t ch = ( e & f ) ^ ( ~e & g );
    uint32_t t1 = hh + s1 + ch + k[ t ] + w[ t ];
    uint32_t s0 = rotr( a, 2 ) ^ rotr( a, 13 ) ^ rotr( a, 22 );
    uint32_t maj = ( a & b ) ^ ( a & c ) ^ ( b & c );
    uint32_t t2 = s0 + maj;

    hh = g;
    g = f;
    f = e;
    e = d + t1;
    d = c;
    c = b;
    b = a;
    a = t1 + t2;
  }

  h[ 0 ] += a;
  h[ 1 ] += b;
  h[ 2 ] += c;
  h[ 3 ] += d;
  h[ 4 ] += e;
  h[ 5 ] += f;
  h[ 6 ] += g;
  h[ 7 ] += hh;
}

void sha256_init( sha256_context *ctx )
{
  /* FIPS PUB 180-4 section 5.3.3 */
  static const uint32_t initial[ 8 ] = {
    0x6a09e667,
    0xbb67ae85,
    0x3c6ef372,
    0xa54ff53a,
    0x510e527f,
    0x9b05688c,
    0x1f83d9ab,
    0x5be0cd19
  };

  memcpy( ctx->h, initial, sizeof( ctx->h ) );
  ctx->used = 0;
  ctx->size = 0;
}

void sha256_update( sha256_context *ctx, const uint8_t *data, size_t size )
{
  ctx->size += size;

  if ( ctx->used > 0 ) {
    size_t n = 64 - ctx->used;

    if ( n > size ) {
      n = size;
    }

    memcpy( ctx->block + ctx->used, data, n );
    ctx->used += n;
    data += n;
    size -= n;

    if ( ctx->used < 64 ) {
      return;
    }

    compress( ctx->h, ctx->block );
    ctx->used = 0;
  }

  while ( size >= 64 ) {
    compress( ctx->h, data );
    data += 64;
    size -= 64;
  }

  memcpy( ctx->block, data, size );
  ctx->used = size;
}

void sha256_final( sha256_context *ctx, uint8_t *digest )
{
  uint8_t  tail[ 128 ];
  size_t   tail_size = ctx->used < 56 ? 64 : 128;
  uint64_t bits = ctx->size * 8;
  size_t   i;

  /* FIPS PUB 180-4 section 5.1.1 */
  memset( tail, 0, sizeof( tail ) );
  memcpy( tail, ctx->block, ctx->used );
  tail[ ctx->used ] = 0x80;

  for ( i = 0; i < 8; ++i ) {
    tail[ tail_size - 1 - i ] = (uint8_t) ( bits >> ( 8 * i ) );
  }

  for ( i = 0; i < tail_size; i += 64 ) {
    compress( ctx->h, tail + i );
  }

  for ( i = 0; i < 8; ++i ) {
    digest[ 4 * i ] = (uint8_t) ( ctx->h[ i ] >> 24 );
    digest[ 4 * i + 1 ] = (uint8_t) ( ctx->h[ i ] >> 16 );
    digest[ 4 * i + 2 ] = (uint8_t) ( ctx->h[ i ] >> 8 );
    digest[ 4 * i + 3 ] = (uint8_t) ctx->h[ i ];
  }
}

void sha256( const uint8_t *data, size_t size, uint8_t *digest )
{
  sha256_context ctx;

  sha256_init( &ctx );
  sha256_update( &ctx, data, size );
  sha256_final( &ctx, digest );
}
