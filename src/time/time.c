/*
 * dmlibc_time: the clocks and the calendar conversions.
 *
 * Nothing is computed here that the system already does: the monotonic clock is
 * Dmod_GetUptime(), the wall clock and the conversions between seconds and the
 * Gregorian calendar are dmutc, sleeping is Dmod_ThreadSleep(). What is left is the
 * shape of <time.h>: struct tm, normalisation for mktime() and the "C" locale.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmutc.h"
#include "time.h"

#define SECONDS_PER_DAY     86400

static const char g_utc[] = "UTC";

/* ---------------------------------------------------------------------------
 *  Clocks
 * ------------------------------------------------------------------------- */

time_t time ( time_t* result )
{
    dmutc_time_t now;
    time_t seconds = -1;
    if (dmutc_get(&now) == 0)
    {
        seconds = now.seconds;
    }
    if (result != NULL)
    {
        *result = seconds;
    }
    return seconds;
}

clock_t clock ( void )
{
    return (clock_t)Dmod_GetUptime();
}

double difftime ( time_t end, time_t begin )
{
    return (double)(end - begin);
}

int clock_gettime ( clockid_t clock_id, struct timespec* ts )
{
    if (ts == NULL)
    {
        return -1;
    }
    if (clock_id == CLOCK_REALTIME)
    {
        dmutc_time_t now;
        if (dmutc_get(&now) != 0)
        {
            return -1;
        }
        ts->tv_sec = now.seconds;
        ts->tv_nsec = (long)now.nanosecond;
        return 0;
    }
    if (clock_id == CLOCK_MONOTONIC)
    {
        uint64_t milliseconds = Dmod_GetUptime();
        ts->tv_sec = (time_t)(milliseconds / 1000);
        ts->tv_nsec = (long)(milliseconds % 1000) * 1000000L;
        return 0;
    }
    return -1;
}

int clock_getres ( clockid_t clock_id, struct timespec* ts )
{
    uint64_t nanoseconds = 1000000;     /* the uptime counts milliseconds */
    if (clock_id == CLOCK_REALTIME)
    {
        dmutc_status_t status;
        if (dmutc_status(&status) != 0)
        {
            return -1;
        }
        nanoseconds = status.resolution_ns;
    }
    else if (clock_id != CLOCK_MONOTONIC)
    {
        return -1;
    }
    if (ts != NULL)
    {
        ts->tv_sec = (time_t)(nanoseconds / 1000000000u);
        ts->tv_nsec = (long)(nanoseconds % 1000000000u);
    }
    return 0;
}

int nanosleep ( const struct timespec* request, struct timespec* remaining )
{
    if (request == NULL || request->tv_sec < 0 || request->tv_nsec < 0 || request->tv_nsec >= 1000000000L)
    {
        return -1;
    }
    /* The sleep has a millisecond resolution: round up, so it is never shorter than asked. */
    uint64_t milliseconds = (uint64_t)request->tv_sec * 1000u + (uint64_t)(request->tv_nsec + 999999L) / 1000000u;
    while (milliseconds > UINT32_MAX)
    {
        Dmod_ThreadSleep(UINT32_MAX);
        milliseconds -= UINT32_MAX;
    }
    Dmod_ThreadSleep((uint32_t)milliseconds);
    if (remaining != NULL)
    {
        remaining->tv_sec = 0;
        remaining->tv_nsec = 0;
    }
    return 0;
}

/* ---------------------------------------------------------------------------
 *  Conversions
 * ------------------------------------------------------------------------- */

static bool is_leap(int64_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int days_before_month(int64_t year, int month)
{
    static const short before[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    return before[month] + ((month > 1 && is_leap(year)) ? 1 : 0);
}

struct tm* gmtime_r ( const time_t* time, struct tm* result )
{
    if (time == NULL || result == NULL)
    {
        return NULL;
    }
    dmutc_time_t utc = { *time, 0, 0 };
    dmutc_calendar_t calendar;
    if (dmutc_to_calendar(&utc, &calendar) != 0)
    {
        return NULL;
    }
    result->tm_sec = calendar.second;
    result->tm_min = calendar.minute;
    result->tm_hour = calendar.hour;
    result->tm_mday = calendar.day;
    result->tm_mon = calendar.month - 1;
    result->tm_year = calendar.year - 1900;
    result->tm_wday = calendar.weekday % 7;     /* dmutc: Monday = 1 .. Sunday = 7 */
    result->tm_yday = days_before_month(calendar.year, calendar.month - 1) + calendar.day - 1;
    result->tm_isdst = 0;
    result->tm_gmtoff = 0;
    result->tm_zone = g_utc;
    return result;
}

struct tm* gmtime ( const time_t* time )
{
    static struct tm shared;
    return gmtime_r(time, &shared);
}

struct tm* localtime_r ( const time_t* time, struct tm* result )
{
    return gmtime_r(time, result);
}

struct tm* localtime ( const time_t* time )
{
    return gmtime(time);
}

time_t timegm ( struct tm* tm )
{
    if (tm == NULL)
    {
        return -1;
    }
    /* Bring the month into 0..11 first: dmutc takes a calendar, not an overflowing one. */
    int64_t year = (int64_t)tm->tm_year + 1900 + tm->tm_mon / 12;
    int month = tm->tm_mon % 12;
    if (month < 0)
    {
        month += 12;
        year--;
    }
    if (year < 1 || year > 9999)
    {
        return -1;
    }
    dmutc_calendar_t first = { (int32_t)year, (uint8_t)(month + 1), 1, 0, 0, 0, 0, 0, 0 };
    dmutc_time_t start;
    if (dmutc_from_calendar(&first, &start) != 0)
    {
        return -1;
    }
    /* The rest (day, hour, ... possibly out of range) is plain arithmetic. */
    time_t seconds = start.seconds
                   + ((time_t)tm->tm_mday - 1) * SECONDS_PER_DAY
                   + (time_t)tm->tm_hour * 3600
                   + (time_t)tm->tm_min * 60
                   + (time_t)tm->tm_sec;
    if (gmtime_r(&seconds, tm) == NULL)
    {
        return -1;
    }
    return seconds;
}

time_t mktime ( struct tm* tm )
{
    return timegm(tm);
}
