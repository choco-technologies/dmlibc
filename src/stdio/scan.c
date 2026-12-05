/*
 * dmlibc_stdio_scan: formatted input.
 *
 * The characters come from a string or a stream through one small interface
 * (get / unget); the stream flavour needs a single byte of ungetc(), which every
 * FILE has. Numbers are collected the way a libc does it: read while the text
 * still fits the syntax, give back the one character that did not.
 *
 * Limits: integers that do not fit 64 bits wrap around, a floating point value is
 * accumulated as digits times a power of ten (good to a few ulp, not correctly
 * rounded), and a failed "0x" or "1e" prefix is not given back.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdio.h"
#include <limits.h>
#include <stdbool.h>

typedef long double real_t;

typedef struct
{
    const char* text;       /* string source, or NULL for a stream */
    FILE*       stream;
    size_t      count;      /* characters consumed so far, for %n */
} source_t;

typedef enum
{
    LEN_NONE, LEN_HH, LEN_H, LEN_L, LEN_LL, LEN_J, LEN_Z, LEN_T, LEN_BIGL
} length_t;

/* ---------------------------------------------------------------------------
 *  The character source
 * ------------------------------------------------------------------------- */

static int source_get(source_t* source)
{
    int c = EOF;
    if (source->text != NULL)
    {
        if (*source->text != '\0')
        {
            c = (uint8_t)*source->text++;
        }
    }
    else
    {
        c = fgetc(source->stream);
    }
    if (c != EOF)
    {
        source->count++;
    }
    return c;
}

static void source_unget(source_t* source, int c)
{
    if (c == EOF)
    {
        return;
    }
    source->count--;
    if (source->text != NULL)
    {
        source->text--;
    }
    else
    {
        ungetc(c, source->stream);
    }
}

static bool is_space(int c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

/* Leaves the first non-space character unread; false when the input ended. */
static bool skip_space(source_t* source)
{
    int c = source_get(source);
    while (is_space(c))
    {
        c = source_get(source);
    }
    source_unget(source, c);
    return c != EOF;
}

static int digit_value(int c)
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

static int lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;
}

/* ---------------------------------------------------------------------------
 *  Numbers
 * ------------------------------------------------------------------------- */

/* Reads an integer field of at most `width` characters. base 0 means "look at the prefix". */
static bool scan_integer(source_t* source, int base, size_t width, bool* negative, uint64_t* value)
{
    *negative = false;
    *value = 0;
    size_t used = 0;
    bool any = false;
    int c = source_get(source);

    if ((c == '+' || c == '-') && width > 1)
    {
        *negative = (c == '-');
        used++;
        c = source_get(source);
    }
    if (c == '0' && (base == 0 || base == 16) && used < width)
    {
        any = true;
        used++;
        c = source_get(source);
        if ((c == 'x' || c == 'X') && used < width)
        {
            used++;
            base = 16;
            any = false;                /* "0x" alone is not a number */
            c = source_get(source);
        }
        else if (base == 0)
        {
            base = 8;
        }
    }
    if (base == 0)
    {
        base = 10;
    }
    while (c != EOF && used < width && digit_value(c) < base)
    {
        *value = *value * (uint64_t)base + (uint64_t)digit_value(c);
        any = true;
        used++;
        c = source_get(source);
    }
    source_unget(source, c);
    return any;
}

/* Matches `word` (lower case) against the input, case-insensitively. */
static bool match_word(source_t* source, const char* word, int* c, size_t* used, size_t width)
{
    while (*word != '\0')
    {
        if (*used >= width || *c == EOF || lower(*c) != *word)
        {
            return false;
        }
        word++;
        (*used)++;
        *c = source_get(source);
    }
    return true;
}

static real_t power_of_ten(unsigned exponent)
{
    real_t result = 1;
    real_t base = 10;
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

static bool scan_float(source_t* source, size_t width, real_t* value)
{
    size_t used = 0;
    bool negative = false;
    bool any = false;
    real_t mantissa = 0;
    long exponent = 0;
    int c = source_get(source);

    if ((c == '+' || c == '-') && width > 1)
    {
        negative = (c == '-');
        used++;
        c = source_get(source);
    }
    if (lower(c) == 'i')
    {
        any = match_word(source, "inf", &c, &used, width);
        if (any)
        {
            match_word(source, "inity", &c, &used, width);
            mantissa = (real_t)__builtin_inf();
        }
    }
    else if (lower(c) == 'n')
    {
        any = match_word(source, "nan", &c, &used, width);
        mantissa = (real_t)__builtin_nan("");
    }
    else
    {
        while (c != EOF && used < width && digit_value(c) < 10)
        {
            mantissa = mantissa * 10 + digit_value(c);
            any = true;
            used++;
            c = source_get(source);
        }
        if (c == '.' && used < width)
        {
            used++;
            c = source_get(source);
            while (c != EOF && used < width && digit_value(c) < 10)
            {
                mantissa = mantissa * 10 + digit_value(c);
                exponent--;
                any = true;
                used++;
                c = source_get(source);
            }
        }
        if (any && (c == 'e' || c == 'E') && used < width)
        {
            used++;
            c = source_get(source);
            bool exponent_negative = false;
            if ((c == '+' || c == '-') && used < width)
            {
                exponent_negative = (c == '-');
                used++;
                c = source_get(source);
            }
            long value_of_exponent = 0;
            while (c != EOF && used < width && digit_value(c) < 10)
            {
                if (value_of_exponent < 100000)
                {
                    value_of_exponent = value_of_exponent * 10 + digit_value(c);
                }
                used++;
                c = source_get(source);
            }
            exponent += exponent_negative ? -value_of_exponent : value_of_exponent;
        }
        if (any && exponent != 0)
        {
            real_t scale = power_of_ten((unsigned)(exponent < 0 ? -exponent : exponent));
            mantissa = exponent < 0 ? mantissa / scale : mantissa * scale;
        }
    }
    source_unget(source, c);
    *value = negative ? -mantissa : mantissa;
    return any;
}

/* ---------------------------------------------------------------------------
 *  Storing
 * ------------------------------------------------------------------------- */

static void store_integer(va_list* args, length_t length, uint64_t value)
{
    switch (length)
    {
        case LEN_HH:   *va_arg(*args, unsigned char*)      = (unsigned char)value;       break;
        case LEN_H:    *va_arg(*args, unsigned short*)     = (unsigned short)value;      break;
        case LEN_L:    *va_arg(*args, unsigned long*)      = (unsigned long)value;       break;
        case LEN_LL:   *va_arg(*args, unsigned long long*) = (unsigned long long)value;  break;
        case LEN_J:    *va_arg(*args, uint64_t*)           = value;                      break;
        case LEN_Z:    *va_arg(*args, size_t*)             = (size_t)value;              break;
        case LEN_T:    *va_arg(*args, ptrdiff_t*)          = (ptrdiff_t)value;           break;
        default:       *va_arg(*args, unsigned int*)       = (unsigned int)value;        break;
    }
}

static void store_real(va_list* args, length_t length, real_t value)
{
    switch (length)
    {
        case LEN_L:    *va_arg(*args, double*)      = (double)value; break;
        case LEN_BIGL: *va_arg(*args, long double*) = value;         break;
        default:       *va_arg(*args, float*)       = (float)value;  break;
    }
}

/* ---------------------------------------------------------------------------
 *  %[...]
 * ------------------------------------------------------------------------- */

typedef struct
{
    const char* begin;
    const char* end;
    bool        negate;
} charset_t;

/* `format` points just after the '['; returns where the format continues. */
static const char* parse_charset(const char* format, charset_t* set)
{
    set->negate = (*format == '^');
    if (set->negate)
    {
        format++;
    }
    set->begin = format;
    if (*format == ']')
    {
        format++;               /* a ']' right after '[' or '[^' is a member */
    }
    while (*format != '\0' && *format != ']')
    {
        format++;
    }
    set->end = format;
    return *format == ']' ? format + 1 : format;
}

static bool charset_contains(const charset_t* set, int c)
{
    bool found = false;
    for (const char* p = set->begin; p < set->end && !found; p++)
    {
        if (p + 2 < set->end && p[1] == '-')
        {
            found = c >= (uint8_t)p[0] && c <= (uint8_t)p[2];
            p += 2;
        }
        else
        {
            found = c == (uint8_t)*p;
        }
    }
    return found != set->negate;
}

/* ---------------------------------------------------------------------------
 *  The scanner
 * ------------------------------------------------------------------------- */

static int scan(source_t* source, const char* format, va_list* args)
{
    int assigned = 0;
    bool input_ended = false;       /* the input ran out before a conversion */
    bool stop = false;

    while (*format != '\0' && !stop)
    {
        if (is_space(*format))
        {
            skip_space(source);
            format++;
            continue;
        }
        if (*format != '%')
        {
            int c = source_get(source);
            if (c != (uint8_t)*format)
            {
                input_ended = (c == EOF);
                source_unget(source, c);
                stop = true;
            }
            format++;
            continue;
        }
        format++;

        bool suppress = (*format == '*');
        if (suppress)
        {
            format++;
        }
        size_t width = 0;
        while (*format >= '0' && *format <= '9')
        {
            width = width * 10 + (size_t)(*format - '0');
            format++;
        }
        if (width == 0)
        {
            width = SIZE_MAX;
        }
        length_t length = LEN_NONE;
        switch (*format)
        {
            case 'h': format++; if (*format == 'h') { format++; length = LEN_HH; } else { length = LEN_H; } break;
            case 'l': format++; if (*format == 'l') { format++; length = LEN_LL; } else { length = LEN_L; } break;
            case 'j': format++; length = LEN_J; break;
            case 'z': format++; length = LEN_Z; break;
            case 't': format++; length = LEN_T; break;
            case 'L': format++; length = LEN_BIGL; break;
            default: break;
        }

        char conversion = *format;
        if (conversion == '\0')
        {
            break;
        }
        format++;

        if (conversion == '%')
        {
            skip_space(source);
            int c = source_get(source);
            if (c != '%')
            {
                input_ended = (c == EOF);
                source_unget(source, c);
                stop = true;
            }
            continue;
        }
        if (conversion == 'n')
        {
            if (!suppress)
            {
                store_integer(args, length, source->count);
            }
            continue;
        }

        charset_t set = { NULL, NULL, false };
        if (conversion == '[')
        {
            format = parse_charset(format, &set);
        }
        if (conversion != 'c' && conversion != '[')
        {
            if (!skip_space(source))
            {
                input_ended = true;
                stop = true;
                continue;
            }
        }

        switch (conversion)
        {
            case 'd': case 'i': case 'u': case 'o': case 'x': case 'X': case 'p':
            {
                int base = conversion == 'd' || conversion == 'u' ? 10
                         : conversion == 'o' ? 8
                         : conversion == 'i' ? 0 : 16;
                bool negative = false;
                uint64_t value = 0;
                if (!scan_integer(source, base, width, &negative, &value))
                {
                    stop = true;
                    break;
                }
                if (negative)
                {
                    value = (uint64_t)0 - value;
                }
                if (!suppress)
                {
                    if (conversion == 'p')
                    {
                        *va_arg(*args, void**) = (void*)(uintptr_t)value;
                    }
                    else
                    {
                        store_integer(args, length, value);
                    }
                    assigned++;
                }
                break;
            }
            case 'e': case 'E': case 'f': case 'F': case 'g': case 'G':
            {
                real_t value = 0;
                if (!scan_float(source, width, &value))
                {
                    stop = true;
                    break;
                }
                if (!suppress)
                {
                    store_real(args, length, value);
                    assigned++;
                }
                break;
            }
            case 'c':
            {
                size_t wanted = width == SIZE_MAX ? 1 : width;
                char* out = suppress ? NULL : va_arg(*args, char*);
                size_t got = 0;
                while (got < wanted)
                {
                    int c = source_get(source);
                    if (c == EOF)
                    {
                        break;
                    }
                    if (out != NULL)
                    {
                        out[got] = (char)c;
                    }
                    got++;
                }
                if (got < wanted)
                {
                    input_ended = (got == 0);
                    stop = true;
                }
                else if (!suppress)
                {
                    assigned++;
                }
                break;
            }
            case 's':
            case '[':
            {
                char* out = suppress ? NULL : va_arg(*args, char*);
                size_t got = 0;
                int c = source_get(source);
                while (c != EOF && got < width
                       && (conversion == 's' ? !is_space(c) : charset_contains(&set, c)))
                {
                    if (out != NULL)
                    {
                        out[got] = (char)c;
                    }
                    got++;
                    c = source_get(source);
                }
                source_unget(source, c);
                if (got == 0)
                {
                    input_ended = (c == EOF);
                    stop = true;
                    break;
                }
                if (out != NULL)
                {
                    out[got] = '\0';
                    assigned++;
                }
                break;
            }
            default:
                stop = true;
                break;
        }
    }
    return (assigned == 0 && input_ended) ? EOF : assigned;
}

/* ---------------------------------------------------------------------------
 *  Entry points
 * ------------------------------------------------------------------------- */

static int scan_from(const char* text, FILE* stream, const char* format, va_list args)
{
    if (format == NULL || (text == NULL && stream == NULL))
    {
        return EOF;
    }
    source_t source = { text, stream, 0 };
    va_list copy;
    va_copy(copy, args);
    int result = scan(&source, format, &copy);
    va_end(copy);
    return result;
}

int vsscanf ( const char* text, const char* format, va_list args )
{
    return scan_from(text, NULL, format, args);
}

int vfscanf ( FILE* stream, const char* format, va_list args )
{
    return scan_from(NULL, stream, format, args);
}

int vscanf ( const char* format, va_list args )
{
    return scan_from(NULL, stdin, format, args);
}

int sscanf ( const char* text, const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int result = scan_from(text, NULL, format, args);
    va_end(args);
    return result;
}

int fscanf ( FILE* stream, const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int result = scan_from(NULL, stream, format, args);
    va_end(args);
    return result;
}

int scanf ( const char* format, ... )
{
    va_list args;
    va_start(args, format);
    int result = scan_from(NULL, stdin, format, args);
    va_end(args);
    return result;
}
