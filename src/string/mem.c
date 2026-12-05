/*
 * dmlibc_string_mem: what dmod's own string.c (linked into every module) lacks:
 * memchr and memrchr. memcpy, memmove, memset and memcmp are dmod's.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "string.h"

void* memchr ( const void* memory, int value, size_t count )
{
    const uint8_t* p = memory;
    for (; count > 0; count--, p++)
    {
        if (*p == (uint8_t)value)
        {
            return (void*)p;
        }
    }
    return NULL;
}

void* memrchr ( const void* memory, int value, size_t count )
{
    const uint8_t* p = memory;
    for (; count > 0; count--)
    {
        if (p[count - 1] == (uint8_t)value)
        {
            return (void*)(p + count - 1);
        }
    }
    return NULL;
}
