/*
 * dmlibc_stdio_fmt: formatted output - the SAL formatter under the names of <stdio.h>.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdio.h"
#include <limits.h>

int vfprintf ( FILE* stream, const char* format, va_list args )
{
    return (stream != NULL && format != NULL) ? Dmod_VFPrintf(stream, format, args) : -1;
}

int vprintf ( const char* format, va_list args )
{
    return vfprintf(stdout, format, args);
}

int vsnprintf ( char* buffer, size_t size, const char* format, va_list args )
{
    return (format != NULL && (buffer != NULL || size == 0)) ? Dmod_VSnPrintf(buffer, size, format, args) : -1;
}

int vsprintf ( char* buffer, const char* format, va_list args )
{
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
