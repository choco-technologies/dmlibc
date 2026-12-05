#ifndef DMLIBC_STRING_H
#define DMLIBC_STRING_H

/**
 * <string.h> of dmlibc.
 *
 *   dmlibc_string_mem     memchr, memrchr
 *   dmlibc_string         strnlen, strcoll, stpcpy, strlcpy, strlcat, strdup, strndup
 *   dmlibc_string_search  strstr, strspn, strcspn, strpbrk, strtok, strsep, strcasecmp, ...
 *
 * memcpy, memmove, memset, memcmp, strlen, strcmp, strncmp, strcpy, strncpy, strcat, strncat,
 * strchr and strrchr are not here: they are dmod's (its string.c is linked into every module).
 *
 * Differences from a hosted libc worth knowing:
 *  - strdup() is Dmod_StrDup(): the copy is attributed to the calling module, free() it.
 *  - strtok() keeps its position in one place for the whole system, not per process:
 *    use strtok_r() unless you are the only user. strsep() and strtok_r() are safe.
 *  - The case-insensitive functions (strcasecmp, strncasecmp) are those of <strings.h>,
 *    declared here as well; the "C" locale only, so strcoll() is strcmp().
 *  - strerror() and strerror_r() (the XSI one) come with dmlibc_errno. Not yet here: strsignal, strxfrm, memccpy.
 */

#include "dmod.h"
#include <stddef.h>
#include <stdint.h>

#include "dmlibc_string_mem_defs.h"
#include "dmlibc_string_defs.h"
#include "dmlibc_string_search_defs.h"
#include "dmlibc_errno_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------------------
 *  dmod's own: every module links string.c of dmod, so these are plain functions and not
 *  imports of a group
 * ------------------------------------------------------------------------- */

void* memcpy ( void* destination, const void* source, size_t count );
void* memmove ( void* destination, const void* source, size_t count );
void* memset ( void* destination, int value, size_t count );
int memcmp ( const void* a, const void* b, size_t count );
size_t strlen ( const char* text );
int strcmp ( const char* a, const char* b );
int strncmp ( const char* a, const char* b, size_t count );
char* strcpy ( char* destination, const char* source );
char* strncpy ( char* destination, const char* source, size_t count );
char* strcat ( char* destination, const char* source );
char* strncat ( char* destination, const char* source, size_t count );
char* strchr ( const char* text, int c );
char* strrchr ( const char* text, int c );

/* ---------------------------------------------------------------------------
 *  dmlibc_string_mem
 * ------------------------------------------------------------------------- */

dmod_dmlibc_string_mem_global_api(1.0, void*, memchr,  ( const void* memory, int value, size_t count ));
dmod_dmlibc_string_mem_global_api(1.0, void*, memrchr, ( const void* memory, int value, size_t count ));

/* ---------------------------------------------------------------------------
 *  dmlibc_string
 * ------------------------------------------------------------------------- */

dmod_dmlibc_string_global_api(1.0, size_t, strnlen,  ( const char* text, size_t limit ));
dmod_dmlibc_string_global_api(1.0, int,    strcoll,  ( const char* a, const char* b ));
dmod_dmlibc_string_global_api(1.0, char*,  stpcpy,   ( char* destination, const char* source ));
dmod_dmlibc_string_global_api(1.0, size_t, strlcpy,  ( char* destination, const char* source, size_t size ));
dmod_dmlibc_errno_global_api(1.0, char*, strerror,   ( int number ));
dmod_dmlibc_errno_global_api(1.0, int,   strerror_r, ( int number, char* buffer, size_t size ));
dmod_dmlibc_string_global_api(1.0, size_t, strlcat,  ( char* destination, const char* source, size_t size ));
/* The copy belongs to the module that asked for it (see <stdlib.h>): the allocator is the last argument, an opaque const void*. */
dmod_dmlibc_string_global_api(1.0, char*,  _strdup,  ( const char* text, const void* allocator ));
dmod_dmlibc_string_global_api(1.0, char*,  _strndup, ( const char* text, size_t limit, const void* allocator ));

#define strdup(Text)                        _strdup(Text, DMOD_CURRENT_ALLOCATOR)
#define strndup(Text, Limit)                _strndup(Text, Limit, DMOD_CURRENT_ALLOCATOR)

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
