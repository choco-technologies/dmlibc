/*
 * dmlibc_pthread: threads on dmosi.
 *
 * dmosi has no return value, no detach and no thread-specific data, so every
 * thread made here carries a small control block: the start routine, its result
 * and a state that decides who frees the block (the joiner, or the thread itself
 * when it is detached). A list of the blocks lets pthread_self() find the one of
 * the calling thread; a thread that dmosi started without us gets a block on first use.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmlibc_alloc.h"
#include "dmosi.h"
#include "pthread.h"

#define DEFAULT_STACK_SIZE  4096

/* state: who owns the block */
#define STATE_RUNNING       0   /* joinable, still running */
#define STATE_DETACHED      1   /* running, nobody will join */
#define STATE_FINISHED      2   /* joinable, done: the joiner frees it */
#define STATE_FOREIGN       3   /* not made by pthread_create: lives forever */

struct dmlibc_pthread
{
    struct dmlibc_pthread* next;
    dmosi_thread_t         thread;
    void*                  (*start)(void*);
    void*                  argument;
    void*                  result;
    int                    state;
};

static struct dmlibc_pthread* g_threads = NULL;
static int g_lock = 0;

static void list_lock(void)
{
    while (__atomic_exchange_n(&g_lock, 1, __ATOMIC_ACQUIRE) != 0)
    {
        dmosi_thread_sleep(1);
    }
}

static void list_unlock(void)
{
    __atomic_store_n(&g_lock, 0, __ATOMIC_RELEASE);
}

static void list_remove(struct dmlibc_pthread* block)
{
    list_lock();
    for (struct dmlibc_pthread** link = &g_threads; *link != NULL; link = &(*link)->next)
    {
        if (*link == block)
        {
            *link = block->next;
            break;
        }
    }
    list_unlock();
}

static void block_free(struct dmlibc_pthread* block)
{
    list_remove(block);
    Dmod_Free(block);
}

/* The thread is over: hand the block to the joiner, or free it when nobody will join. */
static void finish(struct dmlibc_pthread* block)
{
    int expected = STATE_RUNNING;
    if (!__atomic_compare_exchange_n(&block->state, &expected, STATE_FINISHED, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
        block_free(block);
    }
}

static void thread_entry(void* argument)
{
    struct dmlibc_pthread* block = argument;
    /* pthread_create() stores the dmosi handle once dmosi_thread_create() returns. */
    while (__atomic_load_n(&block->thread, __ATOMIC_ACQUIRE) == NULL)
    {
        dmosi_thread_sleep(1);
    }
    block->result = block->start(block->argument);
    finish(block);
}

/* ---------------------------------------------------------------------------
 *  Attributes
 * ------------------------------------------------------------------------- */

int pthread_attr_init ( pthread_attr_t* attr )
{
    if (attr == NULL)
    {
        return EINVAL;
    }
    attr->stack_size = 0;
    attr->detach_state = PTHREAD_CREATE_JOINABLE;
    attr->priority = -1;
    return 0;
}

int pthread_attr_destroy ( pthread_attr_t* attr )
{
    return attr != NULL ? 0 : EINVAL;
}

int pthread_attr_setstacksize ( pthread_attr_t* attr, size_t size )
{
    if (attr == NULL || size < PTHREAD_STACK_MIN)
    {
        return EINVAL;
    }
    attr->stack_size = size;
    return 0;
}

int pthread_attr_getstacksize ( const pthread_attr_t* attr, size_t* size )
{
    if (attr == NULL || size == NULL)
    {
        return EINVAL;
    }
    *size = attr->stack_size != 0 ? attr->stack_size : DEFAULT_STACK_SIZE;
    return 0;
}

int pthread_attr_setdetachstate ( pthread_attr_t* attr, int state )
{
    if (attr == NULL || (state != PTHREAD_CREATE_JOINABLE && state != PTHREAD_CREATE_DETACHED))
    {
        return EINVAL;
    }
    attr->detach_state = state;
    return 0;
}

int pthread_attr_getdetachstate ( const pthread_attr_t* attr, int* state )
{
    if (attr == NULL || state == NULL)
    {
        return EINVAL;
    }
    *state = attr->detach_state;
    return 0;
}

int pthread_attr_setschedparam ( pthread_attr_t* attr, const struct sched_param* param )
{
    if (attr == NULL || param == NULL)
    {
        return EINVAL;
    }
    attr->priority = param->sched_priority;
    return 0;
}

int pthread_attr_getschedparam ( const pthread_attr_t* attr, struct sched_param* param )
{
    if (attr == NULL || param == NULL)
    {
        return EINVAL;
    }
    param->sched_priority = attr->priority >= 0 ? attr->priority : dmosi_thread_get_priority(dmosi_thread_current());
    return 0;
}

/* ---------------------------------------------------------------------------
 *  Threads
 * ------------------------------------------------------------------------- */

int pthread_create ( pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*), void* arg )
{
    if (thread == NULL || start == NULL)
    {
        return EINVAL;
    }
    size_t stack_size = DEFAULT_STACK_SIZE;
    int priority = dmosi_thread_get_priority(dmosi_thread_current());
    bool detached = false;
    if (attr != NULL)
    {
        stack_size = attr->stack_size != 0 ? attr->stack_size : DEFAULT_STACK_SIZE;
        priority = attr->priority >= 0 ? attr->priority : priority;
        detached = attr->detach_state == PTHREAD_CREATE_DETACHED;
    }

    struct dmlibc_pthread* block = dmlibc_malloc(sizeof(*block));
    if (block == NULL)
    {
        return ENOMEM;
    }
    block->thread = NULL;
    block->start = start;
    block->argument = arg;
    block->result = NULL;
    block->state = detached ? STATE_DETACHED : STATE_RUNNING;

    list_lock();
    block->next = g_threads;
    g_threads = block;
    list_unlock();

    dmosi_thread_t created = dmosi_thread_create(thread_entry, block, priority, stack_size, "pthread", NULL);
    if (created == NULL)
    {
        block_free(block);
        return EAGAIN;
    }
    /* The block can be gone by now if the thread was detached and has already ended. */
    *thread = block;
    __atomic_store_n(&block->thread, created, __ATOMIC_RELEASE);
    return 0;
}

int pthread_join ( pthread_t thread, void** result )
{
    if (thread == NULL || thread->state == STATE_DETACHED || thread->state == STATE_FOREIGN)
    {
        return EINVAL;
    }
    if (thread == pthread_self())
    {
        return EDEADLK;
    }
    dmosi_thread_t handle = thread->thread;
    if (dmosi_thread_join(handle) != 0)
    {
        return ESRCH;
    }
    if (result != NULL)
    {
        *result = thread->result;
    }
    dmosi_thread_destroy(handle);
    block_free(thread);
    return 0;
}

int pthread_detach ( pthread_t thread )
{
    if (thread == NULL || thread->state == STATE_FOREIGN)
    {
        return EINVAL;
    }
    int expected = STATE_RUNNING;
    if (__atomic_compare_exchange_n(&thread->state, &expected, STATE_DETACHED, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
        return 0;
    }
    if (expected != STATE_FINISHED)
    {
        return EINVAL;
    }
    /* It has ended already and nobody joined: reclaim it here. */
    dmosi_thread_destroy(thread->thread);
    block_free(thread);
    return 0;
}

pthread_t pthread_self ( void )
{
    dmosi_thread_t current = dmosi_thread_current();
    struct dmlibc_pthread* found = NULL;

    list_lock();
    for (struct dmlibc_pthread* block = g_threads; block != NULL && found == NULL; block = block->next)
    {
        if (block->thread == current)
        {
            found = block;
        }
    }
    list_unlock();
    if (found != NULL || current == NULL)
    {
        return found;
    }

    struct dmlibc_pthread* foreign = dmlibc_malloc(sizeof(*foreign));
    if (foreign != NULL)
    {
        foreign->thread = current;
        foreign->start = NULL;
        foreign->argument = NULL;
        foreign->result = NULL;
        foreign->state = STATE_FOREIGN;
        list_lock();
        foreign->next = g_threads;
        g_threads = foreign;
        list_unlock();
    }
    return foreign;
}

int pthread_equal ( pthread_t a, pthread_t b )
{
    return a == b;
}

void pthread_exit ( void* result )
{
    struct dmlibc_pthread* block = pthread_self();
    dmosi_thread_t current = dmosi_thread_current();
    if (block != NULL && block->state != STATE_FOREIGN)
    {
        block->result = result;
        finish(block);
    }
    dmosi_thread_kill(current, 0);
}

int sched_yield ( void )
{
    dmosi_thread_sleep(0);
    return 0;
}
