/*
 * dmlibc_pthread_mutex: mutexes and pthread_once.
 *
 * A mutex is a dmosi semaphore (1, 1) plus the owner and a count, which gives
 * trylock, the recursive and errorcheck types and the owner checks that the dmosi
 * mutex has no way to express. The semaphore is created on first use, so
 * PTHREAD_MUTEX_INITIALIZER works.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmosi.h"
#include "pthread.h"

int pthread_mutexattr_init ( pthread_mutexattr_t* attr )
{
    if (attr == NULL)
    {
        return EINVAL;
    }
    attr->type = PTHREAD_MUTEX_DEFAULT;
    return 0;
}

int pthread_mutexattr_destroy ( pthread_mutexattr_t* attr )
{
    return attr != NULL ? 0 : EINVAL;
}

int pthread_mutexattr_settype ( pthread_mutexattr_t* attr, int type )
{
    if (attr == NULL || type < PTHREAD_MUTEX_NORMAL || type > PTHREAD_MUTEX_ERRORCHECK)
    {
        return EINVAL;
    }
    attr->type = type;
    return 0;
}

int pthread_mutexattr_gettype ( const pthread_mutexattr_t* attr, int* type )
{
    if (attr == NULL || type == NULL)
    {
        return EINVAL;
    }
    *type = attr->type;
    return 0;
}

/* Creates the semaphore of a statically initialised mutex; the first caller does it, the others wait. */
static int ensure_ready(pthread_mutex_t* mutex)
{
    int expected = 0;
    if (__atomic_compare_exchange_n(&mutex->state, &expected, 1, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
        mutex->semaphore = dmosi_semaphore_create(1, 1);
        if (mutex->semaphore == NULL)
        {
            __atomic_store_n(&mutex->state, 0, __ATOMIC_RELEASE);
            return ENOMEM;
        }
        __atomic_store_n(&mutex->state, 2, __ATOMIC_RELEASE);
    }
    while (__atomic_load_n(&mutex->state, __ATOMIC_ACQUIRE) == 1)
    {
        dmosi_thread_sleep(1);
    }
    return __atomic_load_n(&mutex->state, __ATOMIC_ACQUIRE) == 2 ? 0 : ENOMEM;
}

int pthread_mutex_init ( pthread_mutex_t* mutex, const pthread_mutexattr_t* attr )
{
    if (mutex == NULL)
    {
        return EINVAL;
    }
    mutex->state = 0;
    mutex->type = attr != NULL ? attr->type : PTHREAD_MUTEX_DEFAULT;
    mutex->semaphore = NULL;
    mutex->owner = NULL;
    mutex->count = 0;
    return ensure_ready(mutex);
}

int pthread_mutex_destroy ( pthread_mutex_t* mutex )
{
    if (mutex == NULL)
    {
        return EINVAL;
    }
    if (mutex->count != 0)
    {
        return EBUSY;
    }
    if (mutex->state == 2)
    {
        dmosi_semaphore_destroy(mutex->semaphore);
    }
    mutex->semaphore = NULL;
    mutex->state = 0;
    return 0;
}

static int take(pthread_mutex_t* mutex, int32_t timeout_ms)
{
    if (mutex == NULL)
    {
        return EINVAL;
    }
    int result = ensure_ready(mutex);
    if (result != 0)
    {
        return result;
    }
    void* self = dmosi_thread_current();
    if (mutex->count != 0 && mutex->owner == self)
    {
        if (mutex->type == PTHREAD_MUTEX_RECURSIVE)
        {
            if (mutex->count == UINT32_MAX)
            {
                return EAGAIN;
            }
            mutex->count++;
            return 0;
        }
        if (mutex->type == PTHREAD_MUTEX_ERRORCHECK)
        {
            return EDEADLK;
        }
    }
    if (dmosi_semaphore_wait(mutex->semaphore, 1, timeout_ms) != 0)
    {
        return timeout_ms == 0 ? EBUSY : EINVAL;
    }
    mutex->owner = self;
    mutex->count = 1;
    return 0;
}

int pthread_mutex_lock ( pthread_mutex_t* mutex )
{
    return take(mutex, -1);
}

int pthread_mutex_trylock ( pthread_mutex_t* mutex )
{
    return take(mutex, 0);
}

int pthread_mutex_unlock ( pthread_mutex_t* mutex )
{
    if (mutex == NULL || mutex->state != 2)
    {
        return EINVAL;
    }
    if (mutex->count == 0)
    {
        return EPERM;
    }
    if (mutex->type != PTHREAD_MUTEX_NORMAL && mutex->owner != dmosi_thread_current())
    {
        return EPERM;
    }
    mutex->count--;
    if (mutex->count == 0)
    {
        mutex->owner = NULL;
        dmosi_semaphore_post(mutex->semaphore, 1);
    }
    return 0;
}

int pthread_once ( pthread_once_t* once, void (*routine)(void) )
{
    if (once == NULL || routine == NULL)
    {
        return EINVAL;
    }
    int expected = 0;
    if (__atomic_compare_exchange_n(&once->state, &expected, 1, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
        routine();
        __atomic_store_n(&once->state, 2, __ATOMIC_RELEASE);
    }
    while (__atomic_load_n(&once->state, __ATOMIC_ACQUIRE) != 2)
    {
        dmosi_thread_sleep(1);
    }
    return 0;
}
