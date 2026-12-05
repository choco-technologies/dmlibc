#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "time.h"

DMOD_TEST_STEP(gmtime_of_a_known_second)
{
    time_t seconds = 1000000000;                /* 2001-09-09 01:46:40 UTC, a Sunday */
    struct tm tm;
    DMOD_TEST_EXPECT_NOT_NULL(gmtime_r(&seconds, &tm));
    DMOD_TEST_EXPECT_EQ(tm.tm_year, 101);
    DMOD_TEST_EXPECT_EQ(tm.tm_mon, 8);
    DMOD_TEST_EXPECT_EQ(tm.tm_mday, 9);
    DMOD_TEST_EXPECT_EQ(tm.tm_hour, 1);
    DMOD_TEST_EXPECT_EQ(tm.tm_min, 46);
    DMOD_TEST_EXPECT_EQ(tm.tm_sec, 40);
    DMOD_TEST_EXPECT_EQ(tm.tm_wday, 0);
    DMOD_TEST_EXPECT_EQ(tm.tm_yday, 251);
}

DMOD_TEST_STEP(timegm_normalises_and_round_trips)
{
    struct tm tm = { 0 };
    tm.tm_year = 70;
    tm.tm_mon = 13;         /* February 1971 */
    tm.tm_mday = 30;        /* ... and the 30th is March 2nd */
    tm.tm_sec = 3700;       /* 1 h 1 m 40 s */
    time_t seconds = timegm(&tm);
    DMOD_TEST_EXPECT_EQ(tm.tm_year, 71);
    DMOD_TEST_EXPECT_EQ(tm.tm_mon, 2);
    DMOD_TEST_EXPECT_EQ(tm.tm_mday, 2);
    DMOD_TEST_EXPECT_EQ(tm.tm_hour, 1);
    DMOD_TEST_EXPECT_EQ(tm.tm_min, 1);
    DMOD_TEST_EXPECT_EQ(tm.tm_sec, 40);
    DMOD_TEST_EXPECT_EQ(seconds, 36720000 + 3700);   /* 1971-03-02 00:00:00 plus 3700 s */
}

DMOD_TEST_STEP(strftime_formats)
{
    time_t seconds = 1000000000;
    struct tm tm;
    char text[64];
    gmtime_r(&seconds, &tm);
    DMOD_TEST_EXPECT_EQ(strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S %a %b %j", &tm), 31);
    DMOD_TEST_EXPECT_EQ(text[0], '2');
    DMOD_TEST_EXPECT_EQ(text[11], '0');
    DMOD_TEST_EXPECT_EQ(text[19], ' ');
    DMOD_TEST_EXPECT_EQ(text[20], 'S');
    DMOD_TEST_EXPECT_EQ(text[29], '5');           /* day 252 of the year */
    DMOD_TEST_EXPECT_EQ(strftime(text, 5, "%Y-%m-%d", &tm), 0);   /* too small */
    DMOD_TEST_EXPECT_EQ(strftime(text, sizeof(text), "%G-W%V-%u", &tm), 10);
    DMOD_TEST_EXPECT_EQ(text[6], '3');                             /* 2001-09-09 is ISO week 36 */
    DMOD_TEST_EXPECT_EQ(text[7], '6');
}

DMOD_TEST_STEP(ctime_is_asctime_of_gmtime)
{
    time_t seconds = 0;
    char text[26];
    DMOD_TEST_EXPECT_NOT_NULL(ctime_r(&seconds, text));
    DMOD_TEST_EXPECT_EQ(text[0], 'T');
    DMOD_TEST_EXPECT_EQ(text[8], ' ');
    DMOD_TEST_EXPECT_EQ(text[9], '1');
    DMOD_TEST_EXPECT_EQ(text[23], '0');
    DMOD_TEST_EXPECT_EQ(text[24], '\n');
}

DMOD_TEST_STEP(monotonic_clock_and_nanosleep)
{
    struct timespec before, after;
    struct timespec pause = { 0, 20 * 1000000L };
    DMOD_TEST_EXPECT_EQ(clock_gettime(CLOCK_MONOTONIC, &before), 0);
    DMOD_TEST_EXPECT_EQ(nanosleep(&pause, NULL), 0);
    DMOD_TEST_EXPECT_EQ(clock_gettime(CLOCK_MONOTONIC, &after), 0);
    long elapsed_ms = (long)(after.tv_sec - before.tv_sec) * 1000 + (after.tv_nsec - before.tv_nsec) / 1000000L;
    DMOD_TEST_EXPECT_TRUE(elapsed_ms >= 15 && elapsed_ms < 500);
}
