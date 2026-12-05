/*
 * dmlibc_pthread_cond: condition variables, read-write locks and barriers.
 *
 * A condition variable is a dmosi semaphore (0) and a count of the waiters:
 * wait() counts itself in, drops the mutex and takes a unit from the semaphore,
 * signal() hands one unit out per waiter it counts out. A signal that races
 * with a waiter leaving can leave a stray unit behind, which is a spurious
 * wake-up - allowed for pthread_cond_wait().
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmosi.h"
#include "pthread.h"

int pthread_condattr_init ( pthread_condattr_t* attr )
{
    if (attr == NULL)
    {
        return EINVAL;
    }
    attr->unused = 0;
    return 0;
}

int pthread_condattr_destroy ( pthread_condattr_t* attr )
{
    return attr != NULL ? 0 : EINVAL;
}

static int ensure_ready(pthread_cond_t* cond)
{
    int expected = 0;
    if (__atomic_compare_exchange_n(&cond->state, &expected, 1, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
        cond->semaphore = dmosi_semaphore_create(0, INT32_MAX);
        if (cond->semaphore == NULL)
        {
            __atomic_store_n(&cond->state, 0, __ATOMIC_RELEASE);
            return ENOMEM;
        }
        __atomic_store_n(&cond->state, 2, __ATOMIC_RELEASE);
    }
    while (__atomic_load_n(&cond->state, __ATOMIC_ACQUIRE) == 1)
    {
        dmosi_thread_sleep(1);
    }
    return __atomic_load_n(&cond->state, __ATOMIC_ACQUIRE) == 2 ? 0 : ENOMEM;
}

int pthread_cond_init ( pthread_cond_t* cond, const pthread_condattr_t* attr )
{
    (void)attr;
    if (cond == NULL)
    {
        return EINVAL;
    }
    cond->state = 0;
    cond->semaphore = NULL;
    cond->waiting = 0;
    return ensure_ready(cond);
}

int pthread_cond_destroy ( pthread_cond_t* cond )
{
    if (cond == NULL)
    {
        return EINVAL;
    }
    if (cond->waiting != 0)
    {
        return EBUSY;
    }
    if (cond->state == 2)
    {
        dmosi_semaphore_destroy(cond->semaphore);
    }
    cond->semaphore = NULL;
    cond->state = 0;
    return 0;
}

int pthread_cond_wait ( pthread_cond_t* cond, pthread_mutex_t* mutex )
{
    if (cond == NULL || mutex == NULL)
    {
        return EINVAL;
    }
    int result = ensure_ready(cond);
    if (result != 0)
    {
        return result;
    }
    __atomic_add_fetch(&cond->waiting, 1, __ATOMIC_ACQ_REL);
    result = pthread_mutex_unlock(mutex);
    if (result != 0)
    {
        __atomic_sub_fetch(&cond->waiting, 1, __ATOMIC_ACQ_REL);
        return result;
    }
    dmosi_semaphore_wait(cond->semaphore, 1, -1);
    return pthread_mutex_lock(mutex);
}

int pthread_cond_signal ( pthread_cond_t* cond )
{
    if (cond == NULL)
    {
        return EINVAL;
    }
    int waiting = __atomic_load_n(&cond->waiting, __ATOMIC_ACQUIRE);
    while (waiting > 0
           && !__atomic_compare_exchange_n(&cond->waiting, &waiting, waiting - 1, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
    }
    if (waiting > 0)
    {
        dmosi_semaphore_post(cond->semaphore, 1);
    }
    return 0;
}

int pthread_cond_broadcast ( pthread_cond_t* cond )
{
    if (cond == NULL)
    {
        return EINVAL;
    }
    int waiting = __atomic_exchange_n(&cond->waiting, 0, __ATOMIC_ACQ_REL);
    if (waiting > 0)
    {
        dmosi_semaphore_post(cond->semaphore, (uint32_t)waiting);
    }
    return 0;
}

/* ---------------------------------------------------------------------------
 *  Read-write locks: writers wait for the readers, and new readers wait for a waiting writer
 * ------------------------------------------------------------------------- */

int pthread_rwlock_init ( pthread_rwlock_t* lock, const void* attr )
{
    (void)attr;
    if (lock == NULL)
    {
        return EINVAL;
    }
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
    lock->mutex = mutex;
    lock->changed = changed;
    lock->readers = 0;
    lock->writer = 0;
    lock->waiting_writers = 0;
    return 0;
}

int pthread_rwlock_destroy ( pthread_rwlock_t* lock )
{
    if (lock == NULL)
    {
        return EINVAL;
    }
    if (lock->readers != 0 || lock->writer != 0 || lock->waiting_writers != 0)
    {
        return EBUSY;
    }
    pthread_cond_destroy(&lock->changed);
    return pthread_mutex_destroy(&lock->mutex);
}

int pthread_rwlock_rdlock ( pthread_rwlock_t* lock )
{
    if (lock == NULL)
    {
        return EINVAL;
    }
    pthread_mutex_lock(&lock->mutex);
    while (lock->writer != 0 || lock->waiting_writers != 0)
    {
        pthread_cond_wait(&lock->changed, &lock->mutex);
    }
    lock->readers++;
    pthread_mutex_unlock(&lock->mutex);
    return 0;
}

int pthread_rwlock_tryrdlock ( pthread_rwlock_t* lock )
{
    if (lock == NULL)
    {
        return EINVAL;
    }
    pthread_mutex_lock(&lock->mutex);
    int result = (lock->writer != 0 || lock->waiting_writers != 0) ? EBUSY : 0;
    if (result == 0)
    {
        lock->readers++;
    }
    pthread_mutex_unlock(&lock->mutex);
    return result;
}

int pthread_rwlock_wrlock ( pthread_rwlock_t* lock )
{
    if (lock == NULL)
    {
        return EINVAL;
    }
    pthread_mutex_lock(&lock->mutex);
    lock->waiting_writers++;
    while (lock->writer != 0 || lock->readers != 0)
    {
        pthread_cond_wait(&lock->changed, &lock->mutex);
    }
    lock->waiting_writers--;
    lock->writer = 1;
    pthread_mutex_unlock(&lock->mutex);
    return 0;
}

int pthread_rwlock_trywrlock ( pthread_rwlock_t* lock )
{
    if (lock == NULL)
    {
        return EINVAL;
    }
    pthread_mutex_lock(&lock->mutex);
    int result = (lock->writer != 0 || lock->readers != 0) ? EBUSY : 0;
    if (result == 0)
    {
        lock->writer = 1;
    }
    pthread_mutex_unlock(&lock->mutex);
    return result;
}

int pthread_rwlock_unlock ( pthread_rwlock_t* lock )
{
    if (lock == NULL)
    {
        return EINVAL;
    }
    pthread_mutex_lock(&lock->mutex);
    int result = 0;
    if (lock->writer != 0)
    {
        lock->writer = 0;
    }
    else if (lock->readers > 0)
    {
        lock->readers--;
    }
    else
    {
        result = EPERM;
    }
    if (result == 0)
    {
        pthread_cond_broadcast(&lock->changed);
    }
    pthread_mutex_unlock(&lock->mutex);
    return result;
}

/* ---------------------------------------------------------------------------
 *  Barriers
 * ------------------------------------------------------------------------- */

int pthread_barrier_init ( pthread_barrier_t* barrier, const void* attr, unsigned count )
{
    (void)attr;
    if (barrier == NULL || count == 0)
    {
        return EINVAL;
    }
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t released = PTHREAD_COND_INITIALIZER;
    barrier->mutex = mutex;
    barrier->released = released;
    barrier->count = count;
    barrier->waiting = 0;
    barrier->generation = 0;
    return 0;
}

int pthread_barrier_destroy ( pthread_barrier_t* barrier )
{
    if (barrier == NULL)
    {
        return EINVAL;
    }
    if (barrier->waiting != 0)
    {
        return EBUSY;
    }
    pthread_cond_destroy(&barrier->released);
    return pthread_mutex_destroy(&barrier->mutex);
}

int pthread_barrier_wait ( pthread_barrier_t* barrier )
{
    if (barrier == NULL)
    {
        return EINVAL;
    }
    pthread_mutex_lock(&barrier->mutex);
    unsigned generation = barrier->generation;
    int result = 0;
    barrier->waiting++;
    if (barrier->waiting == barrier->count)
    {
        barrier->waiting = 0;
        barrier->generation++;
        pthread_cond_broadcast(&barrier->released);
        result = PTHREAD_BARRIER_SERIAL_THREAD;
    }
    else
    {
        while (generation == barrier->generation)
        {
            pthread_cond_wait(&barrier->released, &barrier->mutex);
        }
    }
    pthread_mutex_unlock(&barrier->mutex);
    return result;
}
