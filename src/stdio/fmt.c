/*
 * dmlibc_stdio_fmt: formatted output.
 *
 * The formatting itself is the SAL's (Dmod_VSnPrintf / Dmod_VFPrintf), which is
 * already in the system; this module gives it the standard names and the
 * stream bookkeeping of <stdio.h>.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdio.h"
#include "dmlibc_stdio_internal.h"
#include <limits.h>

int vfprintf ( FILE* stream, const char* format, va_list args )
{
    if (stream == NULL || stream->handle == NULL || format == NULL)
    {
        return -1;
    }
    int written = Dmod_VFPrintf(stream->handle, format, args);
    if (written < 0)
    {
        stream->flags |= DMLIBC_FILE_ERROR;
    }
    return written;
}

int vprintf ( const char* format, va_list args )
{
    return vfprintf(stdout, format, args);
}

int vsnprintf ( char* buffer, size_t size, const char* format, va_list args )
{
    if (format == NULL || (buffer == NULL && size != 0))
    {
        return -1;
    }
    return Dmod_VSnPrintf(buffer, size, format, args);
}

int vsprintf ( char* buffer, const char* format, va_list args )
{
    /* No size to go by: INT_MAX is the most printf can report anyway. */
    return vsnprintf(buffer, INT_MAX, format, args);
}

int printf ( const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int written = vfprintf(stdout, format, args);
    va_end(args);
    return written;
}

int fprintf ( FILE* stream, const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int written = vfprintf(stream, format, args);
    va_end(args);
    return written;
}

int sprintf ( char* buffer, const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, INT_MAX, format, args);
    va_end(args);
    return written;
}

int snprintf ( char* buffer, size_t size, const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, size, format, args);
    va_end(args);
    return written;
}
