/*
 * dmlibc_stdlib: memory, environment, process end and integer arithmetic - the SAL
 * (Dmod_Malloc, Dmod_GetEnv, Dmod_Exit) under the names of <stdlib.h>.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdlib.h"

#define MAX_EXIT_HANDLERS   32

/* ---------------------------------------------------------------------------
 *  Memory
 * ------------------------------------------------------------------------- */

static bool is_power_of_two(size_t value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

void* _malloc ( size_t size, const char* allocator )
{
    return Dmod_MallocEx(size, allocator);
}

void* _calloc ( size_t count, size_t size, const char* allocator )
{
    if (size != 0 && count > SIZE_MAX / size)
    {
        return NULL;
    }
    size_t total = count * size;
    uint8_t* memory = Dmod_MallocEx(total, allocator);
    for (size_t i = 0; memory != NULL && i < total; i++)
    {
        memory[i] = 0;
    }
    return memory;
}

void* _realloc ( void* ptr, size_t size, const char* allocator )
{
    if (size == 0)
    {
        Dmod_Free(ptr);
        return NULL;
    }
    return ptr == NULL ? Dmod_MallocEx(size, allocator) : Dmod_ReallocEx(ptr, size, allocator);
}

void free ( void* ptr )
{
    if (ptr != NULL)
    {
        Dmod_Free(ptr);
    }
}

void* _aligned_alloc ( size_t alignment, size_t size, const char* allocator )
{
    return is_power_of_two(alignment) ? Dmod_AlignedMallocEx(size, alignment, allocator) : NULL;
}

int _posix_memalign ( void** result, size_t alignment, size_t size, const char* allocator )
{
    /* The alignment of posix_memalign() is a power of two and a multiple of sizeof(void*). */
    if (result == NULL || !is_power_of_two(alignment) || alignment < sizeof(void*))
    {
        return 22;      /* EINVAL */
    }
    void* memory = Dmod_AlignedMallocEx(size, alignment, allocator);
    if (memory == NULL)
    {
        return 12;      /* ENOMEM */
    }
    *result = memory;
    return 0;
}

/* ---------------------------------------------------------------------------
 *  Environment
 * ------------------------------------------------------------------------- */

char* getenv ( const char* name )
{
    /* The caller must not change the text, as in any libc. */
    return name != NULL ? (char*)Dmod_GetEnv(name) : NULL;
}

int setenv ( const char* name, const char* value, int overwrite )
{
    return (name != NULL && value != NULL) ? Dmod_SetEnv(name, value, overwrite) : -1;
}

int unsetenv ( const char* name )
{
    return name != NULL ? Dmod_Unsetenv(name) : -1;
}

/* ---------------------------------------------------------------------------
 *  The end of a process
 *
 *  The module is one for the whole system, so a handler is kept with the process
 *  that registered it, and only that process runs it.
 * ------------------------------------------------------------------------- */

typedef void (*exit_handler_t)(void);

static struct
{
    Dmod_Pid_t     pid;
    exit_handler_t function;
} g_handlers[MAX_EXIT_HANDLERS];
static int g_handlers_lock = 0;

static void handlers_lock(void)
{
    while (__atomic_exchange_n(&g_handlers_lock, 1, __ATOMIC_ACQUIRE) != 0)
    {
        Dmod_ThreadSleep(1);
    }
}

static void handlers_unlock(void)
{
    __atomic_store_n(&g_handlers_lock, 0, __ATOMIC_RELEASE);
}

int atexit ( void (*function)(void) )
{
    if (function == NULL)
    {
        return -1;
    }
    Dmod_Pid_t pid = Dmod_GetCurrentPid();
    int result = -1;
    handlers_lock();
    for (int i = 0; i < MAX_EXIT_HANDLERS && result != 0; i++)
    {
        if (g_handlers[i].function == NULL)
        {
            g_handlers[i].pid = pid;
            g_handlers[i].function = function;
            result = 0;
        }
    }
    handlers_unlock();
    return result;
}

void _Exit ( int status )
{
    Dmod_Exit(status);
    __builtin_trap();       /* Dmod_Exit() does not return */
}

void exit ( int status )
{
    Dmod_Pid_t pid = Dmod_GetCurrentPid();
    /* The last registered runs first. A handler can register another one, so look again each time. */
    for (int i = MAX_EXIT_HANDLERS - 1; i >= 0; i--)
    {
        exit_handler_t function = NULL;
        handlers_lock();
        if (g_handlers[i].function != NULL && g_handlers[i].pid == pid)
        {
            function = g_handlers[i].function;
            g_handlers[i].function = NULL;
        }
        handlers_unlock();
        if (function != NULL)
        {
            function();
            i = MAX_EXIT_HANDLERS;      /* start over: the handler may have added some */
        }
    }
    _Exit(status);
}

void abort ( void )
{
    _Exit(134);                 /* 128 + SIGABRT, as the shells report it */
}

/* ---------------------------------------------------------------------------
 *  Integer arithmetic
 * ------------------------------------------------------------------------- */

int abs ( int value )
{
    return value < 0 ? -value : value;
}

long labs ( long value )
{
    return value < 0 ? -value : value;
}

long long llabs ( long long value )
{
    return value < 0 ? -value : value;
}

div_t div ( int numerator, int denominator )
{
    div_t result = { numerator / denominator, numerator % denominator };
    return result;
}

ldiv_t ldiv ( long numerator, long denominator )
{
    ldiv_t result = { numerator / denominator, numerator % denominator };
    return result;
}

lldiv_t lldiv ( long long numerator, long long denominator )
{
    lldiv_t result = { numerator / denominator, numerator % denominator };
    return result;
}
