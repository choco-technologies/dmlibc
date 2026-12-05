/*
 * dmlibc_time_fmt: strftime() and the asctime()/ctime() family, in the "C" locale.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "time.h"

/* Arrays of characters, not of pointers: a module's data is not relocated. */
static const char g_days[7][10] =
    { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char g_months[12][10] =
    { "January", "February", "March", "April", "May", "June",
      "July", "August", "September", "October", "November", "December" };

typedef struct
{
    char*  buffer;
    size_t size;
    size_t length;      /* what was asked to be written, also past the end */
} sink_t;

static void put_char(sink_t* sink, char c)
{
    if (sink->length + 1 < sink->size)
    {
        sink->buffer[sink->length] = c;
    }
    sink->length++;
}

static void put_text(sink_t* sink, const char* text, int limit)
{
    for (int i = 0; text[i] != '\0' && (limit < 0 || i < limit); i++)
    {
        put_char(sink, text[i]);
    }
}

/* A number, at least `width` digits, padded with `pad`. */
static void put_number(sink_t* sink, int64_t value, int width, char pad)
{
    char digits[24];
    int count = 0;
    bool negative = value < 0;
    uint64_t magnitude = negative ? (uint64_t)0 - (uint64_t)value : (uint64_t)value;
    do
    {
        digits[count++] = (char)('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude != 0);
    if (negative)
    {
        digits[count++] = '-';
    }
    for (int i = count; i < width; i++)
    {
        put_char(sink, pad);
    }
    while (count > 0)
    {
        put_char(sink, digits[--count]);
    }
}

/* Week of the year: the first `first_day` (0 Sunday, 1 Monday) starts week 1. */
static int week_of_year(const struct tm* tm, int first_day)
{
    int days_since_first = (tm->tm_wday - first_day + 7) % 7;
    return (tm->tm_yday + 7 - days_since_first) / 7;
}

static bool is_leap(int64_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

/* ISO 8601 week number and the year it belongs to. */
static int iso_week(const struct tm* tm, int64_t* iso_year)
{
    int64_t year = (int64_t)tm->tm_year + 1900;
    int weekday = (tm->tm_wday + 6) % 7;                 /* Monday = 0 */
    int week = (tm->tm_yday - weekday + 10) / 7;         /* with yday counted from 0: + 9 + 1 */
    if (week < 1)
    {
        year--;
        int days_in_previous = is_leap(year) ? 366 : 365;
        week = (tm->tm_yday + days_in_previous - weekday + 10) / 7;
    }
    else if (week == 53)
    {
        int days_in_year = is_leap(year) ? 366 : 365;
        if (tm->tm_yday - weekday + 3 >= days_in_year)   /* its Thursday is already next year's */
        {
            week = 1;
            year++;
        }
    }
    *iso_year = year;
    return week;
}

static void format(sink_t* sink, const char* format, const struct tm* tm);

static void conversion(sink_t* sink, char c, const struct tm* tm)
{
    int hour12 = tm->tm_hour % 12 == 0 ? 12 : tm->tm_hour % 12;
    int64_t iso_year = 0;
    switch (c)
    {
        case 'a': put_text(sink, g_days[(unsigned)tm->tm_wday % 7], 3); break;
        case 'A': put_text(sink, g_days[(unsigned)tm->tm_wday % 7], -1); break;
        case 'b': case 'h': put_text(sink, g_months[(unsigned)tm->tm_mon % 12], 3); break;
        case 'B': put_text(sink, g_months[(unsigned)tm->tm_mon % 12], -1); break;
        case 'c': format(sink, "%a %b %e %H:%M:%S %Y", tm); break;
        case 'C': put_number(sink, ((int64_t)tm->tm_year + 1900) / 100, 2, '0'); break;
        case 'd': put_number(sink, tm->tm_mday, 2, '0'); break;
        case 'D': format(sink, "%m/%d/%y", tm); break;
        case 'e': put_number(sink, tm->tm_mday, 2, ' '); break;
        case 'F': format(sink, "%Y-%m-%d", tm); break;
        case 'g': put_number(sink, (iso_week(tm, &iso_year), iso_year) % 100, 2, '0'); break;
        case 'G': put_number(sink, (iso_week(tm, &iso_year), iso_year), 1, '0'); break;
        case 'H': put_number(sink, tm->tm_hour, 2, '0'); break;
        case 'I': put_number(sink, hour12, 2, '0'); break;
        case 'j': put_number(sink, tm->tm_yday + 1, 3, '0'); break;
        case 'm': put_number(sink, tm->tm_mon + 1, 2, '0'); break;
        case 'M': put_number(sink, tm->tm_min, 2, '0'); break;
        case 'n': put_char(sink, '\n'); break;
        case 'p': put_text(sink, tm->tm_hour < 12 ? "AM" : "PM", -1); break;
        case 'r': format(sink, "%I:%M:%S %p", tm); break;
        case 'R': format(sink, "%H:%M", tm); break;
        case 's':
        {
            struct tm copy = *tm;
            put_number(sink, timegm(&copy), 1, '0');
            break;
        }
        case 'S': put_number(sink, tm->tm_sec, 2, '0'); break;
        case 't': put_char(sink, '\t'); break;
        case 'T': case 'X': format(sink, "%H:%M:%S", tm); break;
        case 'u': put_number(sink, tm->tm_wday == 0 ? 7 : tm->tm_wday, 1, '0'); break;
        case 'U': put_number(sink, week_of_year(tm, 0), 2, '0'); break;
        case 'V': put_number(sink, iso_week(tm, &iso_year), 2, '0'); break;
        case 'w': put_number(sink, tm->tm_wday, 1, '0'); break;
        case 'W': put_number(sink, week_of_year(tm, 1), 2, '0'); break;
        case 'x': format(sink, "%m/%d/%y", tm); break;
        case 'y': put_number(sink, ((int64_t)tm->tm_year + 1900) % 100, 2, '0'); break;
        case 'Y': put_number(sink, (int64_t)tm->tm_year + 1900, 1, '0'); break;
        case 'z': put_text(sink, "+0000", -1); break;
        case 'Z': put_text(sink, tm->tm_zone != NULL ? tm->tm_zone : "UTC", -1); break;
        case '%': put_char(sink, '%'); break;
        default:
            put_char(sink, '%');
            put_char(sink, c);
            break;
    }
}

static void format(sink_t* sink, const char* format, const struct tm* tm)
{
    for (const char* p = format; *p != '\0'; p++)
    {
        if (*p != '%')
        {
            put_char(sink, *p);
            continue;
        }
        p++;
        /* The E and O modifiers choose an alternative locale representation: there is none. */
        if ((*p == 'E' || *p == 'O') && p[1] != '\0')
        {
            p++;
        }
        if (*p == '\0')
        {
            break;
        }
        conversion(sink, *p, tm);
    }
}

size_t strftime ( char* buffer, size_t size, const char* fmt, const struct tm* tm )
{
    if (buffer == NULL || size == 0 || fmt == NULL || tm == NULL)
    {
        return 0;
    }
    sink_t sink = { buffer, size, 0 };
    format(&sink, fmt, tm);
    if (sink.length >= size)
    {
        buffer[0] = '\0';
        return 0;
    }
    buffer[sink.length] = '\0';
    return sink.length;
}

char* asctime_r ( const struct tm* tm, char* buffer )
{
    /* "Thu Jan  1 00:00:00 1970\n" and the NUL: 26 bytes. */
    return (buffer != NULL && strftime(buffer, 26, "%a %b %e %H:%M:%S %Y\n", tm) != 0) ? buffer : NULL;
}

char* asctime ( const struct tm* tm )
{
    static char shared[26];
    return asctime_r(tm, shared);
}

char* ctime_r ( const time_t* time, char* buffer )
{
    struct tm broken;
    return gmtime_r(time, &broken) != NULL ? asctime_r(&broken, buffer) : NULL;
}

char* ctime ( const time_t* time )
{
    static char shared[26];
    return ctime_r(time, shared);
}
