/*
 * dmlibc_stdlib_float: text to floating point.
 *
 * The digits are summed as a number and scaled by a power of ten, which is good to
 * a few ulp but not correctly rounded; hexadecimal floats are not read.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdlib.h"

static bool is_space(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

static char lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

/* Does the text at p start with `word` (lower case), ignoring the case? */
static bool starts_with(const char* p, const char* word)
{
    while (*word != '\0' && lower(*p) == *word)
    {
        p++;
        word++;
    }
    return *word == '\0';
}

static double power_of_ten(unsigned exponent)
{
    double result = 1;
    double base = 10;
    while (exponent != 0)
    {
        if ((exponent & 1u) != 0)
        {
            result *= base;
        }
        base *= base;
        exponent >>= 1;
    }
    return result;
}

double strtod ( const char* text, char** end )
{
    const char* p = text;
    if (end != NULL)
    {
        *end = (char*)text;
    }
    if (text == NULL)
    {
        return 0;
    }
    while (is_space(*p))
    {
        p++;
    }
    bool negative = false;
    if (*p == '+' || *p == '-')
    {
        negative = (*p == '-');
        p++;
    }

    double value = 0;
    if (starts_with(p, "inf"))
    {
        p += starts_with(p, "infinity") ? 8 : 3;
        value = __builtin_inf();
    }
    else if (starts_with(p, "nan"))
    {
        p += 3;
        if (*p == '(')                      /* nan(chars) */
        {
            const char* q = p + 1;
            while (is_digit(*q) || (lower(*q) >= 'a' && lower(*q) <= 'z') || *q == '_')
            {
                q++;
            }
            p = (*q == ')') ? q + 1 : p;
        }
        value = __builtin_nan("");
    }
    else
    {
        bool any = false;
        long exponent = 0;
        while (is_digit(*p))
        {
            value = value * 10 + (*p - '0');
            any = true;
            p++;
        }
        if (*p == '.')
        {
            const char* q = p + 1;
            if (any || is_digit(*q))
            {
                p = q;
                while (is_digit(*p))
                {
                    value = value * 10 + (*p - '0');
                    exponent--;
                    any = true;
                    p++;
                }
            }
        }
        if (!any)
        {
            return 0;                       /* no number: *end stays at the start */
        }
        if (lower(*p) == 'e')
        {
            const char* q = p + 1;
            bool exponent_negative = false;
            if (*q == '+' || *q == '-')
            {
                exponent_negative = (*q == '-');
                q++;
            }
            if (is_digit(*q))
            {
                long digits = 0;
                while (is_digit(*q))
                {
                    if (digits < 100000)
                    {
                        digits = digits * 10 + (*q - '0');
                    }
                    q++;
                }
                exponent += exponent_negative ? -digits : digits;
                p = q;
            }
        }
        if (value != 0 && exponent != 0)
        {
            /* Past the range the result is 0 or infinity anyway; do not loop on a huge exponent. */
            unsigned count = (unsigned)(exponent < 0 ? -exponent : exponent);
            if (count > 4000)
            {
                count = 4000;
            }
            double scale = power_of_ten(count);
            value = exponent < 0 ? value / scale : value * scale;
        }
    }
    if (end != NULL)
    {
        *end = (char*)p;
    }
    return negative ? -value : value;
}

float strtof ( const char* text, char** end )
{
    return (float)strtod(text, end);
}

long double strtold ( const char* text, char** end )
{
    return (long double)strtod(text, end);
}

double atof ( const char* text )
{
    return strtod(text, NULL);
}
