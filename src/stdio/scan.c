/*
 * dmlibc_stdio_scan: formatted input - the SAL scanner under the names of <stdio.h>.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdio.h"

int vsscanf ( const char* text, const char* format, va_list args )
{
    return (text != NULL && format != NULL) ? Dmod_Vsscanf(text, format, args) : EOF;
}

int vscanf ( const char* format, va_list args )
{
    return format != NULL ? Dmod_Vscanf(format, args) : EOF;
}

int sscanf ( const char* text, const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int result = vsscanf(text, format, args);
    va_end(args);
    return result;
}

int scanf ( const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int result = vscanf(format, args);
    va_end(args);
    return result;
}
