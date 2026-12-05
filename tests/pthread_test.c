#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "pthread.h"
#include "errno.h"

static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_cond = PTHREAD_COND_INITIALIZER;
static int g_counter = 0;
static int g_ready = 0;
static int g_once_calls = 0;

static void* add_one_thousand(void* arg)
{
    for (int i = 0; i < 1000; i++)
    {
        pthread_mutex_lock(&g_mutex);
        g_counter++;
        pthread_mutex_unlock(&g_mutex);
    }
    return arg;
}

static void* wait_for_ready(void* arg)
{
    pthread_mutex_lock(&g_mutex);
    while (g_ready == 0)
    {
        pthread_cond_wait(&g_cond, &g_mutex);
    }
    pthread_mutex_unlock(&g_mutex);
    return arg;
}

static void once_routine(void)
{
    g_once_calls++;
}

DMOD_TEST_STEP(threads_share_a_mutex_and_return_values)
{
    pthread_t threads[3];
    int tokens[3] = { 10, 20, 30 };
    for (int i = 0; i < 3; i++)
    {
        DMOD_TEST_EXPECT_EQ(pthread_create(&threads[i], NULL, add_one_thousand, &tokens[i]), 0);
    }
    for (int i = 0; i < 3; i++)
    {
        void* result = NULL;
        DMOD_TEST_EXPECT_EQ(pthread_join(threads[i], &result), 0);
        DMOD_TEST_EXPECT_TRUE(result == &tokens[i]);
    }
    DMOD_TEST_EXPECT_EQ(g_counter, 3000);
}

static void* errno_in_thread(void* arg)
{
    int* seen = arg;
    *seen = errno;                  /* a thread starts with 0 */
    errno = ERANGE;
    return NULL;
}

DMOD_TEST_STEP(errno_belongs_to_the_thread)
{
    int seen = -1;
    pthread_t thread;
    errno = EINVAL;
    DMOD_TEST_EXPECT_EQ(pthread_create(&thread, NULL, errno_in_thread, &seen), 0);
    DMOD_TEST_EXPECT_EQ(pthread_join(thread, NULL), 0);
    DMOD_TEST_EXPECT_EQ(seen, 0);
    DMOD_TEST_EXPECT_EQ(errno, EINVAL);     /* what the other thread set did not reach this one */
    errno = 0;
}

DMOD_TEST_STEP(condition_variable_wakes_the_waiter)
{
    pthread_t waiter;
    DMOD_TEST_EXPECT_EQ(pthread_create(&waiter, NULL, wait_for_ready, NULL), 0);
    pthread_mutex_lock(&g_mutex);
    g_ready = 1;
    pthread_cond_broadcast(&g_cond);
    pthread_mutex_unlock(&g_mutex);
    DMOD_TEST_EXPECT_EQ(pthread_join(waiter, NULL), 0);
}

DMOD_TEST_STEP(mutex_types)
{
    pthread_mutexattr_t attr;
    pthread_mutex_t recursive;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_init(&recursive, &attr), 0);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_lock(&recursive), 0);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_lock(&recursive), 0);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_unlock(&recursive), 0);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_unlock(&recursive), 0);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_unlock(&recursive), EPERM);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_destroy(&recursive), 0);

    pthread_mutex_t plain = PTHREAD_MUTEX_INITIALIZER;
    DMOD_TEST_EXPECT_EQ(pthread_mutex_trylock(&plain), 0);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_trylock(&plain), EBUSY);
    DMOD_TEST_EXPECT_EQ(pthread_mutex_unlock(&plain), 0);
}

DMOD_TEST_STEP(once_runs_the_routine_once)
{
    pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, once_routine);
    pthread_once(&once, once_routine);
    DMOD_TEST_EXPECT_EQ(g_once_calls, 1);
}

DMOD_TEST_STEP(rwlock_and_barrier)
{
    pthread_rwlock_t lock = PTHREAD_RWLOCK_INITIALIZER;
    DMOD_TEST_EXPECT_EQ(pthread_rwlock_rdlock(&lock), 0);
    DMOD_TEST_EXPECT_EQ(pthread_rwlock_tryrdlock(&lock), 0);
    DMOD_TEST_EXPECT_EQ(pthread_rwlock_trywrlock(&lock), EBUSY);
    DMOD_TEST_EXPECT_EQ(pthread_rwlock_unlock(&lock), 0);
    DMOD_TEST_EXPECT_EQ(pthread_rwlock_unlock(&lock), 0);
    DMOD_TEST_EXPECT_EQ(pthread_rwlock_trywrlock(&lock), 0);
    DMOD_TEST_EXPECT_EQ(pthread_rwlock_unlock(&lock), 0);

    pthread_barrier_t barrier;
    DMOD_TEST_EXPECT_EQ(pthread_barrier_init(&barrier, NULL, 1), 0);
    DMOD_TEST_EXPECT_EQ(pthread_barrier_wait(&barrier), PTHREAD_BARRIER_SERIAL_THREAD);
    DMOD_TEST_EXPECT_EQ(pthread_barrier_destroy(&barrier), 0);
}
