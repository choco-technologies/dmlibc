#ifndef DMLIBC_TIME_H
#define DMLIBC_TIME_H

/**
 * <time.h> of dmlibc, built on what the system has: Dmod_GetUptime() (the monotonic
 * clock), dmutc (the wall clock and the calendar conversions) and Dmod_ThreadSleep().
 *
 *   dmlibc_time      the clocks and the conversions: time, clock_gettime, nanosleep,
 *                    gmtime, localtime, mktime, timegm, ...
 *   dmlibc_time_fmt  text: strftime, asctime, ctime
 *
 * Differences from a hosted libc worth knowing:
 *  - There are no time zones: localtime() is gmtime(), mktime() is timegm(), %Z is "UTC".
 *  - The wall clock is dmutc: time() and clock_gettime(CLOCK_REALTIME) fail (-1) while no
 *    RTC source is bound to it. The conversions work without it.
 *  - clock() is the uptime in milliseconds (CLOCKS_PER_SEC is 1000), not CPU time.
 *  - Years 1..9999 only (dmutc); the functions return NULL / -1 outside them.
 *  - Not yet here: strptime, tzset and the tz variables, timespec_get, clock_nanosleep.
 */

#include "dmod.h"
#include <stddef.h>
#include <stdint.h>

#include "dmlibc_time_defs.h"
#include "dmlibc_time_fmt_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __DMLIBC_TIME_T_DEFINED
#define __DMLIBC_TIME_T_DEFINED
typedef int64_t time_t;
typedef long    clock_t;
typedef int     clockid_t;
#endif

#define CLOCKS_PER_SEC      1000L
#define CLOCK_REALTIME      0
#define CLOCK_MONOTONIC     1

struct timespec
{
    time_t tv_sec;
    long   tv_nsec;
};

struct tm
{
    int         tm_sec;     /**< 0..60 */
    int         tm_min;
    int         tm_hour;
    int         tm_mday;    /**< 1..31 */
    int         tm_mon;     /**< 0..11 */
    int         tm_year;    /**< years since 1900 */
    int         tm_wday;    /**< 0 = Sunday */
    int         tm_yday;    /**< 0..365 */
    int         tm_isdst;   /**< always 0 */
    long        tm_gmtoff;  /**< always 0 */
    const char* tm_zone;    /**< "UTC" */
};

dmod_dmlibc_time_global_api(1.0, time_t,        time,          ( time_t* result ));
dmod_dmlibc_time_global_api(1.0, clock_t,       clock,         ( void ));
dmod_dmlibc_time_global_api(1.0, double,        difftime,      ( time_t end, time_t begin ));
dmod_dmlibc_time_global_api(1.0, int,           clock_gettime, ( clockid_t clock_id, struct timespec* ts ));
dmod_dmlibc_time_global_api(1.0, int,           clock_getres,  ( clockid_t clock_id, struct timespec* ts ));
dmod_dmlibc_time_global_api(1.0, int,           nanosleep,     ( const struct timespec* request, struct timespec* remaining ));

dmod_dmlibc_time_global_api(1.0, struct tm*,    gmtime_r,      ( const time_t* time, struct tm* result ));
dmod_dmlibc_time_global_api(1.0, struct tm*,    gmtime,        ( const time_t* time ));
dmod_dmlibc_time_global_api(1.0, struct tm*,    localtime_r,   ( const time_t* time, struct tm* result ));
dmod_dmlibc_time_global_api(1.0, struct tm*,    localtime,     ( const time_t* time ));
dmod_dmlibc_time_global_api(1.0, time_t,        timegm,        ( struct tm* tm ));
dmod_dmlibc_time_global_api(1.0, time_t,        mktime,        ( struct tm* tm ));

dmod_dmlibc_time_fmt_global_api(1.0, size_t,    strftime,      ( char* buffer, size_t size, const char* format, const struct tm* tm ));
dmod_dmlibc_time_fmt_global_api(1.0, char*,     asctime_r,     ( const struct tm* tm, char* buffer ));
dmod_dmlibc_time_fmt_global_api(1.0, char*,     asctime,       ( const struct tm* tm ));
dmod_dmlibc_time_fmt_global_api(1.0, char*,     ctime_r,       ( const time_t* time, char* buffer ));
dmod_dmlibc_time_fmt_global_api(1.0, char*,     ctime,         ( const time_t* time ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_TIME_H */
