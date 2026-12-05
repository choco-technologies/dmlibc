/*
 * dmlibc_string: the everyday str* functions. Plain loops: see mem.c for the compiler flags.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmlibc_alloc.h"
#include "string.h"

size_t strlen ( const char* text )
{
    const char* p = text;
    while (*p != '\0')
    {
        p++;
    }
    return (size_t)(p - text);
}

size_t strnlen ( const char* text, size_t limit )
{
    size_t length = 0;
    while (length < limit && text[length] != '\0')
    {
        length++;
    }
    return length;
}

int strcmp ( const char* a, const char* b )
{
    while (*a != '\0' && *a == *b)
    {
        a++;
        b++;
    }
    return (int)(uint8_t)*a - (int)(uint8_t)*b;
}

int strncmp ( const char* a, const char* b, size_t count )
{
    for (; count > 0; count--, a++, b++)
    {
        if (*a != *b || *a == '\0')
        {
            return (int)(uint8_t)*a - (int)(uint8_t)*b;
        }
    }
    return 0;
}

int strcoll ( const char* a, const char* b )
{
    return strcmp(a, b);
}

char* stpcpy ( char* destination, const char* source )
{
    while ((*destination = *source) != '\0')
    {
        destination++;
        source++;
    }
    return destination;
}

char* strcpy ( char* destination, const char* source )
{
    stpcpy(destination, source);
    return destination;
}

char* strncpy ( char* destination, const char* source, size_t count )
{
    size_t i = 0;
    for (; i < count && source[i] != '\0'; i++)
    {
        destination[i] = source[i];
    }
    for (; i < count; i++)
    {
        destination[i] = '\0';
    }
    return destination;
}

size_t strlcpy ( char* destination, const char* source, size_t size )
{
    size_t length = strlen(source);
    if (size != 0)
    {
        size_t copied = length < size - 1 ? length : size - 1;
        for (size_t i = 0; i < copied; i++)
        {
            destination[i] = source[i];
        }
        destination[copied] = '\0';
    }
    return length;
}

char* strcat ( char* destination, const char* source )
{
    stpcpy(destination + strlen(destination), source);
    return destination;
}

char* strncat ( char* destination, const char* source, size_t count )
{
    char* end = destination + strlen(destination);
    size_t i = 0;
    for (; i < count && source[i] != '\0'; i++)
    {
        end[i] = source[i];
    }
    end[i] = '\0';
    return destination;
}

size_t strlcat ( char* destination, const char* source, size_t size )
{
    size_t length = strnlen(destination, size);
    if (length == size)
    {
        return size + strlen(source);       /* no terminator in `size`: nothing is added */
    }
    return length + strlcpy(destination + length, source, size - length);
}

char* strchr ( const char* text, int c )
{
    for (; ; text++)
    {
        if (*text == (char)c)
        {
            return (char*)text;
        }
        if (*text == '\0')
        {
            return NULL;
        }
    }
}

char* strrchr ( const char* text, int c )
{
    const char* found = NULL;
    for (const char* p = text; ; p++)
    {
        if (*p == (char)c)
        {
            found = p;
        }
        if (*p == '\0')
        {
            return (char*)found;
        }
    }
}

char* (strdup) ( const char* text )
{
    return text != NULL ? Dmod_StrDupEx(text, DMLIBC_ALLOCATOR) : NULL;
}

char* strndup_ex ( const char* text, size_t limit, const char* allocator )
{
    if (text == NULL)
    {
        return NULL;
    }
    size_t length = strnlen(text, limit);
    char* copy = Dmod_MallocEx(length + 1, allocator);
    if (copy != NULL)
    {
        for (size_t i = 0; i < length; i++)
        {
            copy[i] = text[i];
        }
        copy[length] = '\0';
    }
    return copy;
}

char* (strndup) ( const char* text, size_t limit )
{
    return strndup_ex(text, limit, DMLIBC_ALLOCATOR);
}
