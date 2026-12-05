#ifndef DMLIBC_CTYPE_H
#define DMLIBC_CTYPE_H

/**
 * <ctype.h> of dmlibc (dmlibc_ctype): the "C" locale, ASCII only.
 *
 * Every function takes an int that is an unsigned char value or EOF, like in a hosted libc; a character outside
 * 0..127 is in none of the classes and converts to itself. They are real functions: the macros of newlib's <ctype.h>
 * read a table (_ctype_) that a module does not have, so this header replaces that one and does not include it.
 */

#include "dmod.h"
#include "dmlibc_ctype_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

dmod_dmlibc_ctype_global_api(1.0, int, isalnum,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isalpha,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isblank,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, iscntrl,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isdigit,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isgraph,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, islower,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isprint,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, ispunct,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isspace,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isupper,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isxdigit, ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, tolower,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, toupper,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, isascii,  ( int c ));
dmod_dmlibc_ctype_global_api(1.0, int, toascii,  ( int c ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_CTYPE_H */
