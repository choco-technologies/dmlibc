#ifndef DMLIBC_STDLIB_H
#define DMLIBC_STDLIB_H

/**
 * <stdlib.h> of dmlibc, on what the system has: the SAL heap (Dmod_Malloc & co), the
 * environment (Dmod_GetEnv & co) and Dmod_Exit().
 *
 *   dmlibc_stdlib        memory, environment, exit/atexit/abort, abs/div
 *   dmlibc_stdlib_conv   integer conversions: atoi, strtol, strtoull, ...
 *   dmlibc_stdlib_float  floating point conversions: atof, strtod, strtof, strtold
 *   dmlibc_stdlib_algo   rand/srand/arc4random, qsort, bsearch
 *
 * Differences from a hosted libc worth knowing:
 *  - There is no errno yet: the strto* functions clamp to the limits of the type on overflow
 *    and the allocation functions return NULL, without any error number.
 *  - atexit() handlers belong to the process that registered them (up to 32 in all) and run
 *    when that process calls exit(). abort() is exit(134).
 *  - Memory is the SAL's, tagged with the module that called malloc() (they are macros, see
 *    below), so what a module leaves is reclaimed with it. aligned_alloc() and posix_memalign() memory is freed with free().
 *  - rand() and arc4random() draw from the hardware generator when the board has one (the
 *    /dev/rng device of dmrng) and from the system's pseudo-random one (dmosi_rand32()) when not. srand() switches it to a repeatable xorshift32 sequence from that
 *    seed; this state is one for the whole system, not one per process. rand_r() is always
 *    the repeatable one.
 *  - strtod() and friends do not parse hexadecimal floats and are good to a few ulp, not
 *    correctly rounded. strtold() is as precise as double.
 *  - Not here: system(), mblen/wcstombs and the other wide/multibyte functions, qsort_r,
 *    drand48, putenv, realpath, mkstemp.
 */

#include "dmod.h"
#include <stddef.h>
#include <stdint.h>

#include "dmlibc_stdlib_defs.h"
#include "dmlibc_stdlib_conv_defs.h"
#include "dmlibc_stdlib_float_defs.h"
#include "dmlibc_stdlib_algo_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EXIT_SUCCESS    0
#define EXIT_FAILURE    1
#define RAND_MAX        0x7fffffff

typedef struct { int       quot; int       rem; } div_t;
typedef struct { long      quot; long      rem; } ldiv_t;
typedef struct { long long quot; long long rem; } lldiv_t;

/* ---------------------------------------------------------------------------
 *  dmlibc_stdlib: memory, environment, process, integer arithmetic
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdlib_global_api(1.0, void*, malloc,         ( size_t size ));
dmod_dmlibc_stdlib_global_api(1.0, void*, calloc,         ( size_t count, size_t size ));
dmod_dmlibc_stdlib_global_api(1.0, void*, realloc,        ( void* ptr, size_t size ));
dmod_dmlibc_stdlib_global_api(1.0, void,  free,           ( void* ptr ));
dmod_dmlibc_stdlib_global_api(1.0, void*, aligned_alloc,  ( size_t alignment, size_t size ));
dmod_dmlibc_stdlib_global_api(1.0, int,   posix_memalign, ( void** result, size_t alignment, size_t size ));
/* The same with the owner of the memory given: what the macros below call. */
dmod_dmlibc_stdlib_global_api(1.0, void*, calloc_ex,         ( size_t count, size_t size, const char* allocator ));
dmod_dmlibc_stdlib_global_api(1.0, void*, realloc_ex,        ( void* ptr, size_t size, const char* allocator ));
dmod_dmlibc_stdlib_global_api(1.0, void*, aligned_alloc_ex,  ( size_t alignment, size_t size, const char* allocator ));
dmod_dmlibc_stdlib_global_api(1.0, int,   posix_memalign_ex, ( void** result, size_t alignment, size_t size, const char* allocator ));

/*
 * Memory belongs to the module that allocated it (Dmod_FreeModule() takes back what a module
 * leaves), so the owner has to be the module of the *caller*, which only the caller's own
 * compilation knows: DMOD_CURRENT_ALLOCATOR. Hence macros, as Dmod_Malloc() itself is one.
 * (Take the address of a function with (malloc): the plain function tags with the running process.)
 */
#define malloc(Size)                        Dmod_Malloc(Size)
#define calloc(Count, Size)                 calloc_ex(Count, Size, DMOD_CURRENT_ALLOCATOR)
#define realloc(Ptr, Size)                  realloc_ex(Ptr, Size, DMOD_CURRENT_ALLOCATOR)
#define aligned_alloc(Alignment, Size)      aligned_alloc_ex(Alignment, Size, DMOD_CURRENT_ALLOCATOR)
#define posix_memalign(Result, Alignment, Size) posix_memalign_ex(Result, Alignment, Size, DMOD_CURRENT_ALLOCATOR)

dmod_dmlibc_stdlib_global_api(1.0, char*, getenv,         ( const char* name ));
dmod_dmlibc_stdlib_global_api(1.0, int,   setenv,         ( const char* name, const char* value, int overwrite ));
dmod_dmlibc_stdlib_global_api(1.0, int,   unsetenv,       ( const char* name ));

dmod_dmlibc_stdlib_global_api(1.0, int,   atexit,         ( void (*function)(void) ));
dmod_dmlibc_stdlib_global_api(1.0, void,  exit,           ( int status ));
dmod_dmlibc_stdlib_global_api(1.0, void,  _Exit,          ( int status ));
dmod_dmlibc_stdlib_global_api(1.0, void,  abort,          ( void ));

dmod_dmlibc_stdlib_global_api(1.0, int,       abs,    ( int value ));
dmod_dmlibc_stdlib_global_api(1.0, long,      labs,   ( long value ));
dmod_dmlibc_stdlib_global_api(1.0, long long, llabs,  ( long long value ));
dmod_dmlibc_stdlib_global_api(1.0, div_t,     div,    ( int numerator, int denominator ));
dmod_dmlibc_stdlib_global_api(1.0, ldiv_t,    ldiv,   ( long numerator, long denominator ));
dmod_dmlibc_stdlib_global_api(1.0, lldiv_t,   lldiv,  ( long long numerator, long long denominator ));

/* ---------------------------------------------------------------------------
 *  dmlibc_stdlib_conv: integer conversions
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdlib_conv_global_api(1.0, int,                atoi,    ( const char* text ));
dmod_dmlibc_stdlib_conv_global_api(1.0, long,               atol,    ( const char* text ));
dmod_dmlibc_stdlib_conv_global_api(1.0, long long,          atoll,   ( const char* text ));
dmod_dmlibc_stdlib_conv_global_api(1.0, long,               strtol,  ( const char* text, char** end, int base ));
dmod_dmlibc_stdlib_conv_global_api(1.0, unsigned long,      strtoul, ( const char* text, char** end, int base ));
dmod_dmlibc_stdlib_conv_global_api(1.0, long long,          strtoll, ( const char* text, char** end, int base ));
dmod_dmlibc_stdlib_conv_global_api(1.0, unsigned long long, strtoull,( const char* text, char** end, int base ));

/* ---------------------------------------------------------------------------
 *  dmlibc_stdlib_float: floating point conversions
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdlib_float_global_api(1.0, double,      atof,    ( const char* text ));
dmod_dmlibc_stdlib_float_global_api(1.0, double,      strtod,  ( const char* text, char** end ));
dmod_dmlibc_stdlib_float_global_api(1.0, float,       strtof,  ( const char* text, char** end ));
dmod_dmlibc_stdlib_float_global_api(1.0, long double, strtold, ( const char* text, char** end ));

/* ---------------------------------------------------------------------------
 *  dmlibc_stdlib_algo: pseudo-random numbers, sorting, searching
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdlib_algo_global_api(1.0, int,   rand,    ( void ));
dmod_dmlibc_stdlib_algo_global_api(1.0, void,  srand,   ( unsigned seed ));
dmod_dmlibc_stdlib_algo_global_api(1.0, int,   rand_r,  ( unsigned* seed ));
dmod_dmlibc_stdlib_algo_global_api(1.0, long,  random,  ( void ));
dmod_dmlibc_stdlib_algo_global_api(1.0, void,  srandom, ( unsigned seed ));

/* The same source as rand() without srand(). Only as good as that source: with no hardware generator
 * on the board it is pseudo-random and not for keys or tokens. */
dmod_dmlibc_stdlib_algo_global_api(1.0, uint32_t, arc4random,         ( void ));
dmod_dmlibc_stdlib_algo_global_api(1.0, void,     arc4random_buf,     ( void* buffer, size_t size ));
dmod_dmlibc_stdlib_algo_global_api(1.0, uint32_t, arc4random_uniform, ( uint32_t upper_bound ));
dmod_dmlibc_stdlib_algo_global_api(1.0, void,  qsort,   ( void* base, size_t count, size_t size, int (*compare)(const void*, const void*) ));
dmod_dmlibc_stdlib_algo_global_api(1.0, void*, bsearch, ( const void* key, const void* base, size_t count, size_t size, int (*compare)(const void*, const void*) ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_STDLIB_H */
