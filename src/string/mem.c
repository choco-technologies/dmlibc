/*
 * dmlibc_string_mem: memcpy & co.
 *
 * Written as loops, so the compiler must not turn them back into calls of the very
 * functions being defined (-fno-builtin -fno-tree-loop-distribute-patterns, set in
 * src/CMakeLists.txt). Words are moved when both pointers allow it.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "string.h"

typedef uint32_t word_t;

static bool word_aligned(const void* a, const void* b)
{
    return (((uintptr_t)a | (uintptr_t)b) & (sizeof(word_t) - 1)) == 0;
}

void* memcpy ( void* destination, const void* source, size_t count )
{
    uint8_t* d = destination;
    const uint8_t* s = source;
    if (count >= 4 * sizeof(word_t) && word_aligned(d, s))
    {
        word_t* dw = (word_t*)d;
        const word_t* sw = (const word_t*)s;
        for (; count >= sizeof(word_t); count -= sizeof(word_t))
        {
            *dw++ = *sw++;
        }
        d = (uint8_t*)dw;
        s = (const uint8_t*)sw;
    }
    for (; count > 0; count--)
    {
        *d++ = *s++;
    }
    return destination;
}

void* memmove ( void* destination, const void* source, size_t count )
{
    uint8_t* d = destination;
    const uint8_t* s = source;
    if (d == s || count == 0)
    {
        return destination;
    }
    if (d < s || d >= s + count)
    {
        return memcpy(destination, source, count);      /* forward is safe */
    }
    for (d += count, s += count; count > 0; count--)    /* overlapping, destination above: backwards */
    {
        *--d = *--s;
    }
    return destination;
}

void* memset ( void* destination, int value, size_t count )
{
    uint8_t* d = destination;
    uint8_t byte = (uint8_t)value;
    if (count >= 4 * sizeof(word_t) && (((uintptr_t)d) & (sizeof(word_t) - 1)) == 0)
    {
        word_t pattern = (word_t)byte * 0x01010101u;
        word_t* dw = (word_t*)d;
        for (; count >= sizeof(word_t); count -= sizeof(word_t))
        {
            *dw++ = pattern;
        }
        d = (uint8_t*)dw;
    }
    for (; count > 0; count--)
    {
        *d++ = byte;
    }
    return destination;
}

int memcmp ( const void* a, const void* b, size_t count )
{
    const uint8_t* x = a;
    const uint8_t* y = b;
    for (; count > 0; count--, x++, y++)
    {
        if (*x != *y)
        {
            return *x < *y ? -1 : 1;
        }
    }
    return 0;
}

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
