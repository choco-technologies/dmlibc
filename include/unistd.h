#ifndef DMLIBC_UNISTD_H
#define DMLIBC_UNISTD_H

/**
 * <unistd.h> of dmlibc (the dmlibc_posix group), on the file SAL of dmod and its process functions.
 *
 *  - The SAL says only that a call failed, so errno is worked out from the state of the path afterwards:
 *    ENOENT, ENOTDIR, EISDIR, ENOTEMPTY, EEXIST; any other failure is EIO (EACCES for access() and chdir()).
 *  - getpid() is the process id of dmod (Dmod_GetCurrentPid).
 *  - Not here: file descriptors (read, write, close, dup, fsync, isatty), fork/exec, links, chown.
 *    A FILE* of <stdio.h> is not a descriptor.
 */

#include "dmod.h"
#include <stddef.h>
#include <stdint.h>

#include "dmlibc_posix_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int pid_t;

#define F_OK    0
#define X_OK    1
#define W_OK    2
#define R_OK    4

dmod_dmlibc_posix_global_api(1.0, int,    access,  ( const char* path, int mode ));
dmod_dmlibc_posix_global_api(1.0, int,    unlink,  ( const char* path ));
dmod_dmlibc_posix_global_api(1.0, int,    rmdir,   ( const char* path ));
dmod_dmlibc_posix_global_api(1.0, int,    chdir,   ( const char* path ));
dmod_dmlibc_posix_global_api(1.0, char*,  getcwd,  ( char* buffer, size_t size ));
dmod_dmlibc_posix_global_api(1.0, pid_t,  getpid,  ( void ));
dmod_dmlibc_posix_global_api(1.0, unsigned, sleep, ( unsigned seconds ));
dmod_dmlibc_posix_global_api(1.0, int,    usleep,  ( unsigned microseconds ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_UNISTD_H */
