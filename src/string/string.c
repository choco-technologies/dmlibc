/*
 * dmlibc_string: the str* functions dmod's own string.c (linked into every module) lacks. strlen, strcmp,
 * strncmp, strcpy, strncpy, strcat, strncat, strchr and strrchr are dmod's.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "string.h"

size_t strnlen ( const char* text, size_t limit )
{
    size_t length = 0;
    while (length < limit && text[length] != '\0')
    {
        length++;
    }
    return length;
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

size_t strlcat ( char* destination, const char* source, size_t size )
{
    size_t length = strnlen(destination, size);
    if (length == size)
    {
        return size + strlen(source);       /* no terminator in `size`: nothing is added */
    }
    return length + strlcpy(destination + length, source, size - length);
}

char* _strdup ( const char* text, const void* allocator )
{
    return text != NULL ? Dmod_StrDupEx(text, allocator) : NULL;
}

char* _strndup ( const char* text, size_t limit, const void* allocator )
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
