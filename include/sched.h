#ifndef DMLIBC_SCHED_H
#define DMLIBC_SCHED_H

/** <sched.h> of dmlibc: only what <pthread.h> needs (module dmlibc_pthread). */

#include "dmod.h"
#include "dmlibc_pthread_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

struct sched_param
{
    int sched_priority;     /**< a dmosi thread priority */
};

dmod_dmlibc_pthread_global_api(1.0, int, sched_yield, ( void ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_SCHED_H */
