/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup NopinionReqReportSarifSha256
 */

/*
 * Copyright (C) 2026 embedded brains GmbH & Co. KG
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * This file was automatically generated.  Do not edit it.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <string.h>

#include "nopinion.h"

#include <rtems/test.h>

/**
 * @defgroup NopinionReqReportSarifSha256 \
 *   spec:/nopinion/req/report-sarif-sha-256
 *
 * @ingroup NopinionTestsuitesValidation
 *
 * @brief Tests the action requirement.
 *
 * @{
 */

typedef enum {
  NopinionReqReportSarifSha256_Pre_Message_Empty,
  NopinionReqReportSarifSha256_Pre_Message_Abc,
  NopinionReqReportSarifSha256_Pre_Message_TwoBlocks,
  NopinionReqReportSarifSha256_Pre_Message_Million,
  NopinionReqReportSarifSha256_Pre_Message_NA
} NopinionReqReportSarifSha256_Pre_Message;

typedef enum {
  NopinionReqReportSarifSha256_Post_Digest_Empty,
  NopinionReqReportSarifSha256_Post_Digest_Abc,
  NopinionReqReportSarifSha256_Post_Digest_TwoBlocks,
  NopinionReqReportSarifSha256_Post_Digest_Million,
  NopinionReqReportSarifSha256_Post_Digest_NA
} NopinionReqReportSarifSha256_Post_Digest;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Message_NA : 1;
  uint8_t Post_Digest : 3;
} NopinionReqReportSarifSha256_Entry;

/**
 * @brief Test context for spec:/nopinion/req/report-sarif-sha-256 test case.
 */
typedef struct {
  /**
   * @brief This member contains the size of the message in bytes.
   */
  size_t size;

  /**
   * @brief This member contains the message digest.
   */
  uint8_t digest[ 32 ];

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 1 ];

    /**
     * @brief If this member is true, then the test action loop is executed.
     */
    bool in_action_loop;

    /**
     * @brief This member contains the next transition map index.
     */
    size_t index;

    /**
     * @brief This member contains the current transition map entry.
     */
    NopinionReqReportSarifSha256_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} NopinionReqReportSarifSha256_Context;

static NopinionReqReportSarifSha256_Context
  NopinionReqReportSarifSha256_Instance;

static const char *const NopinionReqReportSarifSha256_PreDesc_Message[] =
  { "Empty", "Abc", "TwoBlocks", "Million", "NA" };

static const char *const *const NopinionReqReportSarifSha256_PreDesc[] = {
  NopinionReqReportSarifSha256_PreDesc_Message,
  NULL
};

static uint8_t message[ 1000000 ];

/* Checks the message digest against the hexadecimal string */
static void CheckDigest(
  const NopinionReqReportSarifSha256_Context *ctx,
  const char                                 *expected
)
{
  char   digest[ 65 ];
  size_t i;

  for ( i = 0; i < sizeof( ctx->digest ); ++i ) {
    (void) snprintf( &digest[ 2 * i ], 3, "%02x", ctx->digest[ i ] );
  }

  T_eq_str( digest, expected );
}

static void NopinionReqReportSarifSha256_Pre_Message_Prepare(
  NopinionReqReportSarifSha256_Context    *ctx,
  NopinionReqReportSarifSha256_Pre_Message state
)
{
  switch ( state ) {
    case NopinionReqReportSarifSha256_Pre_Message_Empty: {
      /*
       * While the message is empty.
       */
      ctx->size = 0;
      break;
    }

    case NopinionReqReportSarifSha256_Pre_Message_Abc: {
      /*
       * While the message is the string abc of 24 bits.
       */
      memcpy( message, "abc", 3 );
      ctx->size = 3;
      break;
    }

    case NopinionReqReportSarifSha256_Pre_Message_TwoBlocks: {
      /*
       * While the message is the string
       * abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq of 448 bits.
       */
      memcpy(
        message,
        "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
        56
      );
      ctx->size = 56;
      break;
    }

    case NopinionReqReportSarifSha256_Pre_Message_Million: {
      /*
       * While the message is one million repetitions of the character a.
       */
      memset( message, 'a', 1000000 );
      ctx->size = 1000000;
      break;
    }

    case NopinionReqReportSarifSha256_Pre_Message_NA:
      break;
  }
}

static void NopinionReqReportSarifSha256_Post_Digest_Check(
  NopinionReqReportSarifSha256_Context    *ctx,
  NopinionReqReportSarifSha256_Post_Digest state
)
{
  switch ( state ) {
    case NopinionReqReportSarifSha256_Post_Digest_Empty: {
      /*
       * The message digest shall be
       * e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855.
       */
      CheckDigest(
        ctx,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
      );
      break;
    }

    case NopinionReqReportSarifSha256_Post_Digest_Abc: {
      /*
       * The message digest shall be
       * ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad.
       */
      CheckDigest(
        ctx,
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
      );
      break;
    }

    case NopinionReqReportSarifSha256_Post_Digest_TwoBlocks: {
      /*
       * The message digest shall be
       * 248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1.
       */
      CheckDigest(
        ctx,
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"
      );
      break;
    }

    case NopinionReqReportSarifSha256_Post_Digest_Million: {
      /*
       * The message digest shall be
       * cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0.
       */
      CheckDigest(
        ctx,
        "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"
      );
      break;
    }

    case NopinionReqReportSarifSha256_Post_Digest_NA:
      break;
  }
}

static void NopinionReqReportSarifSha256_Action(
  NopinionReqReportSarifSha256_Context *ctx
)
{
  sha256( message, ctx->size, ctx->digest );
}

/* clang-format off */

static const NopinionReqReportSarifSha256_Entry
NopinionReqReportSarifSha256_Entries[] = {
  { 0, 0, NopinionReqReportSarifSha256_Post_Digest_Empty },
  { 0, 0, NopinionReqReportSarifSha256_Post_Digest_Abc },
  { 0, 0, NopinionReqReportSarifSha256_Post_Digest_TwoBlocks },
  { 0, 0, NopinionReqReportSarifSha256_Post_Digest_Million }
};

static const uint8_t
NopinionReqReportSarifSha256_Map[] = {
  0, 1, 2, 3
};

/* clang-format on */

static size_t NopinionReqReportSarifSha256_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  NopinionReqReportSarifSha256_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope(
      NopinionReqReportSarifSha256_PreDesc,
      buf,
      n,
      ctx->Map.pcs
    );
  }

  return 0;
}

static T_fixture NopinionReqReportSarifSha256_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = NopinionReqReportSarifSha256_Scope,
  .initial_context = &NopinionReqReportSarifSha256_Instance
};

static inline NopinionReqReportSarifSha256_Entry
NopinionReqReportSarifSha256_PopEntry(
  NopinionReqReportSarifSha256_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return NopinionReqReportSarifSha256_Entries
    [ NopinionReqReportSarifSha256_Map[ index ] ];
}

static void NopinionReqReportSarifSha256_TestVariant(
  NopinionReqReportSarifSha256_Context *ctx
)
{
  NopinionReqReportSarifSha256_Pre_Message_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  NopinionReqReportSarifSha256_Action( ctx );
  NopinionReqReportSarifSha256_Post_Digest_Check(
    ctx,
    ctx->Map.entry.Post_Digest
  );
}

/**
 * @fn void T_case_body_NopinionReqReportSarifSha256( void )
 */
T_TEST_CASE_FIXTURE(
  NopinionReqReportSarifSha256,
  &NopinionReqReportSarifSha256_Fixture
)
{
  NopinionReqReportSarifSha256_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;

  for (
    ctx->Map.pcs[ 0 ] = NopinionReqReportSarifSha256_Pre_Message_Empty;
    ctx->Map.pcs[ 0 ] < NopinionReqReportSarifSha256_Pre_Message_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = NopinionReqReportSarifSha256_PopEntry( ctx );
    NopinionReqReportSarifSha256_TestVariant( ctx );
  }
}

/** @} */
