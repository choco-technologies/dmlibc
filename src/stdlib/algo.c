/*
 * dmlibc_stdlib_algo: rand(), qsort() and bsearch().
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmosi.h"
#include "stdlib.h"

/* ---------------------------------------------------------------------------
 *  rand
 *
 *  The numbers come from the system's generator (dmosi_rand32(), seeded by the platform),
 *  unless the program asks for a repeatable sequence with srand(): then rand() is a
 *  xorshift32 started from that seed, as the standard has it. One state for the whole system.
 * ------------------------------------------------------------------------- */

static uint32_t g_state = 0;
static int g_seeded = 0;

static uint32_t step(uint32_t x)
{
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

void srand ( unsigned seed )
{
    /* Zero is the one state xorshift never leaves. */
    __atomic_store_n(&g_state, seed != 0 ? seed : 0x9e3779b9u, __ATOMIC_RELAXED);
    __atomic_store_n(&g_seeded, 1, __ATOMIC_RELEASE);
}

int rand ( void )
{
    if (__atomic_load_n(&g_seeded, __ATOMIC_ACQUIRE) == 0)
    {
        return (int)(dmosi_rand32() >> 1);      /* 31 bits: 0..RAND_MAX */
    }
    uint32_t state = __atomic_load_n(&g_state, __ATOMIC_RELAXED);
    uint32_t next;
    do
    {
        next = step(state);
    } while (!__atomic_compare_exchange_n(&g_state, &state, next, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED));
    return (int)(next >> 1);
}

long random ( void )
{
    return rand();
}

void srandom ( unsigned seed )
{
    srand(seed);
}

int rand_r ( unsigned* seed )
{
    if (seed == NULL)
    {
        return 0;
    }
    uint32_t next = step(*seed != 0 ? *seed : 0x9e3779b9u);
    *seed = next;
    return (int)(next >> 1);
}

uint32_t arc4random ( void )
{
    return dmosi_rand32();
}

void arc4random_buf ( void* buffer, size_t size )
{
    if (buffer != NULL)
    {
        dmosi_rand_bytes(buffer, size);
    }
}

uint32_t arc4random_uniform ( uint32_t upper_bound )
{
    if (upper_bound < 2)
    {
        return 0;
    }
    /* Throw away the values below 2^32 mod bound, so that every result is equally likely. */
    uint32_t minimum = (uint32_t)(0u - upper_bound) % upper_bound;
    uint32_t value = dmosi_rand32();
    while (value < minimum)
    {
        value = dmosi_rand32();
    }
    return value % upper_bound;
}

/* ---------------------------------------------------------------------------
 *  qsort: heapsort - no recursion, no allocation, n log n whatever the input
 * ------------------------------------------------------------------------- */

typedef int (*compare_t)(const void*, const void*);

static void swap_elements(uint8_t* a, uint8_t* b, size_t size)
{
    for (size_t i = 0; i < size; i++)
    {
        uint8_t t = a[i];
        a[i] = b[i];
        b[i] = t;
    }
}

static void sift_down(uint8_t* base, size_t size, size_t root, size_t count, compare_t compare)
{
    size_t child = 2 * root + 1;
    while (child < count)
    {
        if (child + 1 < count && compare(base + child * size, base + (child + 1) * size) < 0)
        {
            child++;
        }
        if (compare(base + root * size, base + child * size) >= 0)
        {
            break;
        }
        swap_elements(base + root * size, base + child * size, size);
        root = child;
        child = 2 * root + 1;
    }
}

void qsort ( void* base, size_t count, size_t size, compare_t compare )
{
    if (base == NULL || compare == NULL || size == 0 || count < 2)
    {
        return;
    }
    uint8_t* bytes = base;
    for (size_t i = count / 2; i > 0; i--)
    {
        sift_down(bytes, size, i - 1, count, compare);
    }
    for (size_t end = count - 1; end > 0; end--)
    {
        swap_elements(bytes, bytes + end * size, size);
        sift_down(bytes, size, 0, end, compare);
    }
}

void* bsearch ( const void* key, const void* base, size_t count, size_t size, compare_t compare )
{
    const uint8_t* bytes = base;
    size_t low = 0;
    size_t high = count;
    while (base != NULL && compare != NULL && low < high)
    {
        size_t middle = low + (high - low) / 2;
        int order = compare(key, bytes + middle * size);
        if (order == 0)
        {
            return (void*)(bytes + middle * size);
        }
        if (order < 0)
        {
            high = middle;
        }
        else
        {
            low = middle + 1;
        }
    }
    return NULL;
}
