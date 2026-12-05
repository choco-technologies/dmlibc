#ifndef DMLIBC_STDIO_H
#define DMLIBC_STDIO_H

/**
 * <stdio.h> of dmlibc.
 *
 * The functions live in three modules, so a program loads only what it calls:
 *
 *   dmlibc_stdio       streams: fopen, fread, fgets, fseek, ungetc, remove, ...
 *   dmlibc_stdio_fmt   formatted output: printf, snprintf, vfprintf, ...
 *   dmlibc_stdio_scan  formatted input: sscanf, fscanf, scanf, ...
 *
 * You only include this header; the dependency on the modules that provide the
 * functions you really call ends up in your .dmd by itself.
 *
 * Differences from a hosted libc worth knowing:
 *  - A FILE wraps a DMOD SAL file handle (Dmod_FileOpen & co). Streams are not
 *    buffered: every call goes to the SAL, so setvbuf()/setbuf() only validate
 *    their arguments and fflush() has nothing to flush.
 *  - One byte of ungetc() push-back is kept per stream.
 *  - The formatter is the SAL one (Dmod_VSnPrintf): d i u o x X c s p f F, the
 *    flags - and 0, width, precision and the hh h l ll z length modifiers.
 *    There is no %e %g %a and no %n in printf (scanf has them all, see below).
 *  - A short read is reported as end-of-file; the SAL cannot tell it from an error.
 *  - Not yet here: perror, tmpfile, getline, fdopen, fileno, dprintf, popen,
 *    asprintf, open_memstream - they need errno, malloc or file descriptors.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "dmlibc_stdio_defs.h"
#include "dmlibc_stdio_fmt_defs.h"
#include "dmlibc_stdio_scan_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef EOF
#define EOF             (-1)
#endif

#define BUFSIZ          512
#define FILENAME_MAX    256
#define FOPEN_MAX       16
#define L_tmpnam        32
#define TMP_MAX         32767

#define SEEK_SET        0
#define SEEK_CUR        1
#define SEEK_END        2

#define _IOFBF          0
#define _IOLBF          1
#define _IONBF          2

#ifndef __DMLIBC_OFF_T_DEFINED
#define __DMLIBC_OFF_T_DEFINED
typedef int64_t off_t;
#endif

/** State of a stream. The members are private to dmlibc. */
typedef struct __dmlibc_file
{
    void*    handle;    /**< DMOD SAL file handle (or DMOD_STDIN/STDOUT/STDERR) */
    unsigned flags;     /**< end-of-file, error and static-object bits */
    int      unget;     /**< pushed back byte, or -1 */
} FILE;

typedef struct
{
    int64_t offset;
} fpos_t;

/* ---------------------------------------------------------------------------
 *  Standard streams
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdio_global_api(1.0, FILE*, __dmlibc_stdstream, ( int which ));

#define stdin   (__dmlibc_stdstream(0))
#define stdout  (__dmlibc_stdstream(1))
#define stderr  (__dmlibc_stdstream(2))

/* ---------------------------------------------------------------------------
 *  dmlibc_stdio: streams
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdio_global_api(1.0, FILE*,  fopen,    ( const char* path, const char* mode ));
dmod_dmlibc_stdio_global_api(1.0, FILE*,  freopen,  ( const char* path, const char* mode, FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    fclose,   ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    fflush,   ( FILE* stream ));

dmod_dmlibc_stdio_global_api(1.0, size_t, fread,    ( void* ptr, size_t size, size_t count, FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, size_t, fwrite,   ( const void* ptr, size_t size, size_t count, FILE* stream ));

dmod_dmlibc_stdio_global_api(1.0, int,    fgetc,    ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    getc,     ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    getchar,  ( void ));
dmod_dmlibc_stdio_global_api(1.0, int,    ungetc,   ( int c, FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, char*,  fgets,    ( char* s, int size, FILE* stream ));

dmod_dmlibc_stdio_global_api(1.0, int,    fputc,    ( int c, FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    putc,     ( int c, FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    putchar,  ( int c ));
dmod_dmlibc_stdio_global_api(1.0, int,    fputs,    ( const char* s, FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    puts,     ( const char* s ));

dmod_dmlibc_stdio_global_api(1.0, int,    fseek,    ( FILE* stream, long offset, int whence ));
dmod_dmlibc_stdio_global_api(1.0, long,   ftell,    ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    fseeko,   ( FILE* stream, off_t offset, int whence ));
dmod_dmlibc_stdio_global_api(1.0, off_t,  ftello,   ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, void,   rewind,   ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    fgetpos,  ( FILE* stream, fpos_t* pos ));
dmod_dmlibc_stdio_global_api(1.0, int,    fsetpos,  ( FILE* stream, const fpos_t* pos ));

dmod_dmlibc_stdio_global_api(1.0, int,    feof,     ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, int,    ferror,   ( FILE* stream ));
dmod_dmlibc_stdio_global_api(1.0, void,   clearerr, ( FILE* stream ));

dmod_dmlibc_stdio_global_api(1.0, int,    setvbuf,  ( FILE* stream, char* buffer, int mode, size_t size ));
dmod_dmlibc_stdio_global_api(1.0, void,   setbuf,   ( FILE* stream, char* buffer ));

dmod_dmlibc_stdio_global_api(1.0, int,    remove,   ( const char* path ));
dmod_dmlibc_stdio_global_api(1.0, int,    rename,   ( const char* old_path, const char* new_path ));

/* ---------------------------------------------------------------------------
 *  dmlibc_stdio_fmt: formatted output
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdio_fmt_global_api(1.0, int, printf,    ( const char* format, ... ));
dmod_dmlibc_stdio_fmt_global_api(1.0, int, fprintf,   ( FILE* stream, const char* format, ... ));
dmod_dmlibc_stdio_fmt_global_api(1.0, int, sprintf,   ( char* buffer, const char* format, ... ));
dmod_dmlibc_stdio_fmt_global_api(1.0, int, snprintf,  ( char* buffer, size_t size, const char* format, ... ));
dmod_dmlibc_stdio_fmt_global_api(1.0, int, vprintf,   ( const char* format, va_list args ));
dmod_dmlibc_stdio_fmt_global_api(1.0, int, vfprintf,  ( FILE* stream, const char* format, va_list args ));
dmod_dmlibc_stdio_fmt_global_api(1.0, int, vsprintf,  ( char* buffer, const char* format, va_list args ));
dmod_dmlibc_stdio_fmt_global_api(1.0, int, vsnprintf, ( char* buffer, size_t size, const char* format, va_list args ));

/* ---------------------------------------------------------------------------
 *  dmlibc_stdio_scan: formatted input
 *
 *  d i u o x X, c s [set], e E f F g G (into float, double or, with L, long
 *  double), p, n and %%, the * flag, a field width and the hh h l ll j z t L
 *  length modifiers. inf and nan are accepted for floating point; hex floats
 *  (%a) are not.
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdio_scan_global_api(1.0, int, scanf,    ( const char* format, ... ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, fscanf,   ( FILE* stream, const char* format, ... ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, sscanf,   ( const char* text, const char* format, ... ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, vscanf,   ( const char* format, va_list args ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, vfscanf,  ( FILE* stream, const char* format, va_list args ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, vsscanf,  ( const char* text, const char* format, va_list args ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_STDIO_H */
