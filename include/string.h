#ifndef DMLIBC_STRING_H
#define DMLIBC_STRING_H

/**
 * <string.h> of dmlibc.
 *
 *   dmlibc_string_mem     memcpy, memmove, memset, memcmp, memchr, memrchr
 *   dmlibc_string         strlen, strcmp, strcpy, strcat, strchr, strdup, ... (the everyday ones)
 *   dmlibc_string_search  strstr, strspn, strcspn, strpbrk, strtok, strsep, strcasecmp, ...
 *
 * Differences from a hosted libc worth knowing:
 *  - strdup() is Dmod_StrDup(): the copy is attributed to the calling module, free() it.
 *  - strtok() keeps its position in one place for the whole system, not per process:
 *    use strtok_r() unless you are the only user. strsep() and strtok_r() are safe.
 *  - The case-insensitive functions (strcasecmp, strncasecmp) are those of <strings.h>,
 *    declared here as well; the "C" locale only, so strcoll() is strcmp().
 *  - Not yet here: strerror()/strsignal() (they wait for errno), strxfrm, memccpy.
 */

#include "dmod.h"
#include <stddef.h>
#include <stdint.h>

#include "dmlibc_string_mem_defs.h"
#include "dmlibc_string_defs.h"
#include "dmlibc_string_search_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------------------
 *  dmlibc_string_mem
 * ------------------------------------------------------------------------- */

dmod_dmlibc_string_mem_global_api(1.0, void*, memcpy,  ( void* destination, const void* source, size_t count ));
dmod_dmlibc_string_mem_global_api(1.0, void*, memmove, ( void* destination, const void* source, size_t count ));
dmod_dmlibc_string_mem_global_api(1.0, void*, memset,  ( void* destination, int value, size_t count ));
dmod_dmlibc_string_mem_global_api(1.0, int,   memcmp,  ( const void* a, const void* b, size_t count ));
dmod_dmlibc_string_mem_global_api(1.0, void*, memchr,  ( const void* memory, int value, size_t count ));
dmod_dmlibc_string_mem_global_api(1.0, void*, memrchr, ( const void* memory, int value, size_t count ));

/* ---------------------------------------------------------------------------
 *  dmlibc_string
 * ------------------------------------------------------------------------- */

dmod_dmlibc_string_global_api(1.0, size_t, strlen,   ( const char* text ));
dmod_dmlibc_string_global_api(1.0, size_t, strnlen,  ( const char* text, size_t limit ));
dmod_dmlibc_string_global_api(1.0, int,    strcmp,   ( const char* a, const char* b ));
dmod_dmlibc_string_global_api(1.0, int,    strncmp,  ( const char* a, const char* b, size_t count ));
dmod_dmlibc_string_global_api(1.0, int,    strcoll,  ( const char* a, const char* b ));
dmod_dmlibc_string_global_api(1.0, char*,  strcpy,   ( char* destination, const char* source ));
dmod_dmlibc_string_global_api(1.0, char*,  strncpy,  ( char* destination, const char* source, size_t count ));
dmod_dmlibc_string_global_api(1.0, char*,  stpcpy,   ( char* destination, const char* source ));
dmod_dmlibc_string_global_api(1.0, size_t, strlcpy,  ( char* destination, const char* source, size_t size ));
dmod_dmlibc_string_global_api(1.0, char*,  strcat,   ( char* destination, const char* source ));
dmod_dmlibc_string_global_api(1.0, char*,  strncat,  ( char* destination, const char* source, size_t count ));
dmod_dmlibc_string_global_api(1.0, size_t, strlcat,  ( char* destination, const char* source, size_t size ));
dmod_dmlibc_string_global_api(1.0, char*,  strchr,   ( const char* text, int c ));
dmod_dmlibc_string_global_api(1.0, char*,  strrchr,  ( const char* text, int c ));
dmod_dmlibc_string_global_api(1.0, char*,  strdup,   ( const char* text ));
dmod_dmlibc_string_global_api(1.0, char*,  strndup,  ( const char* text, size_t limit ));
dmod_dmlibc_string_global_api(1.0, char*,  strndup_ex,( const char* text, size_t limit, const char* allocator ));

/* The copy belongs to the module that asked for it (see <stdlib.h>): macros, as Dmod_StrDup() is one. */
#define strdup(Text)                        Dmod_StrDup(Text)
#define strndup(Text, Limit)                strndup_ex(Text, Limit, DMOD_CURRENT_ALLOCATOR)

/* ---------------------------------------------------------------------------
 *  dmlibc_string_search
 * ------------------------------------------------------------------------- */

dmod_dmlibc_string_search_global_api(1.0, char*,  strstr,       ( const char* text, const char* needle ));
dmod_dmlibc_string_search_global_api(1.0, char*,  strcasestr,   ( const char* text, const char* needle ));
dmod_dmlibc_string_search_global_api(1.0, size_t, strspn,       ( const char* text, const char* accept ));
dmod_dmlibc_string_search_global_api(1.0, size_t, strcspn,      ( const char* text, const char* reject ));
dmod_dmlibc_string_search_global_api(1.0, char*,  strpbrk,      ( const char* text, const char* accept ));
dmod_dmlibc_string_search_global_api(1.0, char*,  strtok_r,     ( char* text, const char* delimiters, char** save ));
dmod_dmlibc_string_search_global_api(1.0, char*,  strtok,       ( char* text, const char* delimiters ));
dmod_dmlibc_string_search_global_api(1.0, char*,  strsep,       ( char** text, const char* delimiters ));
dmod_dmlibc_string_search_global_api(1.0, int,    strcasecmp,   ( const char* a, const char* b ));
dmod_dmlibc_string_search_global_api(1.0, int,    strncasecmp,  ( const char* a, const char* b, size_t count ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_STRING_H */
