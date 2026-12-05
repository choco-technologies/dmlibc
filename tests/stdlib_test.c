#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "stdlib.h"
#include "errno.h"
#include "string.h"
#include <limits.h>

static int compare_ints(const void* a, const void* b)
{
    int x = *(const int*)a;
    int y = *(const int*)b;
    return (x > y) - (x < y);
}

static void at_exit_handler(void)
{
    Dmod_Printf("atexit handler ran\n");
}

DMOD_TEST_STEP(atexit_registers)
{
    DMOD_TEST_EXPECT_TRUE(atexit(at_exit_handler) == 0);
    DMOD_TEST_EXPECT_TRUE(atexit(NULL) != 0);
}

DMOD_TEST_STEP(errno_is_set)
{
    errno = 0;
    DMOD_TEST_EXPECT_TRUE(strtol("99999999999999999999999", NULL, 10) == LONG_MAX);
    DMOD_TEST_EXPECT_EQ(errno, ERANGE);
    errno = 0;
    DMOD_TEST_EXPECT_EQ(strtol("42", NULL, 10), 42);
    DMOD_TEST_EXPECT_EQ(errno, 0);                      /* a call that succeeds leaves it alone */
    DMOD_TEST_EXPECT_TRUE(calloc(SIZE_MAX, 2) == NULL);
    DMOD_TEST_EXPECT_EQ(errno, ENOMEM);
    DMOD_TEST_EXPECT_TRUE(aligned_alloc(3, 8) == NULL);
    DMOD_TEST_EXPECT_EQ(errno, EINVAL);
    DMOD_TEST_EXPECT_TRUE(strcmp(strerror(ENOENT), "No such file or directory") == 0);
    DMOD_TEST_EXPECT_TRUE(strcmp(strerror(0), "Success") == 0);
    DMOD_TEST_EXPECT_TRUE(strcmp(strerror(9999), "Unknown error") == 0);
    char small[8];
    DMOD_TEST_EXPECT_EQ(strerror_r(ENOENT, small, sizeof(small)), ERANGE);
    DMOD_TEST_EXPECT_EQ(small[7], '\0');
}

DMOD_TEST_STEP(system_command)
{
    Dmod_Unsetenv("DMOD_SHELL");
    DMOD_TEST_EXPECT_EQ(system(NULL), 0);                   /* no shell */
    errno = 0;
    DMOD_TEST_EXPECT_EQ(system("echo"), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);

    Dmod_SetEnv("DMOD_SHELL", "dmlibc_no_such_shell", 1);
    DMOD_TEST_EXPECT_EQ(system(NULL), 1);
    int status = system("echo");                            /* the module cannot be loaded */
    DMOD_TEST_EXPECT_TRUE(WIFEXITED(status));
    DMOD_TEST_EXPECT_TRUE(WEXITSTATUS(status) != 0);

    Dmod_SetEnv("DMOD_SHELL", "dmlibc_fake_shell", 1);      /* exits with the number after "exit " */
    status = system("echo");
    DMOD_TEST_EXPECT_EQ(status, 0);
    status = system("exit 3");
    DMOD_TEST_EXPECT_TRUE(WIFEXITED(status));
    DMOD_TEST_EXPECT_EQ(WEXITSTATUS(status), 3);
    Dmod_Unsetenv("DMOD_SHELL");
}

DMOD_TEST_STEP(memory_functions)
{
    unsigned char* zeroed = calloc(16, 1);
    DMOD_TEST_EXPECT_NOT_NULL(zeroed);
    DMOD_TEST_EXPECT_EQ(zeroed[0] | zeroed[15], 0);
    zeroed[15] = 7;
    zeroed = realloc(zeroed, 64);
    DMOD_TEST_EXPECT_NOT_NULL(zeroed);
    DMOD_TEST_EXPECT_EQ(zeroed[15], 7);
    free(zeroed);
    DMOD_TEST_EXPECT_TRUE(calloc(SIZE_MAX, 2) == NULL);
}

DMOD_TEST_STEP(integer_conversions)
{
    char* end = NULL;
    DMOD_TEST_EXPECT_EQ(atoi("  -42abc"), -42);
    DMOD_TEST_EXPECT_EQ(strtol("0x1fz", &end, 0), 31);
    DMOD_TEST_EXPECT_EQ(*end, 'z');
    DMOD_TEST_EXPECT_EQ(strtol("077", NULL, 0), 63);
    DMOD_TEST_EXPECT_EQ(strtol("zz", NULL, 36), 1295);
    DMOD_TEST_EXPECT_EQ(strtol("12", &end, 1), 0);                 /* a base that does not exist */
    DMOD_TEST_EXPECT_EQ(strtol("99999999999999999999", NULL, 10), LONG_MAX);
    DMOD_TEST_EXPECT_EQ(strtol("-99999999999999999999", NULL, 10), LONG_MIN);
    DMOD_TEST_EXPECT_TRUE(strtoull("18446744073709551615", NULL, 10) == ULLONG_MAX);
    DMOD_TEST_EXPECT_EQ(strtoul("nothing", &end, 10), 0);
    DMOD_TEST_EXPECT_EQ(*end, 'n');
}

DMOD_TEST_STEP(float_conversions)
{
    char* end = NULL;
    double value = strtod("  -12.5e1xyz", &end);
    DMOD_TEST_EXPECT_TRUE(value > -125.001 && value < -124.999);
    DMOD_TEST_EXPECT_EQ(*end, 'x');
    value = strtod("3.25e", &end);                               /* a lone "e" is not part of the number */
    DMOD_TEST_EXPECT_TRUE(value > 3.2499 && value < 3.2501);
    DMOD_TEST_EXPECT_EQ(*end, 'e');
    DMOD_TEST_EXPECT_TRUE(strtod("-inf", NULL) < -1e300);
    value = strtod("nan", NULL);
    DMOD_TEST_EXPECT_TRUE(value != value);
    DMOD_TEST_EXPECT_TRUE(atof(".5") > 0.4999 && atof(".5") < 0.5001);
    strtod("abc", &end);
    DMOD_TEST_EXPECT_EQ(*end, 'a');
}

DMOD_TEST_STEP(sort_and_search)
{
    int values[] = { 9, 3, 7, 1, 8, 2, 5, 3 };
    qsort(values, 8, sizeof(values[0]), compare_ints);
    for (int i = 1; i < 8; i++)
    {
        DMOD_TEST_EXPECT_TRUE(values[i - 1] <= values[i]);
    }
    int key = 7;
    int* found = bsearch(&key, values, 8, sizeof(values[0]), compare_ints);
    DMOD_TEST_EXPECT_NOT_NULL(found);
    DMOD_TEST_EXPECT_EQ(*found, 7);
    key = 4;
    DMOD_TEST_EXPECT_TRUE(bsearch(&key, values, 8, sizeof(values[0]), compare_ints) == NULL);
}

DMOD_TEST_STEP(system_random_numbers_vary)
{
    /* Without srand() the numbers are the system's: eight equal ones in a row would mean it is stuck. */
    int first = rand();
    bool varies = false;
    for (int i = 0; i < 8; i++)
    {
        varies = varies || rand() != first;
    }
    DMOD_TEST_EXPECT_TRUE(varies);
    DMOD_TEST_EXPECT_TRUE(first >= 0);
    DMOD_TEST_EXPECT_TRUE(arc4random_uniform(10) < 10);
    DMOD_TEST_EXPECT_EQ(arc4random_uniform(1), 0);
    uint8_t bytes[32] = { 0 };
    arc4random_buf(bytes, sizeof(bytes));
    uint8_t all = 0;
    for (size_t i = 0; i < sizeof(bytes); i++)
    {
        all |= bytes[i];
    }
    DMOD_TEST_EXPECT_TRUE(all != 0);
}

DMOD_TEST_STEP(rand_is_repeatable_and_in_range)
{
    srand(42);
    int first = rand();
    int second = rand();
    srand(42);
    DMOD_TEST_EXPECT_EQ(rand(), first);
    DMOD_TEST_EXPECT_EQ(rand(), second);
    DMOD_TEST_EXPECT_TRUE(first >= 0 && second >= 0);
    unsigned seed = 7;
    DMOD_TEST_EXPECT_TRUE(rand_r(&seed) >= 0);
}

DMOD_TEST_STEP(arithmetic_and_environment)
{
    DMOD_TEST_EXPECT_EQ(abs(-5), 5);
    div_t result = div(-7, 2);
    DMOD_TEST_EXPECT_EQ(result.quot, -3);
    DMOD_TEST_EXPECT_EQ(result.rem, -1);
    DMOD_TEST_EXPECT_EQ(setenv("DMLIBC_TEST", "yes", 1), 0);
    DMOD_TEST_EXPECT_NOT_NULL(getenv("DMLIBC_TEST"));
    DMOD_TEST_EXPECT_EQ(getenv("DMLIBC_TEST")[0], 'y');
    DMOD_TEST_EXPECT_EQ(unsetenv("DMLIBC_TEST"), 0);
}
