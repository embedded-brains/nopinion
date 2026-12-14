/* SPDX-License-Identifier: BSD-2-Clause */

/* Copyright (C) 2026 embedded brains GmbH & Co. KG */

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "nopinion.h"

#define ET_REL 1

#define EM_SPARC 2

#define EM_SPARC32PLUS 18

#define SHT_PROGBITS 1

#define SHT_SYMTAB 2

#define SHT_RELA 4

#define SHT_REL 9

#define SHT_NOBITS 8

#define SHF_ALLOC 0x2

#define SHF_EXECINSTR 0x4

#define STT_NOTYPE 0

#define STT_FUNC 2

#define STT_SECTION 3

#define SHN_UNDEF 0

#define SHN_LORESERVE 0xff00

#define STB_LOCAL 0

#define STB_GLOBAL 1

#define STB_WEAK 2

#define R_SPARC_WDISP30 7

/* The instructions of a target which a path may reach after the CALL */
#define FAR_WINDOW ( PATH_LENGTH - 1 )

static int compare_symbols( const void *a, const void *b )
{
  const symbol *sa = a;
  const symbol *sb = b;

  if ( sa->value != sb->value ) {
    return sa->value < sb->value ? -1 : 1;
  }

  return strcmp( sa->name, sb->name );
}

/*
 * A definition of a global or weak symbol by a member of an archive.  The
 * code is NULL, if a CALL to the symbol has an unknown target.
 */
typedef struct {
  const char    *name;
  size_t         name_length;
  uint32_t       hash;
  const uint8_t *code;
  uint32_t       size;
  uint32_t       value;
} definition;

/*
 * The open addressing hash table of the definitions of an archive.  The
 * first definition of a name in the order of the members stays in the
 * table.  The capacity is zero or a power of two.  After an allocation
 * failure, the table takes no further definition.
 */
typedef struct {
  definition *slots;
  size_t      capacity;
  size_t      count;
  bool        exhausted;
} definition_table;

typedef struct {
  const uint8_t          *data;
  size_t                  size;
  size_t                  offset;
  const char             *file;
  const char             *member;
  size_t                  member_length;
  const uint8_t          *file_data;
  size_t                  file_size;
  const definition_table *definitions;
} elf_input;

/* The symbol table of an ELF file and its string table */
typedef struct {
  const uint8_t *symbols;
  uint32_t       count;
  const char    *strings;
  uint32_t       strings_size;
} symbol_table;

static const uint8_t *section_header( const elf_input *in, uint32_t index )
{
  uint32_t shoff = get_be32( in->data + 32 );
  uint16_t shentsize = get_be16( in->data + 46 );

  return in->data + shoff + (size_t) index * shentsize;
}

static bool in_bounds( const elf_input *in, uint32_t offset, uint32_t size )
{
  return offset <= in->size && size <= in->size - offset;
}

/*
 * Reads the symbol table of the section header index and returns true, if
 * the table and its string table are inside the file.
 */
static bool read_symbol_table(
  const elf_input *in,
  uint16_t         shnum,
  uint32_t         index,
  symbol_table    *table
)
{
  const uint8_t *sh;
  const uint8_t *strsh;
  uint32_t       off;
  uint32_t       size;
  uint32_t       stroff;
  uint32_t       strsize;

  if ( index >= shnum ) {
    return false;
  }

  sh = section_header( in, index );

  if ( get_be32( sh + 4 ) != SHT_SYMTAB || get_be32( sh + 24 ) >= shnum ) {
    return false;
  }

  off = get_be32( sh + 16 );
  size = get_be32( sh + 20 );
  strsh = section_header( in, get_be32( sh + 24 ) );
  stroff = get_be32( strsh + 16 );
  strsize = get_be32( strsh + 20 );

  if ( !in_bounds( in, off, size ) || !in_bounds( in, stroff, strsize ) ) {
    return false;
  }

  table->symbols = in->data + off;
  table->count = size / 16;
  table->strings = (const char *) in->data + stroff;
  table->strings_size = strsize;
  return true;
}

/* Returns the index of the first symbol table, or the section count */
static uint32_t find_symbol_table( const elf_input *in, uint16_t shnum )
{
  uint32_t s;

  for ( s = 0; s < shnum; ++s ) {
    if ( get_be32( section_header( in, s ) + 4 ) == SHT_SYMTAB ) {
      break;
    }
  }

  return s;
}

static void collect_symbols(
  const elf_input *in,
  uint16_t         shnum,
  uint32_t         text_index,
  section_context *ctx
)
{
  symbol_table table;
  uint32_t     k;

  ctx->symbols = NULL;
  ctx->symbol_count = 0;

  if ( !read_symbol_table(
         in,
         shnum,
         find_symbol_table( in, shnum ),
         &table
       ) ) {
    return;
  }

  ctx->symbols = malloc( sizeof( *ctx->symbols ) * ( table.count + 1 ) );

  if ( ctx->symbols == NULL ) {
    return;
  }

  for ( k = 0; k < table.count; ++k ) {
    const uint8_t *sym = table.symbols + 16 * k;
    uint32_t       name = get_be32( sym );
    uint8_t        type = sym[ 12 ] & 0xf;
    uint16_t       shndx = get_be16( sym + 14 );

    if (
      shndx != text_index || name == 0 || name >= table.strings_size ||
      ( type != STT_FUNC && type != STT_NOTYPE )
    ) {
      continue;
    }

    ctx->symbols[ ctx->symbol_count ].value = get_be32( sym + 4 );
    ctx->symbols[ ctx->symbol_count ].name = table.strings + name;
    ++ctx->symbol_count;
  }

  qsort(
    ctx->symbols,
    ctx->symbol_count,
    sizeof( *ctx->symbols ),
    compare_symbols
  );
}

/*
 * Returns true, if the section of the index is a code section inside the
 * file, and returns its content and size.
 */
static bool code_section(
  const elf_input *in,
  uint16_t         shnum,
  uint32_t         index,
  const uint8_t  **code,
  uint32_t        *size
)
{
  const uint8_t *sh;

  if ( index >= shnum ) {
    return false;
  }

  sh = section_header( in, index );

  if (
    get_be32( sh + 4 ) != SHT_PROGBITS ||
    ( get_be32( sh + 8 ) & SHF_EXECINSTR ) == 0 ||
    !in_bounds( in, get_be32( sh + 16 ), get_be32( sh + 20 ) )
  ) {
    return false;
  }

  *code = in->data + get_be32( sh + 16 );
  *size = get_be32( sh + 20 );
  return true;
}

/* The 32-bit FNV-1a hash of the name */
static uint32_t hash_name( const char *name, size_t n )
{
  uint32_t h = 2166136261U;
  size_t   i;

  for ( i = 0; i < n; ++i ) {
    h = ( h ^ (uint8_t) name[ i ] ) * 16777619U;
  }

  return h;
}

/* Returns the slot of the name, or the empty slot which ends its probe */
static definition *find_slot(
  definition *slots,
  size_t      capacity,
  const char *name,
  size_t      n,
  uint32_t    hash
)
{
  size_t i = hash & ( capacity - 1 );

  while (
    slots[ i ].name != NULL &&
    ( slots[ i ].name_length != n || memcmp( slots[ i ].name, name, n ) != 0 )
  ) {
    i = ( i + 1 ) & ( capacity - 1 );
  }

  return &slots[ i ];
}

/* Returns false, if no memory is available */
static bool grow_definitions( definition_table *table )
{
  size_t      capacity = table->capacity == 0 ? 256 : 2 * table->capacity;
  definition *slots = calloc( capacity, sizeof( *slots ) );
  size_t      i;

  if ( slots == NULL ) {
    return false;
  }

  for ( i = 0; i < table->capacity; ++i ) {
    const definition *d = &table->slots[ i ];

    if ( d->name != NULL ) {
      *find_slot( slots, capacity, d->name, d->name_length, d->hash ) = *d;
    }
  }

  free( table->slots );
  table->slots = slots;
  table->capacity = capacity;
  return true;
}

static const definition *find_definition(
  const definition_table *table,
  const char             *name,
  size_t                  n
)
{
  const definition *d;

  if ( table == NULL || table->capacity == 0 ) {
    return NULL;
  }

  d = find_slot(
    table->slots,
    table->capacity,
    name,
    n,
    hash_name( name, n )
  );
  return d->name != NULL ? d : NULL;
}

/* Returns the length of the symbol name, or zero for an invalid name */
static size_t symbol_name(
  const symbol_table *table,
  const uint8_t      *sym,
  const char        **name
)
{
  uint32_t offset = get_be32( sym );

  if ( offset >= table->strings_size ) {
    return 0;
  }

  *name = table->strings + offset;
  return strnlen( *name, table->strings_size - offset );
}

static uint16_t elf_section_count( const elf_input *in );

/* Adds the global and weak definitions of the ELF file to the table */
static void collect_definitions( const elf_input *in, void *arg )
{
  definition_table *table = arg;
  uint16_t          shnum = elf_section_count( in );
  symbol_table      symtab;
  uint32_t          k;

  if (
    table->exhausted ||
    !read_symbol_table( in, shnum, find_symbol_table( in, shnum ), &symtab )
  ) {
    return;
  }

  for ( k = 0; k < symtab.count; ++k ) {
    const uint8_t *sym = symtab.symbols + 16 * k;
    uint8_t        bind = sym[ 12 ] >> 4;
    uint16_t       shndx = get_be16( sym + 14 );
    const char    *name;
    size_t         n = symbol_name( &symtab, sym, &name );
    uint32_t       hash;
    definition    *d;

    if (
      ( bind != STB_GLOBAL && bind != STB_WEAK ) || shndx == SHN_UNDEF ||
      shndx >= SHN_LORESERVE || n == 0
    ) {
      continue;
    }

    if (
      2 * ( table->count + 1 ) > table->capacity && !grow_definitions( table )
    ) {
      table->exhausted = true;
      return;
    }

    hash = hash_name( name, n );
    d = find_slot( table->slots, table->capacity, name, n, hash );

    if ( d->name != NULL ) {
      continue;
    }

    d->name = name;
    d->name_length = n;
    d->hash = hash;
    d->code = NULL;
    d->value = get_be32( sym + 4 );
    ++table->count;

    if ( bind == STB_GLOBAL ) {
      (void) code_section( in, shnum, shndx, &d->code, &d->size );
    }
  }
}

/*
 * Appends the instructions at the offset of the code to the far
 * instructions and returns the index of the first one.  Returns UNKNOWN, if
 * the offset is outside the code or no memory is available.
 */
static long add_far_target(
  section_context *ctx,
  size_t           far_capacity,
  const uint8_t   *code,
  uint32_t         size,
  uint32_t         offset
)
{
  long first = ctx->far_count;
  long n;
  long k;

  if ( offset % 4 != 0 || offset >= size ) {
    return UNKNOWN;
  }

  n = (long) ( ( size - offset ) / 4 );

  if ( n > FAR_WINDOW ) {
    n = FAR_WINDOW;
  }

  /*
   * The capacity covers a window for each instruction of the section, since
   * mark_relocations() resolves only the first relocation of an instruction.
   * The allocation fails, if the size in bytes exceeds SIZE_MAX.
   */
  if ( ctx->far == NULL ) {
    ctx->far = calloc( far_capacity, sizeof( *ctx->far ) );

    if ( ctx->far == NULL ) {
      return UNKNOWN;
    }
  }

  for ( k = 0; k < n; ++k ) {
    far_insn *f = &ctx->far[ first + k ];

    f->word = get_be32( code + offset + 4 * k );
    f->offset = offset + (uint32_t) ( 4 * k );
    f->next = k + 1 < n ? ctx->count + first + k + 1 : UNKNOWN;
  }

  ctx->far_count = first + n;
  return ctx->count + first;
}

/*
 * Returns the index of the target of a CALL with the relocation against the
 * symbol plus the addend, or UNKNOWN.  A local symbol and a global symbol
 * defined by the file resolve in the file.  An undefined symbol resolves
 * through the definitions of the archive.
 */
static long resolve_call(
  const elf_input *in,
  uint16_t         shnum,
  uint32_t         text_index,
  section_context *ctx,
  size_t           far_capacity,
  uint32_t         symtab_index,
  uint32_t         sym_index,
  uint32_t         addend
)
{
  symbol_table   symtab;
  const uint8_t *sym;
  uint8_t        bind;
  uint16_t       shndx;
  const uint8_t *code;
  uint32_t       size;
  uint32_t       offset;

  if (
    !read_symbol_table( in, shnum, symtab_index, &symtab ) ||
    sym_index >= symtab.count
  ) {
    return UNKNOWN;
  }

  sym = symtab.symbols + 16 * sym_index;
  bind = sym[ 12 ] >> 4;
  shndx = get_be16( sym + 14 );

  if ( shndx == SHN_UNDEF ) {
    const char       *name;
    size_t            n = symbol_name( &symtab, sym, &name );
    const definition *d;

    if ( n == 0 ) {
      return UNKNOWN;
    }

    d = find_definition( in->definitions, name, n );

    if ( d == NULL || d->code == NULL ) {
      return UNKNOWN;
    }

    return add_far_target(
      ctx,
      far_capacity,
      d->code,
      d->size,
      d->value + addend
    );
  }

  if (
    ( bind != STB_LOCAL && bind != STB_GLOBAL ) ||
    !code_section( in, shnum, shndx, &code, &size )
  ) {
    return UNKNOWN;
  }

  offset = get_be32( sym + 4 ) + addend;

  if ( shndx != text_index ) {
    return add_far_target( ctx, far_capacity, code, size, offset );
  }

  if ( offset % 4 != 0 || offset / 4 >= (uint32_t) ctx->count ) {
    return UNKNOWN;
  }

  return (long) ( offset / 4 );
}

static void mark_relocations(
  const elf_input *in,
  uint16_t         shnum,
  uint32_t         text_index,
  section_context *ctx
)
{
  /* A CALL with exactly one relocation has a window at its target */
  size_t   far_capacity = FAR_WINDOW * (size_t) ctx->count;
  uint32_t s;

  for ( s = 0; s < shnum; ++s ) {
    const uint8_t *sh = section_header( in, s );
    uint32_t       type = get_be32( sh + 4 );
    bool           rela = type == SHT_RELA;
    uint32_t       off;
    uint32_t       size;
    uint32_t       entsize;
    uint32_t       k;

    if ( ( !rela && type != SHT_REL ) || get_be32( sh + 28 ) != text_index ) {
      continue;
    }

    off = get_be32( sh + 16 );
    size = get_be32( sh + 20 );
    entsize = rela ? 12 : 8;

    if ( !in_bounds( in, off, size ) ) {
      continue;
    }

    for ( k = 0; k + entsize <= size; k += entsize ) {
      const uint8_t *r = in->data + off + k;
      long           i = (long) ( get_be32( r ) / 4 );
      uint32_t       info = get_be32( r + 4 );

      if ( i >= ctx->count ) {
        continue;
      }

      if ( ( ctx->info[ i ].flags & F_RELOC ) != 0 ) {
        /* A second relocation makes the target ambiguous */
        ctx->target[ i ] = UNKNOWN;
        continue;
      }

      ctx->info[ i ].flags |= F_RELOC;

      /* An SHT_REL section of SPARC holds no CALL relocation */
      if ( rela && ctx->relocatable && ( info & 0xff ) == R_SPARC_WDISP30 ) {
        ctx->target[ i ] = resolve_call(
          in,
          shnum,
          text_index,
          ctx,
          far_capacity,
          get_be32( sh + 24 ),
          info >> 8,
          get_be32( r + 8 )
        );
      }
    }
  }
}

static const char *header_error( const elf_input *in )
{
  const uint8_t *d = in->data;
  uint16_t       machine;
  uint16_t       shnum;
  uint16_t       shentsize;

  if ( in->size < 52 || memcmp( d, "\177ELF", 4 ) != 0 ) {
    return "not an ELF file";
  }

  if ( d[ 4 ] != 1 || d[ 5 ] != 2 ) {
    return "not an ELF32 big-endian file";
  }

  machine = get_be16( d + 18 );

  if ( machine != EM_SPARC && machine != EM_SPARC32PLUS ) {
    return "not a SPARC ELF file";
  }

  shentsize = get_be16( d + 46 );
  shnum = get_be16( d + 48 );

  if (
    shnum != 0 &&
    ( shentsize < 40 ||
      !in_bounds( in, get_be32( d + 32 ), (uint32_t) shnum * shentsize ) ||
      get_be16( d + 50 ) >= shnum )
  ) {
    return "bad section headers";
  }

  return NULL;
}

/* Returns the section count of a valid ELF file, otherwise zero */
static uint16_t elf_section_count( const elf_input *in )
{
  return header_error( in ) == NULL ? get_be16( in->data + 48 ) : 0;
}

/* Appends the number as an unsigned big-endian integer of 32 bits */
static void put_be32( sha256_context *sha, uint32_t value )
{
  uint8_t b[ 4 ];

  b[ 0 ] = (uint8_t) ( value >> 24 );
  b[ 1 ] = (uint8_t) ( value >> 16 );
  b[ 2 ] = (uint8_t) ( value >> 8 );
  b[ 3 ] = (uint8_t) value;
  sha256_update( sha, b, sizeof( b ) );
}

/*
 * Appends the length and the characters of the string at the offset inside
 * the string table.  The end of the string table ends an unterminated
 * string.
 */
static void put_string(
  sha256_context *sha,
  const char     *strings,
  uint32_t        strings_size,
  uint32_t        offset
)
{
  size_t n = strnlen( strings + offset, strings_size - offset );

  put_be32( sha, (uint32_t) n );
  sha256_update( sha, (const uint8_t *) strings + offset, n );
}

/*
 * The section names of an ELF file for the loadable message digest.  Each
 * section name starts inside the section name string table.
 */
typedef struct {
  const elf_input *in;
  uint16_t         shnum;
  const char      *names;
  uint32_t         names_size;
} loadable_file;

static void put_section_name(
  sha256_context      *sha,
  const loadable_file *lf,
  uint32_t             index
)
{
  put_string(
    sha,
    lf->names,
    lf->names_size,
    get_be32( section_header( lf->in, index ) )
  );
}

/* Appends the relocations of the relocation section header */
static bool put_relocations(
  sha256_context      *sha,
  const loadable_file *lf,
  const uint8_t       *rsh
)
{
  uint32_t     type = get_be32( rsh + 4 );
  uint32_t     entry = type == SHT_RELA ? 12 : 8;
  uint32_t     off = get_be32( rsh + 16 );
  uint32_t     size = get_be32( rsh + 20 );
  symbol_table table;
  uint32_t     i;

  if (
    !in_bounds( lf->in, off, size ) ||
    !read_symbol_table( lf->in, lf->shnum, get_be32( rsh + 24 ), &table )
  ) {
    return false;
  }

  for ( i = 0; i + entry <= size; i += entry ) {
    const uint8_t *r = lf->in->data + off + i;
    uint32_t       info = get_be32( r + 4 );
    uint32_t       index = info >> 8;
    const uint8_t *sym;

    if ( index >= table.count ) {
      return false;
    }

    sym = table.symbols + 16 * (size_t) index;
    put_be32( sha, type );
    put_be32( sha, get_be32( r ) );
    put_be32( sha, info & 0xff );
    put_be32( sha, type == SHT_RELA ? get_be32( r + 8 ) : 0 );
    sha256_update( sha, sym + 12, 1 );

    if ( ( sym[ 12 ] & 0xf ) == STT_SECTION ) {
      uint16_t shndx = get_be16( sym + 14 );

      if ( shndx >= lf->shnum ) {
        return false;
      }

      put_section_name( sha, lf, shndx );
    } else {
      uint32_t name = get_be32( sym );

      if ( name >= table.strings_size ) {
        return false;
      }

      put_string( sha, table.strings, table.strings_size, name );
    }
  }

  return true;
}

/* Appends an allocated section and the relocations of it */
static bool put_section(
  sha256_context      *sha,
  const loadable_file *lf,
  uint32_t             index
)
{
  const uint8_t *sh = section_header( lf->in, index );
  uint32_t       type = get_be32( sh + 4 );
  uint32_t       off = get_be32( sh + 16 );
  uint32_t       size = get_be32( sh + 20 );
  uint32_t       r;

  put_section_name( sha, lf, index );
  put_be32( sha, type );
  put_be32( sha, get_be32( sh + 8 ) );
  put_be32( sha, get_be32( sh + 32 ) );
  put_be32( sha, size );

  if ( type != SHT_NOBITS ) {
    if ( !in_bounds( lf->in, off, size ) ) {
      return false;
    }

    sha256_update( sha, lf->in->data + off, size );
  }

  for ( r = 0; r < lf->shnum; ++r ) {
    const uint8_t *rsh = section_header( lf->in, r );
    uint32_t       rtype = get_be32( rsh + 4 );

    if (
      ( rtype == SHT_REL || rtype == SHT_RELA ) &&
      get_be32( rsh + 28 ) == index && !put_relocations( sha, lf, rsh )
    ) {
      return false;
    }
  }

  return true;
}

bool loadable_sha256( const uint8_t *data, size_t size, uint8_t *digest )
{
  elf_input      in;
  loadable_file  lf;
  sha256_context sha;
  uint32_t       s;

  memset( &in, 0, sizeof( in ) );
  in.data = data;
  in.size = size;

  if ( header_error( &in ) != NULL ) {
    return false;
  }

  lf.in = &in;
  lf.shnum = get_be16( data + 48 );
  lf.names = NULL;
  lf.names_size = 0;
  sha256_init( &sha );
  sha256_update( &sha, data + 4, 2 );
  sha256_update( &sha, data + 18, 2 );
  sha256_update( &sha, data + 36, 4 );

  if ( lf.shnum > 0 ) {
    const uint8_t *strsh = section_header( &in, get_be16( data + 50 ) );
    uint32_t       stroff = get_be32( strsh + 16 );

    lf.names_size = get_be32( strsh + 20 );

    if ( !in_bounds( &in, stroff, lf.names_size ) ) {
      return false;
    }

    lf.names = (const char *) data + stroff;
  }

  for ( s = 0; s < lf.shnum; ++s ) {
    if ( get_be32( section_header( &in, s ) ) >= lf.names_size ) {
      return false;
    }
  }

  for ( s = 0; s < lf.shnum; ++s ) {
    if (
      ( get_be32( section_header( &in, s ) + 8 ) & SHF_ALLOC ) != 0 &&
      !put_section( &sha, &lf, s )
    ) {
      return false;
    }
  }

  sha256_final( &sha, digest );
  return true;
}

static void check_elf( const elf_input *in, void *arg )
{
  const uint8_t *d = in->data;
  const char    *err = header_error( in );
  uint16_t       shnum;
  uint16_t       shstrndx;
  const uint8_t *strsh;
  uint32_t       stroff;
  uint32_t       strsize;
  uint32_t       s;
  long           i;

  (void) arg;

  if ( err != NULL ) {
    error( in->file, in->member, in->member_length, err );
    return;
  }

  shnum = get_be16( d + 48 );
  shstrndx = get_be16( d + 50 );

  if ( shnum == 0 ) {
    return;
  }

  strsh = section_header( in, shstrndx );
  stroff = get_be32( strsh + 16 );
  strsize = get_be32( strsh + 20 );

  if ( !in_bounds( in, stroff, strsize ) ) {
    error( in->file, in->member, in->member_length, "bad string table" );
    return;
  }

  for ( s = 0; s < shnum; ++s ) {
    const uint8_t  *sh = section_header( in, s );
    uint32_t        name = get_be32( sh );
    uint32_t        off = get_be32( sh + 16 );
    uint32_t        size = get_be32( sh + 20 );
    section_context ctx;

    if (
      get_be32( sh + 4 ) != SHT_PROGBITS ||
      ( get_be32( sh + 8 ) & SHF_EXECINSTR ) == 0 || size < 4
    ) {
      continue;
    }

    if ( !in_bounds( in, off, size ) || name >= strsize ) {
      error( in->file, in->member, in->member_length, "bad code section" );
      continue;
    }

    ctx.file = in->file;
    ctx.member = in->member;
    ctx.member_length = in->member_length;
    ctx.section = (const char *) d + stroff + name;
    ctx.address = get_be32( sh + 12 );
    ctx.file_offset = off;
    ctx.member_offset = in->offset;
    ctx.alignment = get_be32( sh + 32 );
    ctx.relocatable = get_be16( d + 16 ) == ET_REL;
    ctx.code = d + off;
    ctx.count = (long) ( size / 4 );
    ctx.info = calloc( (size_t) ctx.count, sizeof( *ctx.info ) );
    ctx.target = malloc( sizeof( *ctx.target ) * (size_t) ctx.count );

    if ( ctx.info == NULL || ctx.target == NULL ) {
      error( in->file, in->member, in->member_length, "out of memory" );
      free( ctx.info );
      free( ctx.target );
      return;
    }

    ctx.far = NULL;
    ctx.far_count = 0;
    ctx.file_data = in->file_data;
    ctx.file_size = in->file_size;
    ctx.member_size = in->size;

    for ( i = 0; i < ctx.count; ++i ) {
      ctx.target[ i ] = UNKNOWN;
    }

    mark_relocations( in, shnum, s, &ctx );
    collect_symbols( in, shnum, s, &ctx );
    check_section( &ctx );
    free( ctx.far );
    free( ctx.symbols );
    free( ctx.info );
    free( ctx.target );
  }
}

static size_t member_name_length( const char *name, size_t max )
{
  size_t n = 0;

  while ( n < max && name[ n ] != '/' && name[ n ] != '\n' ) {
    ++n;
  }

  return n;
}

typedef void ( *member_visitor )( const elf_input *in, void *arg );

/*
 * Visits each member of the archive which is no symbol table and no long
 * name table.  Reports the errors of the archive, if report is true.
 */
static void visit_members(
  const char    *file,
  const uint8_t *data,
  size_t         size,
  bool           report,
  member_visitor visit,
  void          *arg
)
{
  size_t      pos = 8;
  const char *long_names = NULL;
  size_t      long_names_size = 0;
  elf_input   in;

  in.file = file;
  in.file_data = data;
  in.file_size = size;
  in.definitions = arg;

  while ( pos + 60 <= size ) {
    const char   *hdr = (const char *) data + pos;
    char          size_text[ 11 ];
    unsigned long member_size;
    const char   *name = NULL;
    size_t        name_length = 0;

    memcpy( size_text, hdr + 48, 10 );
    size_text[ 10 ] = '\0';
    member_size = strtoul( size_text, NULL, 10 );
    pos += 60;

    if ( member_size > size - pos ) {
      if ( report ) {
        error( file, NULL, 0, "truncated archive" );
      }

      return;
    }

    if ( hdr[ 0 ] == '/' && hdr[ 1 ] == '/' ) {
      long_names = (const char *) data + pos;
      long_names_size = member_size;
    } else if ( hdr[ 0 ] == '/' && hdr[ 1 ] >= '0' && hdr[ 1 ] <= '9' ) {
      char          index_text[ 16 ];
      unsigned long index;

      memcpy( index_text, hdr + 1, 15 );
      index_text[ 15 ] = '\0';
      index = strtoul( index_text, NULL, 10 );

      if ( long_names == NULL || index >= long_names_size ) {
        if ( report ) {
          error( file, NULL, 0, "bad long member name" );
        }

        return;
      }

      name = long_names + index;
      name_length = member_name_length( name, long_names_size - index );
    } else if ( hdr[ 0 ] != '/' ) {
      name = hdr;
      name_length = member_name_length( name, 16 );
    }

    if ( name != NULL ) {
      in.data = data + pos;
      in.size = member_size;
      in.offset = pos;
      in.member = name;
      in.member_length = name_length;
      ( *visit )( &in, arg );
    }

    pos += member_size + ( member_size & 1 );
  }
}

static void check_archive( const char *file, const uint8_t *data, size_t size )
{
  definition_table table = { NULL, 0, 0, false };

  visit_members( file, data, size, false, collect_definitions, &table );
  visit_members( file, data, size, true, check_elf, &table );
  free( table.slots );
}

void check_buffer( const char *file, const uint8_t *data, size_t size )
{
  if ( size >= 8 && memcmp( data, "!<arch>\n", 8 ) == 0 ) {
    check_archive( file, data, size );
  } else if ( size >= 8 && memcmp( data, "!<thin>\n", 8 ) == 0 ) {
    error( file, NULL, 0, "thin archives are not supported" );
  } else {
    elf_input in = { data, size, 0, file, NULL, 0, data, size, NULL };
    check_elf( &in, NULL );
  }
}

void check_file( const char *file )
{
  int         fd;
  struct stat st;
  void       *map;

  fd = open( file, O_RDONLY );

  if ( fd < 0 ) {
    error( file, NULL, 0, strerror( errno ) );
    return;
  }

  if ( fstat( fd, &st ) != 0 ) {
    error( file, NULL, 0, strerror( errno ) );
    close( fd );
    return;
  }

  if ( st.st_size == 0 ) {
    error( file, NULL, 0, "empty file" );
    close( fd );
    return;
  }

  map = mmap( NULL, (size_t) st.st_size, PROT_READ, MAP_PRIVATE, fd, 0 );
  close( fd );

  if ( map == MAP_FAILED ) {
    error( file, NULL, 0, strerror( errno ) );
    return;
  }

  (void) madvise( map, (size_t) st.st_size, MADV_SEQUENTIAL );
  check_buffer( file, map, (size_t) st.st_size );
  munmap( map, (size_t) st.st_size );
}
