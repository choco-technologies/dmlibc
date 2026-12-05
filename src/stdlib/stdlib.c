/*
 * dmlibc_stdlib: memory, environment, process end and integer arithmetic - the SAL
 * (Dmod_Malloc, Dmod_GetEnv, Dmod_Exit) under the names of <stdlib.h>.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmosi.h"
#include "stdlib.h"
#include "errno.h"


/* ---------------------------------------------------------------------------
 *  Memory
 * ------------------------------------------------------------------------- */

static bool is_power_of_two(size_t value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

/* A failed allocation sets ENOMEM (when size is not 0: malloc(0) may return NULL without an error). */
static void* checked ( void* memory, size_t size )
{
    if (memory == NULL && size != 0)
    {
        errno = ENOMEM;
    }
    return memory;
}

void* _malloc ( size_t size, const void* allocator )
{
    return checked(Dmod_MallocEx(size, allocator), size);
}

void* _calloc ( size_t count, size_t size, const void* allocator )
{
    if (size != 0 && count > SIZE_MAX / size)
    {
        errno = ENOMEM;
        return NULL;
    }
    size_t total = count * size;
    uint8_t* memory = checked(Dmod_MallocEx(total, allocator), total);
    for (size_t i = 0; memory != NULL && i < total; i++)
    {
        memory[i] = 0;
    }
    return memory;
}

void* _realloc ( void* ptr, size_t size, const void* allocator )
{
    if (size == 0)
    {
        Dmod_Free(ptr);
        return NULL;
    }
    return checked(ptr == NULL ? Dmod_MallocEx(size, allocator) : Dmod_ReallocEx(ptr, size, allocator), size);
}

void free ( void* ptr )
{
    if (ptr != NULL)
    {
        Dmod_Free(ptr);
    }
}

void* _aligned_alloc ( size_t alignment, size_t size, const void* allocator )
{
    if (!is_power_of_two(alignment))
    {
        errno = EINVAL;
        return NULL;
    }
    return checked(Dmod_AlignedMallocEx(size, alignment, allocator), size);
}

int _posix_memalign ( void** result, size_t alignment, size_t size, const void* allocator )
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
 *  atexit() is a process exit callback of dmosi: it is run, the last registered first, when the
 *  process ends - by exit(), by returning from main, or when it is killed - and before the
 *  system unloads the module that registered it.
 * ------------------------------------------------------------------------- */

static void run_exit_handler ( dmosi_process_t process, int status, void* arg )
{
    (void)process;
    (void)status;
    void (*function)(void) = (void (*)(void))(uintptr_t)arg;
    function();
}

int atexit ( void (*function)(void) )
{
    dmosi_process_t process = dmosi_process_current();
    if (function == NULL || process == NULL)
    {
        return -1;
    }
    return dmosi_process_register_exit_callback(process, run_exit_handler, (void*)(uintptr_t)function) != NULL ? 0 : -1;
}

void exit ( int status )
{
    Dmod_Exit(status);
    __builtin_trap();       /* Dmod_Exit() does not return */
}

void _Exit ( int status )
{
    exit(status);           /* the exit callbacks run for every process that ends */
}

void abort ( void )
{
    exit(134);              /* 128 + SIGABRT, as the shells report it */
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
