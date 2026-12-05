#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "stdio.h"

DMOD_TEST_STEP(snprintf_formats)
{
    char buffer[32];
    int length = snprintf(buffer, sizeof(buffer), "%d-%s", 42, "ok");
    DMOD_TEST_EXPECT_EQ(length, 5);
    DMOD_TEST_EXPECT_EQ(buffer[0], '4');
    DMOD_TEST_EXPECT_EQ(buffer[2], '-');
}

DMOD_TEST_STEP(sscanf_reads_fields)
{
    int number = 0;
    char word[8] = { 0 };
    double real = 0;
    int count = sscanf("  -17 hello 2.5e1", "%d %7s %lf", &number, word, &real);
    DMOD_TEST_EXPECT_EQ(count, 3);
    DMOD_TEST_EXPECT_EQ(number, -17);
    DMOD_TEST_EXPECT_EQ(word[0], 'h');
    DMOD_TEST_EXPECT_TRUE(real > 24.99 && real < 25.01);
}

DMOD_TEST_STEP(sscanf_hex_and_set)
{
    unsigned value = 0;
    char name[8] = { 0 };
    int count = sscanf("0x1F abc;", "%x %[a-c]", &value, name);
    DMOD_TEST_EXPECT_EQ(count, 2);
    DMOD_TEST_EXPECT_EQ(value, 31u);
    DMOD_TEST_EXPECT_EQ(name[2], 'c');
}

DMOD_TEST_STEP(sscanf_end_of_input)
{
    int number = 0;
    DMOD_TEST_EXPECT_EQ(sscanf("", "%d", &number), EOF);
}

DMOD_TEST_STEP(stdout_is_a_stream)
{
    DMOD_TEST_EXPECT_NOT_NULL(stdout);
    DMOD_TEST_EXPECT_TRUE(fputs("dmlibc: stdout works\n", stdout) >= 0);
}
