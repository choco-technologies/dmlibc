#ifndef DMLIBC_ERRNO_H
#define DMLIBC_ERRNO_H

/**
 * <errno.h> of dmlibc.
 *
 * The error numbers are those of the platform's own <errno.h> (newlib on the ARM toolchain, glibc
 * on the host), the ones dmod and dmosi return as -ENOENT, -ETIMEDOUT, ...: this header includes
 * that one and replaces what it lacks - the storage of errno: errno is (*__dmlibc_errno()), a cell
 * of dmlibc_errno, not what the platform's libc would provide (a module has none).
 *
 * errno is one cell per process, not per thread: dmosi has no thread-specific data. The threads
 * of a process share it, so a thread must read errno right after the call that set it.
 * A call that succeeds does not change it.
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
