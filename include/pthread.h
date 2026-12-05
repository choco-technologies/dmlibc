#ifndef DMLIBC_PTHREAD_H
#define DMLIBC_PTHREAD_H

/**
 * <pthread.h> of dmlibc, built on dmosi (threads and semaphores).
 *
 *   dmlibc_pthread        threads: pthread_create/join/detach/self/exit, attributes, sched_yield
 *   dmlibc_pthread_mutex  mutexes (normal, recursive, errorcheck), pthread_once
 *   dmlibc_pthread_cond   condition variables, read-write locks, barriers
 *
 * Differences from a hosted pthread worth knowing:
 *  - Functions return the error number (EINVAL, EBUSY, ...) and do not touch errno.
 *    The numbers are the usual (Linux) ones, defined here until <errno.h> exists.
 *  - pthread_mutex_t, pthread_cond_t and the like can be statically initialised;
 *    the dmosi object behind them is created on first use.
 *  - A mutex is built on a dmosi semaphore (so it has trylock and owner checks);
 *    it does not do priority inheritance.
 *  - Not yet here: the timed variants (pthread_mutex_timedlock, pthread_cond_timedwait,
 *    pthread_timedjoin_np - they need <time.h>), thread-specific data (pthread_key_*),
 *    cancellation, signals, process-shared objects, spinlocks.
 *  - pthread_exit() ends the thread with dmosi_thread_kill(): no cleanup handlers run.
 */

#include "dmod.h"
#include <stddef.h>
#include <stdint.h>
#include "sched.h"

#include "dmlibc_pthread_defs.h"
#include "dmlibc_pthread_mutex_defs.h"
#include "dmlibc_pthread_cond_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef EPERM
#define EPERM       1
#endif
#ifndef ESRCH
#define ESRCH       3
#endif
#ifndef EAGAIN
#define EAGAIN      11
#endif
#ifndef ENOMEM
#define ENOMEM      12
#endif
#ifndef EBUSY
#define EBUSY       16
#endif
#ifndef EINVAL
#define EINVAL      22
#endif
#ifndef EDEADLK
#define EDEADLK     35
#endif
#ifndef ETIMEDOUT
#define ETIMEDOUT   110
#endif

/* ---------------------------------------------------------------------------
 *  dmlibc_pthread: threads
 * ------------------------------------------------------------------------- */

#define PTHREAD_CREATE_JOINABLE     0
#define PTHREAD_CREATE_DETACHED     1
#define PTHREAD_STACK_MIN           1024

typedef struct dmlibc_pthread* pthread_t;

typedef struct
{
    size_t  stack_size;     /**< 0 = the default */
    int     detach_state;
    int     priority;       /**< -1 = that of the creating thread */
} pthread_attr_t;

dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_init,           ( pthread_attr_t* attr ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_destroy,        ( pthread_attr_t* attr ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_setstacksize,   ( pthread_attr_t* attr, size_t size ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_getstacksize,   ( const pthread_attr_t* attr, size_t* size ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_setdetachstate, ( pthread_attr_t* attr, int state ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_getdetachstate, ( const pthread_attr_t* attr, int* state ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_setschedparam,  ( pthread_attr_t* attr, const struct sched_param* param ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_attr_getschedparam,  ( const pthread_attr_t* attr, struct sched_param* param ));

dmod_dmlibc_pthread_global_api(1.0, int,       pthread_create, ( pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*), void* arg ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_join,   ( pthread_t thread, void** result ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_detach, ( pthread_t thread ));
dmod_dmlibc_pthread_global_api(1.0, pthread_t, pthread_self,   ( void ));
dmod_dmlibc_pthread_global_api(1.0, int,       pthread_equal,  ( pthread_t a, pthread_t b ));
dmod_dmlibc_pthread_global_api(1.0, void,      pthread_exit,   ( void* result ));

/* ---------------------------------------------------------------------------
 *  dmlibc_pthread_mutex: mutexes and pthread_once
 * ------------------------------------------------------------------------- */

#define PTHREAD_MUTEX_NORMAL        0
#define PTHREAD_MUTEX_RECURSIVE     1
#define PTHREAD_MUTEX_ERRORCHECK    2
#define PTHREAD_MUTEX_DEFAULT       PTHREAD_MUTEX_NORMAL

typedef struct
{
    int      state;     /**< 0 = not created yet, 1 = being created, 2 = ready */
    int      type;
    void*    semaphore;
    void*    owner;
    unsigned count;
} pthread_mutex_t;

typedef struct
{
    int type;
} pthread_mutexattr_t;

#define PTHREAD_MUTEX_INITIALIZER   { 0, PTHREAD_MUTEX_DEFAULT, NULL, NULL, 0 }

typedef struct
{
    int state;          /**< 0 = not run, 1 = running, 2 = done */
} pthread_once_t;

#define PTHREAD_ONCE_INIT           { 0 }

dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutexattr_init,    ( pthread_mutexattr_t* attr ));
dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutexattr_destroy, ( pthread_mutexattr_t* attr ));
dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutexattr_settype, ( pthread_mutexattr_t* attr, int type ));
dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutexattr_gettype, ( const pthread_mutexattr_t* attr, int* type ));

dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutex_init,    ( pthread_mutex_t* mutex, const pthread_mutexattr_t* attr ));
dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutex_destroy, ( pthread_mutex_t* mutex ));
dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutex_lock,    ( pthread_mutex_t* mutex ));
dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutex_trylock, ( pthread_mutex_t* mutex ));
dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_mutex_unlock,  ( pthread_mutex_t* mutex ));

dmod_dmlibc_pthread_mutex_global_api(1.0, int, pthread_once, ( pthread_once_t* once, void (*routine)(void) ));

/* ---------------------------------------------------------------------------
 *  dmlibc_pthread_cond: condition variables, read-write locks, barriers
 * ------------------------------------------------------------------------- */

typedef struct
{
    int   state;
    void* semaphore;
    int   waiting;
} pthread_cond_t;

typedef struct
{
    int unused;
} pthread_condattr_t;

#define PTHREAD_COND_INITIALIZER    { 0, NULL, 0 }

typedef struct
{
    pthread_mutex_t mutex;
    pthread_cond_t  changed;
    int             readers;
    int             writer;
    int             waiting_writers;
} pthread_rwlock_t;

#define PTHREAD_RWLOCK_INITIALIZER  { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, 0, 0, 0 }

typedef struct
{
    pthread_mutex_t mutex;
    pthread_cond_t  released;
    unsigned        count;
    unsigned        waiting;
    unsigned        generation;
} pthread_barrier_t;

#define PTHREAD_BARRIER_SERIAL_THREAD   (-1)

dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_condattr_init,    ( pthread_condattr_t* attr ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_condattr_destroy, ( pthread_condattr_t* attr ));

dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_cond_init,      ( pthread_cond_t* cond, const pthread_condattr_t* attr ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_cond_destroy,   ( pthread_cond_t* cond ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_cond_wait,      ( pthread_cond_t* cond, pthread_mutex_t* mutex ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_cond_signal,    ( pthread_cond_t* cond ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_cond_broadcast, ( pthread_cond_t* cond ));

dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_rwlock_init,      ( pthread_rwlock_t* lock, const void* attr ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_rwlock_destroy,   ( pthread_rwlock_t* lock ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_rwlock_rdlock,    ( pthread_rwlock_t* lock ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_rwlock_tryrdlock, ( pthread_rwlock_t* lock ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_rwlock_wrlock,    ( pthread_rwlock_t* lock ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_rwlock_trywrlock, ( pthread_rwlock_t* lock ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_rwlock_unlock,    ( pthread_rwlock_t* lock ));

dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_barrier_init,    ( pthread_barrier_t* barrier, const void* attr, unsigned count ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_barrier_destroy, ( pthread_barrier_t* barrier ));
dmod_dmlibc_pthread_cond_global_api(1.0, int, pthread_barrier_wait,    ( pthread_barrier_t* barrier ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_PTHREAD_H */
