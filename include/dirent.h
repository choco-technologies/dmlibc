#ifndef DMLIBC_DIRENT_H
#define DMLIBC_DIRENT_H

/**
 * <dirent.h> of dmlibc (the dmlibc_posix group), on the directory SAL of dmod (Dmod_OpenDir, Dmod_ReadDirEx).
 *
 *  - A DIR is memory of the module that called opendir() (a macro, as malloc() is: see <stdlib.h>), freed by closedir().
 *  - Entries come as the system gives them: "." and ".." only if its file system lists them. d_type is
 *    DT_REG, DT_DIR, DT_LNK or DT_UNKNOWN.
 *  - readdir() returns one buffer per DIR, valid until the next readdir() of the same DIR.
 *  - Not here: rewinddir, seekdir, telldir, scandir.
 */

#include "dmod.h"
#include <stddef.h>

#include "dmlibc_posix_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DT_UNKNOWN  0
#define DT_DIR      4
#define DT_REG      8
#define DT_LNK      10

typedef struct dmlibc_dir DIR;

struct dirent
{
    unsigned char d_type;
    char          d_name[256];
};

dmod_dmlibc_posix_global_api(1.0, DIR*,           _opendir,  ( const char* path, const void* allocator ));
dmod_dmlibc_posix_global_api(1.0, struct dirent*, readdir,   ( DIR* directory ));
dmod_dmlibc_posix_global_api(1.0, int,            closedir,  ( DIR* directory ));

#define opendir(Path)   _opendir(Path, DMOD_CURRENT_ALLOCATOR)

#ifdef __cplusplus
}
#endif

#endif /* DMLIBC_DIRENT_H */
