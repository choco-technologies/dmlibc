/*
 * dmlibc_string_search: searching and splitting.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "string.h"

static int lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;
}

int strncasecmp ( const char* a, const char* b, size_t count )
{
    for (; count > 0; count--, a++, b++)
    {
        int x = lower((uint8_t)*a);
        int y = lower((uint8_t)*b);
        if (x != y || x == '\0')
        {
            return x - y;
        }
    }
    return 0;
}

int strcasecmp ( const char* a, const char* b )
{
    return strncasecmp(a, b, SIZE_MAX);
}

static char* find(const char* text, const char* needle, bool ignore_case)
{
    size_t length = strlen(needle);
    if (length == 0)
    {
        return (char*)text;
    }
    for (; *text != '\0'; text++)
    {
        if ((ignore_case ? strncasecmp(text, needle, length) : strncmp(text, needle, length)) == 0)
        {
            return (char*)text;
        }
    }
    return NULL;
}

char* strstr ( const char* text, const char* needle )
{
    return find(text, needle, false);
}

char* strcasestr ( const char* text, const char* needle )
{
    return find(text, needle, true);
}

size_t strspn ( const char* text, const char* accept )
{
    size_t length = 0;
    while (text[length] != '\0' && strchr(accept, text[length]) != NULL)
    {
        length++;
    }
    return length;
}

size_t strcspn ( const char* text, const char* reject )
{
    size_t length = 0;
    while (text[length] != '\0' && strchr(reject, text[length]) == NULL)
    {
        length++;
    }
    return length;
}

char* strpbrk ( const char* text, const char* accept )
{
    text += strcspn(text, accept);
    return *text != '\0' ? (char*)text : NULL;
}

char* strsep ( char** text, const char* delimiters )
{
    char* start = *text;
    if (start == NULL)
    {
        return NULL;
    }
    char* end = start + strcspn(start, delimiters);
    if (*end != '\0')
    {
        *end = '\0';
        *text = end + 1;
    }
    else
    {
        *text = NULL;
    }
    return start;
}

char* strtok_r ( char* text, const char* delimiters, char** save )
{
    if (text == NULL)
    {
        text = *save;
    }
    if (text == NULL)
    {
        return NULL;
    }
    text += strspn(text, delimiters);       /* leading delimiters are skipped */
    if (*text == '\0')
    {
        *save = NULL;
        return NULL;
    }
    char* token = text;
    char* end = text + strcspn(text, delimiters);
    if (*end != '\0')
    {
        *end = '\0';
        *save = end + 1;
    }
    else
    {
        *save = NULL;
    }
    return token;
}

char* strtok ( char* text, const char* delimiters )
{
    static char* position = NULL;
    return strtok_r(text, delimiters, &position);
}
