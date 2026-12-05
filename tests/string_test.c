#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "stdlib.h"
#include "string.h"

/* The compiler itself calls memcpy and memset for these: dmod's, linked into the module. */
struct big { char text[200]; int numbers[20]; };

static struct big make_big(char fill)
{
    struct big value;
    memset(&value, fill, sizeof(value));
    return value;
}

DMOD_TEST_STEP(compiler_generated_calls)
{
    struct big a = make_big('x');
    struct big b = a;
    struct big c = {0};
    DMOD_TEST_EXPECT_EQ(memcmp(&a, &b, sizeof(a)), 0);
    DMOD_TEST_EXPECT_TRUE(memcmp(&a, &c, sizeof(a)) != 0);
    DMOD_TEST_EXPECT_TRUE(memchr(&b, 'x', sizeof(b)) == &b);    /* memchr is dmlibc's */
}

DMOD_TEST_STEP(memory_functions)
{
    uint8_t source[64];
    uint8_t destination[64];
    for (int i = 0; i < 64; i++)
    {
        source[i] = (uint8_t)i;
    }
    memset(destination, 0xAA, sizeof(destination));
    memcpy(destination + 1, source, 40);                    /* an odd address: no word fast path */
    DMOD_TEST_EXPECT_EQ(destination[0], 0xAA);
    DMOD_TEST_EXPECT_EQ(destination[40], 39);
    DMOD_TEST_EXPECT_EQ(destination[41], 0xAA);
    DMOD_TEST_EXPECT_EQ(memcmp(destination + 1, source, 40), 0);
    DMOD_TEST_EXPECT_TRUE(memcmp(source, source + 1, 4) < 0);

    memmove(source + 4, source, 20);                        /* overlapping, forward */
    DMOD_TEST_EXPECT_EQ(source[4], 0);
    DMOD_TEST_EXPECT_EQ(source[23], 19);
    memmove(source, source + 4, 20);                        /* overlapping, backward */
    DMOD_TEST_EXPECT_EQ(source[19], 19);

    uint32_t aligned[32];
    memset(aligned, 0x5A, sizeof(aligned));
    DMOD_TEST_EXPECT_TRUE(aligned[31] == 0x5A5A5A5Au);
    DMOD_TEST_EXPECT_TRUE(memchr(source, 7, 64) == source + 7);
    DMOD_TEST_EXPECT_TRUE(memchr(source, 200, 64) == NULL);
    DMOD_TEST_EXPECT_TRUE(memrchr(destination, 0xAA, 64) == destination + 63);
}

DMOD_TEST_STEP(string_basics)
{
    char buffer[32];
    DMOD_TEST_EXPECT_EQ(strlen("hello"), 5);
    DMOD_TEST_EXPECT_EQ(strnlen("hello", 3), 3);
    DMOD_TEST_EXPECT_TRUE(strcmp("abc", "abd") < 0);
    DMOD_TEST_EXPECT_TRUE(strcmp("abc", "ab") > 0);
    DMOD_TEST_EXPECT_EQ(strcmp("same", "same"), 0);
    DMOD_TEST_EXPECT_EQ(strncmp("abcdef", "abcxyz", 3), 0);
    DMOD_TEST_EXPECT_TRUE(strcmp("\xff", "a") > 0);          /* unsigned comparison */
    strcpy(buffer, "foo");
    strcat(buffer, "bar");
    strncat(buffer, "bazqux", 3);
    DMOD_TEST_EXPECT_EQ(strcmp(buffer, "foobarbaz"), 0);
    strncpy(buffer, "xy", 5);
    DMOD_TEST_EXPECT_EQ(buffer[4], '\0');
    DMOD_TEST_EXPECT_EQ(strlcpy(buffer, "truncated", 4), 9);
    DMOD_TEST_EXPECT_EQ(strcmp(buffer, "tru"), 0);
    DMOD_TEST_EXPECT_EQ(strlcat(buffer, "ly", 6), 5);
    DMOD_TEST_EXPECT_EQ(strcmp(buffer, "truly"), 0);
    DMOD_TEST_EXPECT_EQ(strchr("a/b/c", '/') - "a/b/c", 1);
    DMOD_TEST_EXPECT_EQ(strrchr("a/b/c", '/') - "a/b/c", 3);
    DMOD_TEST_EXPECT_TRUE(strchr("abc", 'z') == NULL);
    DMOD_TEST_EXPECT_NOT_NULL(strchr("abc", '\0'));
    char* copy = strdup("copy");
    DMOD_TEST_EXPECT_EQ(strcmp(copy, "copy"), 0);
    free(copy);
    copy = strndup("truncate", 5);
    DMOD_TEST_EXPECT_EQ(strcmp(copy, "trunc"), 0);
    free(copy);
}

DMOD_TEST_STEP(searching)
{
    const char* text = "the quick brown fox";
    DMOD_TEST_EXPECT_EQ(strstr(text, "quick") - text, 4);
    DMOD_TEST_EXPECT_EQ(strstr(text, "") - text, 0);
    DMOD_TEST_EXPECT_TRUE(strstr(text, "slow") == NULL);
    DMOD_TEST_EXPECT_EQ(strcasestr(text, "BROWN") - text, 10);
    DMOD_TEST_EXPECT_EQ(strcasecmp("HeLLo", "hello"), 0);
    DMOD_TEST_EXPECT_TRUE(strncasecmp("abcX", "ABCy", 3) == 0);
    DMOD_TEST_EXPECT_EQ(strspn("aabbcc", "ab"), 4);
    DMOD_TEST_EXPECT_EQ(strcspn("abc,def", ","), 3);
    DMOD_TEST_EXPECT_EQ(strpbrk("abc,def", ";,") - "abc,def", 3);
}

DMOD_TEST_STEP(tokenizing)
{
    char line[] = ",,alpha,,beta;gamma,";
    char* save = NULL;
    char* token = strtok_r(line, ",;", &save);
    DMOD_TEST_EXPECT_EQ(strcmp(token, "alpha"), 0);
    token = strtok_r(NULL, ",;", &save);
    DMOD_TEST_EXPECT_EQ(strcmp(token, "beta"), 0);
    token = strtok_r(NULL, ",;", &save);
    DMOD_TEST_EXPECT_EQ(strcmp(token, "gamma"), 0);
    DMOD_TEST_EXPECT_TRUE(strtok_r(NULL, ",;", &save) == NULL);

    char fields[] = "a,,b";
    char* position = fields;
    DMOD_TEST_EXPECT_EQ(strcmp(strsep(&position, ","), "a"), 0);
    DMOD_TEST_EXPECT_EQ(strlen(strsep(&position, ",")), 0);   /* strsep keeps the empty field */
    DMOD_TEST_EXPECT_EQ(strcmp(strsep(&position, ","), "b"), 0);
    DMOD_TEST_EXPECT_TRUE(strsep(&position, ",") == NULL);

    char again[] = "x y";
    DMOD_TEST_EXPECT_EQ(strcmp(strtok(again, " "), "x"), 0);
    DMOD_TEST_EXPECT_EQ(strcmp(strtok(NULL, " "), "y"), 0);
}
