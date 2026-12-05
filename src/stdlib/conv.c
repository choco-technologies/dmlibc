/*
 * dmlibc_stdlib_conv: text to integer. One scanner, the eight functions are what it
 * is asked to do with the result.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdlib.h"
#include "errno.h"
#include <limits.h>

static bool is_space(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

static int digit_value(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'z')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'Z')
    {
        return c - 'A' + 10;
    }
    return 99;
}

/*
 * Reads the magnitude. Returns false when there is no number (then *end is `text`).
 * `overflow` is set when it does not fit 64 bits; the magnitude is then ULLONG_MAX.
 */
static bool scan(const char* text, char** end, int base, bool* negative, unsigned long long* magnitude, bool* overflow)
{
    const char* p = text;
    *negative = false;
    *magnitude = 0;
    *overflow = false;
    if (end != NULL)
    {
        *end = (char*)text;
    }
    if (base == 1 || base < 0 || base > 36)
    {
        return false;
    }
    while (is_space(*p))
    {
        p++;
    }
    if (*p == '+' || *p == '-')
    {
        *negative = (*p == '-');
        p++;
    }
    /* "0x" counts only when a hex digit follows; otherwise the number is the "0". */
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && digit_value(p[2]) < 16)
    {
        p += 2;
        base = 16;
    }
    else if (base == 0)
    {
        base = (p[0] == '0') ? 8 : 10;
    }
    if (digit_value(*p) >= base)
    {
        return false;
    }
    while (digit_value(*p) < base)
    {
        unsigned digit = (unsigned)digit_value(*p);
        if (*magnitude > (ULLONG_MAX - digit) / (unsigned)base)
        {
            *overflow = true;
            *magnitude = ULLONG_MAX;
        }
        else if (!*overflow)
        {
            *magnitude = *magnitude * (unsigned)base + digit;
        }
        p++;
    }
    if (end != NULL)
    {
        *end = (char*)p;
    }
    return true;
}

static long long signed_result(const char* text, char** end, int base, long long minimum, long long maximum)
{
    bool negative, overflow;
    unsigned long long magnitude;
    if (!scan(text, end, base, &negative, &magnitude, &overflow))
    {
        if (base == 1 || base < 0 || base > 36)
        {
            errno = EINVAL;
        }
        return 0;
    }
    unsigned long long limit = negative ? (unsigned long long)0 - (unsigned long long)minimum : (unsigned long long)maximum;
    if (overflow || magnitude > limit)
    {
        errno = ERANGE;
        return negative ? minimum : maximum;
    }
    return negative ? (long long)((unsigned long long)0 - magnitude) : (long long)magnitude;
}

static unsigned long long unsigned_result(const char* text, char** end, int base, unsigned long long maximum)
{
    bool negative, overflow;
    unsigned long long magnitude;
    if (!scan(text, end, base, &negative, &magnitude, &overflow))
    {
        if (base == 1 || base < 0 || base > 36)
        {
            errno = EINVAL;
        }
        return 0;
    }
    if (overflow || magnitude > maximum)
    {
        errno = ERANGE;
        return maximum;
    }
    return negative ? (unsigned long long)0 - magnitude : magnitude;
}

long long strtoll ( const char* text, char** end, int base )
{
    return signed_result(text, end, base, LLONG_MIN, LLONG_MAX);
}

unsigned long long strtoull ( const char* text, char** end, int base )
{
    return unsigned_result(text, end, base, ULLONG_MAX);
}

long strtol ( const char* text, char** end, int base )
{
    return (long)signed_result(text, end, base, LONG_MIN, LONG_MAX);
}

unsigned long strtoul ( const char* text, char** end, int base )
{
    return (unsigned long)unsigned_result(text, end, base, ULONG_MAX);
}

int atoi ( const char* text )
{
    return (int)strtol(text, NULL, 10);
}

long atol ( const char* text )
{
    return strtol(text, NULL, 10);
}

long long atoll ( const char* text )
{
    return strtoll(text, NULL, 10);
}
