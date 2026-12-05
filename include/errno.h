#ifndef DMLIBC_ERRNO_H
#define DMLIBC_ERRNO_H

/**
 * <errno.h> of dmlibc.
 *
 * The error numbers are those of the platform's own <errno.h> (newlib on the ARM toolchain, glibc
 * on the host), the ones dmod and dmosi return as -ENOENT, -ETIMEDOUT, ...: this header includes
 * that one and replaces what it lacks - the storage of errno: errno is (*__dmlibc_errno()), the error number
 * of the calling thread that dmosi keeps (dmosi_thread_get_errno_ptr), not what the platform's libc would
 * provide (a module has none).
 *
 * Every thread has its own, 0 at the start; a call that succeeds does not change it.
 */

#include_next <errno.h>
#include "dmod.h"
#include "dmlibc_errno_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

dmod_dmlibc_errno_global_api(1.0, int*, __dmlibc_errno, ( void ));

#undef errno
#define errno   (*__dmlibc_errno())

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_ERRNO_H */
