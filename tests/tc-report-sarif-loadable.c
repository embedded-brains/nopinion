/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup NopinionReqReportSarifLoadable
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

#include <string.h>

#include "nopinion.h"
#include "sha256.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup NopinionReqReportSarifLoadable \
 *   spec:/nopinion/req/report-sarif-loadable
 *
 * @ingroup NopinionTestsuitesValidation
 *
 * @brief Tests the action requirement.
 *
 * @{
 */

typedef enum {
  NopinionReqReportSarifLoadable_Pre_Sections_None,
  NopinionReqReportSarifLoadable_Pre_Sections_Code,
  NopinionReqReportSarifLoadable_Pre_Sections_Second,
  NopinionReqReportSarifLoadable_Pre_Sections_NoBits,
  NopinionReqReportSarifLoadable_Pre_Sections_NotAlloc,
  NopinionReqReportSarifLoadable_Pre_Sections_NA
} NopinionReqReportSarifLoadable_Pre_Sections;

typedef enum {
  NopinionReqReportSarifLoadable_Pre_Relocations_None,
  NopinionReqReportSarifLoadable_Pre_Relocations_Named,
  NopinionReqReportSarifLoadable_Pre_Relocations_Swapped,
  NopinionReqReportSarifLoadable_Pre_Relocations_Rel,
  NopinionReqReportSarifLoadable_Pre_Relocations_Section,
  NopinionReqReportSarifLoadable_Pre_Relocations_Unrelated,
  NopinionReqReportSarifLoadable_Pre_Relocations_NA
} NopinionReqReportSarifLoadable_Pre_Relocations;

typedef enum {
  NopinionReqReportSarifLoadable_Pre_Input_Valid,
  NopinionReqReportSarifLoadable_Pre_Input_Header,
  NopinionReqReportSarifLoadable_Pre_Input_Names,
  NopinionReqReportSarifLoadable_Pre_Input_Name,
  NopinionReqReportSarifLoadable_Pre_Input_Content,
  NopinionReqReportSarifLoadable_Pre_Input_Relocations,
  NopinionReqReportSarifLoadable_Pre_Input_SymbolTable,
  NopinionReqReportSarifLoadable_Pre_Input_SymbolIndex,
  NopinionReqReportSarifLoadable_Pre_Input_SymbolName,
  NopinionReqReportSarifLoadable_Pre_Input_SectionIndex,
  NopinionReqReportSarifLoadable_Pre_Input_NA
} NopinionReqReportSarifLoadable_Pre_Input;

typedef enum {
  NopinionReqReportSarifLoadable_Post_Result_Digest,
  NopinionReqReportSarifLoadable_Post_Result_Absent,
  NopinionReqReportSarifLoadable_Post_Result_NA
} NopinionReqReportSarifLoadable_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Sections_NA : 1;
  uint8_t Pre_Relocations_NA : 1;
  uint8_t Pre_Input_NA : 1;
  uint8_t Post_Result : 2;
} NopinionReqReportSarifLoadable_Entry;

/**
 * @brief Test context for spec:/nopinion/req/report-sarif-loadable test case.
 */
typedef struct {
  /**
   * @brief This member contains the image of the ELF file.
   */
  TxImage image;

  /**
   * @brief This member contains the ELF file.
   */
  uint8_t buf[ 4096 ];

  /**
   * @brief This member contains the size of the ELF file.
   */
  size_t size;

  /**
   * @brief This member is true, if the ELF file has no section header.
   */
  bool no_sections;

  /**
   * @brief This member describes the second section.
   */
  int second;

  /**
   * @brief This member describes the relocation which the message holds.
   */
  int relocation;

  /**
   * @brief This member describes the defect of the ELF file.
   */
  int input;

  /**
   * @brief This member contains the return value of the function.
   */
  bool ok;

  /**
   * @brief This member contains the message digest of the function.
   */
  uint8_t digest[ 32 ];

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 3 ];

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
    NopinionReqReportSarifLoadable_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} NopinionReqReportSarifLoadable_Context;

static NopinionReqReportSarifLoadable_Context
  NopinionReqReportSarifLoadable_Instance;

static const char *const NopinionReqReportSarifLoadable_PreDesc_Sections[] =
  { "None", "Code", "Second", "NoBits", "NotAlloc", "NA" };

static const char *const NopinionReqReportSarifLoadable_PreDesc_Relocations[] =
  { "None", "Named", "Swapped", "Rel", "Section", "Unrelated", "NA" };

static const char *const NopinionReqReportSarifLoadable_PreDesc_Input[] = {
  "Valid",
  "Header",
  "Names",
  "Name",
  "Content",
  "Relocations",
  "SymbolTable",
  "SymbolIndex",
  "SymbolName",
  "SectionIndex",
  "NA"
};

static const char *const *const NopinionReqReportSarifLoadable_PreDesc[] = {
  NopinionReqReportSarifLoadable_PreDesc_Sections,
  NopinionReqReportSarifLoadable_PreDesc_Relocations,
  NopinionReqReportSarifLoadable_PreDesc_Input,
  NULL
};

#define SECOND_NONE 0

#define SECOND_ALLOC 1

#define SECOND_NOBITS 2

#define SECOND_NOT_ALLOC 3

#define RELOCATION_NONE 0

#define RELOCATION_NAMED 1

#define RELOCATION_REL 2

#define RELOCATION_SECTION 3

#define INPUT_VALID 0

#define INPUT_HEADER 1

#define INPUT_NAMES 2

#define INPUT_NAME 3

#define INPUT_CONTENT 4

#define INPUT_RELOCATIONS 5

#define INPUT_SYMBOL_TABLE 6

#define INPUT_SYMBOL_INDEX 7

#define INPUT_SYMBOL_NAME 8

#define INPUT_SECTION_INDEX 9

/*
 * Adds the function symbols a and b in this order or swapped, and the
 * section symbol of the code section .text as the third symbol.
 */
static void AddSymbols(
  NopinionReqReportSarifLoadable_Context *ctx,
  bool                                    swapped
)
{
  TxAddSymbol( &ctx->image, swapped ? "b" : "a", 0, 0x12, TX_SECTION_TEXT );
  TxAddSymbol( &ctx->image, swapped ? "a" : "b", 4, 0x12, TX_SECTION_TEXT );
  TxAddSymbol( &ctx->image, "", 0, 0x03, TX_SECTION_TEXT );
}

/* Returns the offset of the symbol of the first relocation in the file */
static size_t FirstSymbol(
  const NopinionReqReportSarifLoadable_Context *ctx,
  size_t                                        symtab,
  size_t                                        rela
)
{
  uint32_t info = TxGet32( ctx->buf + TxGet32( ctx->buf + rela + 16 ) + 4 );

  return symtab + 16 * ( info >> 8 );
}

static void Put8( SHA256_CTX *sha, uint8_t value )
{
  SHA256_Update( sha, &value, 1 );
}

static void Put32( SHA256_CTX *sha, uint32_t value )
{
  uint8_t b[ 4 ];

  TxPut32( b, value );
  SHA256_Update( sha, b, sizeof( b ) );
}

static void PutName( SHA256_CTX *sha, const char *name )
{
  Put32( sha, (uint32_t) strlen( name ) );
  SHA256_Update( sha, name, strlen( name ) );
}

/*
 * Computes the expected message digest from the description of the ELF file
 * which TxBuildElf() writes, without a look at the ELF file.
 */
static void ExpectedDigest(
  const NopinionReqReportSarifLoadable_Context *ctx,
  uint8_t                                      *digest
)
{
  SHA256_CTX sha;
  size_t     i;

  SHA256_Init( &sha );
  Put8( &sha, 1 );
  Put8( &sha, 2 );
  Put8( &sha, 0 );
  Put8( &sha, 2 );
  Put32( &sha, 0 );

  if ( !ctx->no_sections ) {
    PutName( &sha, ".text" );
    Put32( &sha, 1 );
    Put32( &sha, 6 );
    Put32( &sha, 4 );
    Put32( &sha, (uint32_t) ( 4 * ctx->image.count ) );

    for ( i = 0; i < ctx->image.count; ++i ) {
      Put32( &sha, ctx->image.code[ i ] );
    }

    if ( ctx->relocation != RELOCATION_NONE ) {
      Put32( &sha, ctx->relocation == RELOCATION_REL ? 9 : 4 );
      Put32( &sha, 4 );
      Put32( &sha, TX_R_SPARC_WDISP30 );
      Put32( &sha, ctx->relocation == RELOCATION_REL ? 0 : 5 );

      if ( ctx->relocation == RELOCATION_SECTION ) {
        Put8( &sha, 0x03 );
        PutName( &sha, ".text" );
      } else {
        Put8( &sha, 0x12 );
        PutName( &sha, "a" );
      }
    }

    if ( ctx->second == SECOND_ALLOC || ctx->second == SECOND_NOBITS ) {
      PutName( &sha, ".text.g" );
      Put32( &sha, ctx->second == SECOND_ALLOC ? 1 : 8 );
      Put32( &sha, 6 );
      Put32( &sha, 4 );
      Put32( &sha, 4 );

      if ( ctx->second == SECOND_ALLOC ) {
        Put32( &sha, TxNop() );
      }
    }
  }

  SHA256_Final( digest, &sha );
}

static void NopinionReqReportSarifLoadable_Pre_Sections_Prepare(
  NopinionReqReportSarifLoadable_Context     *ctx,
  NopinionReqReportSarifLoadable_Pre_Sections state
)
{
  switch ( state ) {
    case NopinionReqReportSarifLoadable_Pre_Sections_None: {
      /*
       * While the ELF file has no section header.
       */
      ctx->no_sections = true;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Sections_Code: {
      /*
       * While the ELF file has one section with the flag SHF_ALLOC, the code
       * section .text.
       */
      ctx->second = SECOND_NONE;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Sections_Second: {
      /*
       * While the ELF file has the code section .text and a second section
       * with the flag SHF_ALLOC and the type SHT_PROGBITS after the relocation
       * section.
       */
      TxAppend2( &ctx->image, TxNop() );
      ctx->second = SECOND_ALLOC;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Sections_NoBits: {
      /*
       * While the ELF file has the code section .text and a second section
       * with the flag SHF_ALLOC and the type SHT_NOBITS after the relocation
       * section.
       */
      TxAppend2( &ctx->image, TxNop() );
      ctx->second = SECOND_NOBITS;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Sections_NotAlloc: {
      /*
       * While the ELF file has the code section .text and a second section
       * with content and without the flag SHF_ALLOC after the relocation
       * section.
       */
      TxAppend2( &ctx->image, TxNop() );
      ctx->second = SECOND_NOT_ALLOC;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Sections_NA:
      break;
  }
}

static void NopinionReqReportSarifLoadable_Pre_Relocations_Prepare(
  NopinionReqReportSarifLoadable_Context        *ctx,
  NopinionReqReportSarifLoadable_Pre_Relocations state
)
{
  switch ( state ) {
    case NopinionReqReportSarifLoadable_Pre_Relocations_None: {
      /*
       * While the code section .text has no relocation.
       */
      ctx->relocation = RELOCATION_NONE;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Relocations_Named: {
      /*
       * While the code section .text has one relocation of a SHT_RELA section
       * against the function symbol a, which is the first symbol of the symbol
       * table.
       */
      AddSymbols( ctx, false );
      TxAddRelocationTo( &ctx->image, 1, TX_R_SPARC_WDISP30, 1, 5 );
      ctx->relocation = RELOCATION_NAMED;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Relocations_Swapped: {
      /*
       * While the code section .text has one relocation of a SHT_RELA section
       * against the function symbol a, which is the second symbol of the
       * symbol table.
       */
      AddSymbols( ctx, true );
      TxAddRelocationTo( &ctx->image, 1, TX_R_SPARC_WDISP30, 2, 5 );
      ctx->relocation = RELOCATION_NAMED;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Relocations_Rel: {
      /*
       * While the code section .text has one relocation of a SHT_REL section
       * against the function symbol a.
       */
      AddSymbols( ctx, false );
      ctx->image.rel = true;
      TxAddRelocationTo( &ctx->image, 1, TX_R_SPARC_WDISP30, 1, 0 );
      ctx->relocation = RELOCATION_REL;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Relocations_Section: {
      /*
       * While the code section .text has one relocation of a SHT_RELA section
       * against the section symbol of the code section .text.
       */
      AddSymbols( ctx, false );
      TxAddRelocationTo( &ctx->image, 1, TX_R_SPARC_WDISP30, 3, 5 );
      ctx->relocation = RELOCATION_SECTION;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Relocations_Unrelated: {
      /*
       * While the ELF file has one relocation of a SHT_RELA section for the
       * symbol table section, which has no flag SHF_ALLOC.
       */
      AddSymbols( ctx, false );
      TxAddRelocationTo( &ctx->image, 1, TX_R_SPARC_WDISP30, 1, 5 );
      ctx->image.relocation_info = TX_SECTION_SYMTAB;
      ctx->relocation = RELOCATION_NONE;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Relocations_NA:
      break;
  }
}

static void NopinionReqReportSarifLoadable_Pre_Input_Prepare(
  NopinionReqReportSarifLoadable_Context  *ctx,
  NopinionReqReportSarifLoadable_Pre_Input state
)
{
  switch ( state ) {
    case NopinionReqReportSarifLoadable_Pre_Input_Valid: {
      /*
       * While the ELF file has no defect.
       */
      ctx->input = INPUT_VALID;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_Header: {
      /*
       * While the ELF header gives the data encoding of little-endian.
       */
      ctx->input = INPUT_HEADER;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_Names: {
      /*
       * While the section name string table extends beyond the end of the ELF
       * file.
       */
      ctx->input = INPUT_NAMES;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_Name: {
      /*
       * While the name of the code section .text starts beyond the end of the
       * section name string table.
       */
      ctx->input = INPUT_NAME;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_Content: {
      /*
       * While the content of the code section .text extends beyond the end of
       * the ELF file.
       */
      ctx->input = INPUT_CONTENT;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_Relocations: {
      /*
       * While the relocation section extends beyond the end of the ELF file.
       */
      ctx->input = INPUT_RELOCATIONS;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_SymbolTable: {
      /*
       * While the link of the relocation section names the code section .text
       * and not a symbol table.
       */
      ctx->input = INPUT_SYMBOL_TABLE;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_SymbolIndex: {
      /*
       * While the symbol index of the first relocation is beyond the end of
       * the symbol table.
       */
      ctx->input = INPUT_SYMBOL_INDEX;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_SymbolName: {
      /*
       * While the name of the symbol of the first relocation starts beyond the
       * end of the string table.
       */
      ctx->input = INPUT_SYMBOL_NAME;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_SectionIndex: {
      /*
       * While the section index of the symbol of the first relocation is
       * beyond the section count.
       */
      ctx->input = INPUT_SECTION_INDEX;
      break;
    }

    case NopinionReqReportSarifLoadable_Pre_Input_NA:
      break;
  }
}

static void NopinionReqReportSarifLoadable_Post_Result_Check(
  NopinionReqReportSarifLoadable_Context    *ctx,
  NopinionReqReportSarifLoadable_Post_Result state
)
{
  switch ( state ) {
    case NopinionReqReportSarifLoadable_Post_Result_Digest: {
      /*
       * The function shall return true and write the loadable message digest
       * of the ELF file to the digest area.
       */
      uint8_t expected[ 32 ];

      T_true( ctx->ok );
      ExpectedDigest( ctx, expected );
      T_eq_mem( ctx->digest, expected, sizeof( expected ) );
      break;
    }

    case NopinionReqReportSarifLoadable_Post_Result_Absent: {
      /*
       * The function shall return false.
       */
      T_false( ctx->ok );
      break;
    }

    case NopinionReqReportSarifLoadable_Post_Result_NA:
      break;
  }
}

static void NopinionReqReportSarifLoadable_Prepare(
  NopinionReqReportSarifLoadable_Context *ctx
)
{
  TxImageInit( &ctx->image );
  TxAppend( &ctx->image, TxSt() );
  TxAppend( &ctx->image, TxAdd() );
  ctx->no_sections = false;
  ctx->second = SECOND_NONE;
  ctx->relocation = RELOCATION_NONE;
  ctx->input = INPUT_VALID;
}

static void NopinionReqReportSarifLoadable_Action(
  NopinionReqReportSarifLoadable_Context *ctx
)
{
  size_t symtab;
  size_t rela;
  size_t text;

  ctx->size = TxBuildElf( &ctx->image, ctx->buf, sizeof( ctx->buf ) );
  text = TxSectionHeader( ctx->buf, TX_SECTION_TEXT );
  symtab = TxGet32(
    ctx->buf + TxSectionHeader( ctx->buf, TX_SECTION_SYMTAB ) + 16
  );
  rela = TxSectionHeader( ctx->buf, TX_SECTION_RELA );

  if ( ctx->second == SECOND_NOBITS ) {
    TxPut32(
      ctx->buf + TxSectionHeader( ctx->buf, TX_SECTION_TEXT_2 ) + 4,
      8
    );
  } else if ( ctx->second == SECOND_NOT_ALLOC ) {
    TxPut32(
      ctx->buf + TxSectionHeader( ctx->buf, TX_SECTION_TEXT_2 ) + 8,
      0
    );
  }

  if ( ctx->no_sections ) {
    TxPut16( ctx->buf + 48, 0 );
  }

  switch ( ctx->input ) {
    case INPUT_HEADER:
      ctx->buf[ 5 ] = 1;
      break;
    case INPUT_NAMES:
      TxPut32(
        ctx->buf + TxSectionHeader( ctx->buf, TX_SECTION_SHSTRTAB ) + 16,
        0xffff0000
      );
      break;
    case INPUT_NAME:
      TxPut32( ctx->buf + text, 0x10000 );
      break;
    case INPUT_CONTENT:
      TxPut32( ctx->buf + text + 20, 0x10000 );
      break;
    case INPUT_RELOCATIONS:
      TxPut32( ctx->buf + rela + 16, 0xffff0000 );
      break;
    case INPUT_SYMBOL_TABLE:
      TxPut32( ctx->buf + rela + 24, TX_SECTION_TEXT );
      break;
    case INPUT_SYMBOL_INDEX:
      TxPut32(
        ctx->buf + TxGet32( ctx->buf + rela + 16 ) + 4,
        ( 99U << 8 ) | TX_R_SPARC_WDISP30
      );
      break;
    case INPUT_SYMBOL_NAME:
      TxPut32( ctx->buf + FirstSymbol( ctx, symtab, rela ), 0x10000 );
      break;
    case INPUT_SECTION_INDEX:
      TxPut16( ctx->buf + FirstSymbol( ctx, symtab, rela ) + 14, 99 );
      break;
    default:
      break;
  }

  ctx->ok = loadable_sha256( ctx->buf, ctx->size, ctx->digest );
}

/* clang-format off */

static const NopinionReqReportSarifLoadable_Entry
NopinionReqReportSarifLoadable_Entries[] = {
  { 0, 0, 0, 0, NopinionReqReportSarifLoadable_Post_Result_Absent },
  { 0, 0, 0, 0, NopinionReqReportSarifLoadable_Post_Result_Digest },
  { 1, 0, 0, 0, NopinionReqReportSarifLoadable_Post_Result_NA },
  { 1, 0, 0, 0, NopinionReqReportSarifLoadable_Post_Result_NA }
};

static const uint8_t
NopinionReqReportSarifLoadable_Map[] = {
  1, 0, 1, 1, 1, 3, 3, 2, 2, 2, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 3, 3, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0,
  0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0,
  0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 2, 2, 2,
  1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
  0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0,
  0, 0, 0, 0, 0, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0,
  0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0,
  0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
  1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
  0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1
};

/* clang-format on */

static size_t NopinionReqReportSarifLoadable_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  NopinionReqReportSarifLoadable_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope(
      NopinionReqReportSarifLoadable_PreDesc,
      buf,
      n,
      ctx->Map.pcs
    );
  }

  return 0;
}

static T_fixture NopinionReqReportSarifLoadable_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = NopinionReqReportSarifLoadable_Scope,
  .initial_context = &NopinionReqReportSarifLoadable_Instance
};

static inline NopinionReqReportSarifLoadable_Entry
NopinionReqReportSarifLoadable_PopEntry(
  NopinionReqReportSarifLoadable_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return NopinionReqReportSarifLoadable_Entries
    [ NopinionReqReportSarifLoadable_Map[ index ] ];
}

static void NopinionReqReportSarifLoadable_TestVariant(
  NopinionReqReportSarifLoadable_Context *ctx
)
{
  NopinionReqReportSarifLoadable_Pre_Sections_Prepare(
    ctx,
    ctx->Map.pcs[ 0 ]
  );
  NopinionReqReportSarifLoadable_Pre_Relocations_Prepare(
    ctx,
    ctx->Map.pcs[ 1 ]
  );
  NopinionReqReportSarifLoadable_Pre_Input_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  NopinionReqReportSarifLoadable_Action( ctx );
  NopinionReqReportSarifLoadable_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_NopinionReqReportSarifLoadable( void )
 */
T_TEST_CASE_FIXTURE(
  NopinionReqReportSarifLoadable,
  &NopinionReqReportSarifLoadable_Fixture
)
{
  NopinionReqReportSarifLoadable_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;

  for (
    ctx->Map.pcs[ 0 ] = NopinionReqReportSarifLoadable_Pre_Sections_None;
    ctx->Map.pcs[ 0 ] < NopinionReqReportSarifLoadable_Pre_Sections_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = NopinionReqReportSarifLoadable_Pre_Relocations_None;
      ctx->Map.pcs[ 1 ] < NopinionReqReportSarifLoadable_Pre_Relocations_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = NopinionReqReportSarifLoadable_Pre_Input_Valid;
        ctx->Map.pcs[ 2 ] < NopinionReqReportSarifLoadable_Pre_Input_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        ctx->Map.entry = NopinionReqReportSarifLoadable_PopEntry( ctx );

        if ( ctx->Map.entry.Skip ) {
          continue;
        }

        NopinionReqReportSarifLoadable_Prepare( ctx );
        NopinionReqReportSarifLoadable_TestVariant( ctx );
      }
    }
  }
}

/** @} */
