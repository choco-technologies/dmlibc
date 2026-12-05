#ifndef DMLIBC_SYS_STAT_H
#define DMLIBC_SYS_STAT_H

/**
 * <sys/stat.h> of dmlibc (the dmlibc_posix group), on the file SAL of dmod (Dmod_FileStat, Dmod_MakeDir).
 *
 *  - The SAL knows the size and whether the path is a directory, nothing more: st_mode is S_IFDIR|0755
 *    or S_IFREG|0644, st_nlink is 1, the owner and the times are 0.
 *  - st_size is a 64-bit number, whatever off_t of the platform is.
 *  - Not here: fstat (a FILE* is not a descriptor), lstat, chmod, umask, mkfifo.
 */

#include "dmod.h"
#include <stdint.h>

#include "dmlibc_posix_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int mode_t;

#define S_IFMT      0170000
#define S_IFDIR     0040000
#define S_IFREG     0100000
#define S_IFLNK     0120000

#define S_ISDIR(m)  (((m) & S_IFMT) == S_IFDIR)
#define S_ISREG(m)  (((m) & S_IFMT) == S_IFREG)
#define S_ISLNK(m)  (((m) & S_IFMT) == S_IFLNK)

#define S_IRWXU     0700
#define S_IRUSR     0400
#define S_IWUSR     0200
#define S_IXUSR     0100
#define S_IRWXG     0070
#define S_IRGRP     0040
#define S_IWGRP     0020
#define S_IXGRP     0010
#define S_IRWXO     0007
#define S_IROTH     0004
#define S_IWOTH     0002
#define S_IXOTH     0001

struct stat
{
    mode_t      st_mode;
    unsigned    st_nlink;
    unsigned    st_uid;
    unsigned    st_gid;
    int64_t     st_size;
    int64_t     st_atime;
    int64_t     st_mtime;
    int64_t     st_ctime;
};

dmod_dmlibc_posix_global_api(1.0, int, stat,  ( const char* path, struct stat* result ));
dmod_dmlibc_posix_global_api(1.0, int, mkdir, ( const char* path, mode_t mode ));

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_SYS_STAT_H */
