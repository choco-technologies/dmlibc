#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "ctype.h"

DMOD_TEST_STEP(classes_of_ascii)
{
    int digits = 0, uppers = 0, lowers = 0, spaces = 0, puncts = 0, xdigits = 0, controls = 0;
    for (int c = 0; c < 128; c++)
    {
        digits += isdigit(c) != 0;
        uppers += isupper(c) != 0;
        lowers += islower(c) != 0;
        spaces += isspace(c) != 0;
        puncts += ispunct(c) != 0;
        xdigits += isxdigit(c) != 0;
        controls += iscntrl(c) != 0;
        DMOD_TEST_EXPECT_EQ(isalnum(c) != 0, isalpha(c) != 0 || isdigit(c) != 0);
        DMOD_TEST_EXPECT_EQ(isprint(c) != 0, isgraph(c) != 0 || c == ' ');
    }
    DMOD_TEST_EXPECT_EQ(digits, 10);
    DMOD_TEST_EXPECT_EQ(uppers, 26);
    DMOD_TEST_EXPECT_EQ(lowers, 26);
    DMOD_TEST_EXPECT_EQ(spaces, 6);         /* space \t \n \v \f \r */
    DMOD_TEST_EXPECT_EQ(puncts, 32);
    DMOD_TEST_EXPECT_EQ(xdigits, 22);
    DMOD_TEST_EXPECT_EQ(controls, 33);      /* 0..31 and DEL */
    DMOD_TEST_EXPECT_TRUE(isblank(' ') && isblank('\t') && !isblank('\n'));
}

DMOD_TEST_STEP(outside_ascii_and_eof)
{
    DMOD_TEST_EXPECT_EQ(isalpha(-1), 0);                /* EOF */
    DMOD_TEST_EXPECT_EQ(isspace(0xA0), 0);
    DMOD_TEST_EXPECT_EQ(isalnum(200), 0);
    DMOD_TEST_EXPECT_EQ(toupper(200), 200);
    DMOD_TEST_EXPECT_EQ(tolower(-1), -1);
}

DMOD_TEST_STEP(case_conversion)
{
    DMOD_TEST_EXPECT_EQ(toupper('a'), 'A');
    DMOD_TEST_EXPECT_EQ(toupper('Z'), 'Z');
    DMOD_TEST_EXPECT_EQ(toupper('5'), '5');
    DMOD_TEST_EXPECT_EQ(tolower('Q'), 'q');
    DMOD_TEST_EXPECT_EQ(tolower('q'), 'q');
    DMOD_TEST_EXPECT_EQ(toascii(0x1E1), 0x61);
}
