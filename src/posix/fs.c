/*
 * dmlibc_posix: stat, mkdir, dirent and the file part of unistd - on the file SAL of dmod.
 *
 * The SAL answers 0 or -1 and nothing more, so the reason of a failure (errno) is worked out from
 * the state of the path after it: it exists or not, it is a directory or not, it is empty or not.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "sys/stat.h"
#include "dirent.h"
#include "unistd.h"
#include "errno.h"
#include "string.h"

/* ---------------------------------------------------------------------------
 *  The state of a path
 * ------------------------------------------------------------------------- */

static bool is_directory ( const char* path )
{
    void* directory = Dmod_OpenDir(path);
    if (directory == NULL)
    {
        return false;
    }
    Dmod_CloseDir(directory);
    return true;
}

static bool exists ( const char* path )
{
    Dmod_FileStat_t info;
    return Dmod_FileStat(path, &info) == 0 || is_directory(path);
}

static bool is_empty_directory ( const char* path )
{
    void* directory = Dmod_OpenDir(path);
    bool empty = true;
    const char* name = directory != NULL ? Dmod_ReadDir(directory) : NULL;
    while (name != NULL && empty)
    {
        if (strcmp(name, ".") != 0 && strcmp(name, "..") != 0)
        {
            empty = false;
        }
        name = Dmod_ReadDir(directory);
    }
    if (directory != NULL)
    {
        Dmod_CloseDir(directory);
    }
    return empty;
}

/* The directory part of a path, without the trailing slashes: false when there is none ("name"). */
static bool parent_of ( const char* path, char* parent, size_t size )
{
    size_t length = strlen(path);
    while (length > 1 && path[length - 1] == '/')
    {
        length--;
    }
    while (length > 0 && path[length - 1] != '/')
    {
        length--;
    }
    while (length > 1 && path[length - 1] == '/')
    {
        length--;
    }
    if (length == 0 || length >= size)
    {
        return false;
    }
    memcpy(parent, path, length);
    parent[length] = '\0';
    return true;
}

/* ---------------------------------------------------------------------------
 *  <sys/stat.h>
 * ------------------------------------------------------------------------- */

int stat ( const char* path, struct stat* result )
{
    if (path == NULL || result == NULL)
    {
        errno = EINVAL;
        return -1;
    }
    Dmod_FileStat_t info;
    bool known = Dmod_FileStat(path, &info) == 0;
    bool directory = is_directory(path);        /* the Mode of the SAL is not the same on every system */
    if (!known && !directory)
    {
        errno = ENOENT;
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->st_mode = directory ? (S_IFDIR | 0755) : (S_IFREG | 0644);
    result->st_nlink = 1;
    result->st_size = (known && !directory) ? (int64_t)info.Size : 0;
    return 0;
}

int mkdir ( const char* path, mode_t mode )
{
    if (path == NULL || path[0] == '\0')
    {
        errno = EINVAL;
        return -1;
    }
    if (Dmod_MakeDir(path, (int)mode) == 0)
    {
        return 0;
    }
    char parent[256];
    if (exists(path))
    {
        errno = EEXIST;
    }
    else if (parent_of(path, parent, sizeof(parent)) && !exists(parent))
    {
        errno = ENOENT;
    }
    else
    {
        errno = EIO;
    }
    return -1;
}

/* ---------------------------------------------------------------------------
 *  <unistd.h>
 * ------------------------------------------------------------------------- */

int access ( const char* path, int mode )
{
    if (path == NULL)
    {
        errno = EINVAL;
        return -1;
    }
    if (Dmod_Access(path, mode) == 0)
    {
        return 0;
    }
    errno = exists(path) ? EACCES : ENOENT;
    return -1;
}

int unlink ( const char* path )
{
    if (path == NULL)
    {
        errno = EINVAL;
        return -1;
    }
    if (Dmod_FileRemove(path) == 0)
    {
        return 0;
    }
    errno = !exists(path) ? ENOENT : (is_directory(path) ? EISDIR : EIO);
    return -1;
}

int rmdir ( const char* path )
{
    if (path == NULL)
    {
        errno = EINVAL;
        return -1;
    }
    if (Dmod_RemoveDir(path) == 0)
    {
        return 0;
    }
    if (!exists(path))
    {
        errno = ENOENT;
    }
    else if (!is_directory(path))
    {
        errno = ENOTDIR;
    }
    else
    {
        errno = is_empty_directory(path) ? EIO : ENOTEMPTY;
    }
    return -1;
}

int chdir ( const char* path )
{
    if (path == NULL)
    {
        errno = EINVAL;
        return -1;
    }
    if (Dmod_ChDir(path) == 0)
    {
        return 0;
    }
    errno = !exists(path) ? ENOENT : (!is_directory(path) ? ENOTDIR : EACCES);
    return -1;
}

char* getcwd ( char* buffer, size_t size )
{
    if (buffer == NULL || size == 0)
    {
        errno = EINVAL;
        return NULL;
    }
    char* result = Dmod_GetCwd(buffer, size);
    if (result == NULL || strlen(result) >= size)
    {
        errno = ERANGE;
        return NULL;
    }
    if (result != buffer)
    {
        strcpy(buffer, result);
    }
    return buffer;
}

pid_t getpid ( void )
{
    return (pid_t)Dmod_GetCurrentPid();
}

int usleep ( unsigned microseconds )
{
    Dmod_ThreadSleep((microseconds + 999) / 1000);
    return 0;
}

unsigned sleep ( unsigned seconds )
{
    Dmod_ThreadSleep(seconds * 1000u);
    return 0;
}

/* ---------------------------------------------------------------------------
 *  <dirent.h>
 * ------------------------------------------------------------------------- */

struct dmlibc_dir
{
    void*          handle;
    struct dirent  entry;
};

DIR* _opendir ( const char* path, const void* allocator )
{
    if (path == NULL)
    {
        errno = EINVAL;
        return NULL;
    }
    void* handle = Dmod_OpenDir(path);
    if (handle == NULL)
    {
        errno = !exists(path) ? ENOENT : ENOTDIR;
        return NULL;
    }
    DIR* directory = Dmod_MallocEx(sizeof(*directory), allocator);
    if (directory == NULL)
    {
        Dmod_CloseDir(handle);
        errno = ENOMEM;
        return NULL;
    }
    directory->handle = handle;
    return directory;
}

struct dirent* readdir ( DIR* directory )
{
    if (directory == NULL)
    {
        errno = EBADF;
        return NULL;
    }
    const Dmod_DirEntry_t* found = Dmod_ReadDirEx(directory->handle);
    if (found == NULL)
    {
        return NULL;
    }
    size_t i = 0;
    while (i < sizeof(directory->entry.d_name) - 1 && found->name[i] != '\0')
    {
        directory->entry.d_name[i] = found->name[i];
        i++;
    }
    directory->entry.d_name[i] = '\0';
    switch (found->type)
    {
        case Dmod_DirEntryType_File:    directory->entry.d_type = DT_REG;     break;
        case Dmod_DirEntryType_Dir:     directory->entry.d_type = DT_DIR;     break;
        case Dmod_DirEntryType_Link:    directory->entry.d_type = DT_LNK;     break;
        default:                        directory->entry.d_type = DT_UNKNOWN; break;
    }
    return &directory->entry;
}

int closedir ( DIR* directory )
{
    if (directory == NULL)
    {
        errno = EBADF;
        return -1;
    }
    Dmod_CloseDir(directory->handle);
    Dmod_Free(directory);
    return 0;
}
