#ifndef DMLIBC_STDIO_H
#define DMLIBC_STDIO_H

/**
 * <stdio.h> of dmlibc.
 *
 * Nothing here re-implements what dmod already has: a FILE* is the DMOD file
 * handle itself (Dmod_FileOpen / dmvfs), stdin, stdout, stderr (and stdlog) are
 * DMOD_STDIN, DMOD_STDOUT, DMOD_STDERR (DMOD_STDLOG), reading, writing, seeking,
 * line input, printf and scanf go to the SAL, and feof/ferror/fflush/ungetc-style
 * state comes from dmvfs. The modules only give them the names of <stdio.h>:
 *
 *   dmlibc_stdio       streams: fopen, fread, fgets, fseek, fflush, feof, remove, ...
 *   dmlibc_stdio_fmt   formatted output: printf, snprintf, vfprintf, ...
 *   dmlibc_stdio_scan  formatted input: scanf, sscanf, vscanf, vsscanf
 *
 * Differences from a hosted libc worth knowing:
 *  - Streams are not buffered (the SAL has no buffering): setvbuf()/setbuf() only
 *    validate their arguments.
 *  - ungetc() works on seekable files only (it steps one byte back).
 *  - The formatter and the scanner are the SAL ones, with whatever they support.
 *  - Not here yet: fscanf/vfscanf (the SAL scans only strings and stdin), freopen,
 *    clearerr, perror, tmpfile, getline, fdopen, fileno, dprintf, popen, asprintf,
 *    open_memstream.
 */

#include "dmod.h"
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "dmlibc_stdio_defs.h"
#include "dmlibc_stdio_fmt_defs.h"
#include "dmlibc_stdio_scan_defs.h"
#include "dmlibc_errno_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef EOF
#define EOF             DMOD_EOF
#endif

#define BUFSIZ          512
#define FILENAME_MAX    256
#define FOPEN_MAX       16
#define L_tmpnam        32
#define TMP_MAX         32767

#define SEEK_SET        DMOD_SEEK_SET
#define SEEK_CUR        DMOD_SEEK_CUR
#define SEEK_END        DMOD_SEEK_END

#define _IOFBF          0
#define _IOLBF          1
#define _IONBF          2

#ifndef __DMLIBC_OFF_T_DEFINED
#define __DMLIBC_OFF_T_DEFINED
typedef Dmod_FileOffset_t off_t;
#endif

/** A stream is the DMOD file handle; the type is opaque. */
typedef struct __dmlibc_file FILE;

typedef struct
{
    int64_t offset;
} fpos_t;

#define stdin   ((FILE*)DMOD_STDIN)
#define stdout  ((FILE*)DMOD_STDOUT)
#define stderr  ((FILE*)DMOD_STDERR)
#define stdlog  ((FILE*)DMOD_STDLOG)    /* extension: the platform log stream */

/* ---------------------------------------------------------------------------
 *  dmlibc_stdio: streams
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdio_global_api(1.0, FILE*,  fopen,    ( const char* path, const char* mode ));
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

dmod_dmlibc_stdio_global_api(1.0, int,    setvbuf,  ( FILE* stream, char* buffer, int mode, size_t size ));
dmod_dmlibc_stdio_global_api(1.0, void,   setbuf,   ( FILE* stream, char* buffer ));

dmod_dmlibc_errno_global_api(1.0, void,   perror,   ( const char* prefix ));   /* writes to stderr */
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
 *  dmlibc_stdio_scan: formatted input (the SAL scanner; strings and stdin)
 * ------------------------------------------------------------------------- */

dmod_dmlibc_stdio_scan_global_api(1.0, int, scanf,    ( const char* format, ... ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, sscanf,   ( const char* text, const char* format, ... ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, vscanf,   ( const char* format, va_list args ));
dmod_dmlibc_stdio_scan_global_api(1.0, int, vsscanf,  ( const char* text, const char* format, va_list args ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_STDIO_H */
