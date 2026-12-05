/*
 * dmlibc_errno: errno (one cell per process) and the texts of the error numbers.
 *
 * The cell of a process is made at its first use and freed by an exit callback of the process
 * (dmosi). Code that runs outside any process shares one cell.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmosi.h"
#include "errno.h"
#include "string.h"
#include "stdio.h"

typedef struct cell
{
    struct cell*    next;
    dmosi_process_t process;
    int             value;
} cell_t;

static cell_t* g_cells = NULL;
static int     g_shared = 0;

static cell_t* find_cell ( dmosi_process_t process )
{
    cell_t* cell = g_cells;
    while (cell != NULL && cell->process != process)
    {
        cell = cell->next;
    }
    return cell;
}

static void process_ended ( dmosi_process_t process, int status, void* arg )
{
    (void)status;
    cell_t* ended = arg;
    Dmod_EnterCritical();
    cell_t** link = &g_cells;
    while (*link != NULL && *link != ended)
    {
        link = &(*link)->next;
    }
    if (*link == ended)
    {
        *link = ended->next;
    }
    Dmod_ExitCritical();
    (void)process;
    Dmod_Free(ended);
}

int* __dmlibc_errno ( void )
{
    dmosi_process_t process = dmosi_process_current();
    if (process == NULL)
    {
        return &g_shared;
    }

    Dmod_EnterCritical();
    cell_t* cell = find_cell(process);
    Dmod_ExitCritical();
    if (cell != NULL)
    {
        return &cell->value;
    }

    cell_t* created = Dmod_Malloc(sizeof(*created));
    if (created == NULL)
    {
        return &g_shared;
    }
    created->process = process;
    created->value = 0;

    Dmod_EnterCritical();
    cell = find_cell(process);                  /* another thread of the process may have been first */
    if (cell == NULL)
    {
        created->next = g_cells;
        g_cells = created;
    }
    Dmod_ExitCritical();
    if (cell != NULL)
    {
        Dmod_Free(created);
        return &cell->value;
    }

    if (dmosi_process_register_exit_callback(process, process_ended, created) == NULL)
    {
        /* Nothing would free the cell: do not keep it. */
        process_ended(process, 0, created);
        return &g_shared;
    }
    return &created->value;
}

/* ---------------------------------------------------------------------------
 *  Texts
 * ------------------------------------------------------------------------- */

#define IF_ERROR(code, text)    do { if (number == (code)) { return (text); } } while (0)

static const char* message ( int number )
{
    if (number == 0)
    {
        return "Success";
    }
    IF_ERROR(EPERM,           "Operation not permitted");
    IF_ERROR(ENOENT,          "No such file or directory");
    IF_ERROR(ESRCH,           "No such process");
    IF_ERROR(EINTR,           "Interrupted");
    IF_ERROR(EIO,             "Input/output error");
    IF_ERROR(ENXIO,           "No such device or address");
    IF_ERROR(E2BIG,           "Argument list too long");
    IF_ERROR(ENOEXEC,         "Exec format error");
    IF_ERROR(EBADF,           "Bad file descriptor");
    IF_ERROR(ECHILD,          "No child process");
    IF_ERROR(EAGAIN,          "Resource temporarily unavailable");
    IF_ERROR(ENOMEM,          "Out of memory");
    IF_ERROR(EACCES,          "Permission denied");
    IF_ERROR(EFAULT,          "Bad address");
    IF_ERROR(EBUSY,           "Device or resource busy");
    IF_ERROR(EEXIST,          "File exists");
    IF_ERROR(EXDEV,           "Cross-device link");
    IF_ERROR(ENODEV,          "No such device");
    IF_ERROR(ENOTDIR,         "Not a directory");
    IF_ERROR(EISDIR,          "Is a directory");
    IF_ERROR(EINVAL,          "Invalid argument");
    IF_ERROR(ENFILE,          "Too many open files in system");
    IF_ERROR(EMFILE,          "Too many open files");
    IF_ERROR(ENOTTY,          "Inappropriate ioctl for device");
    IF_ERROR(EFBIG,           "File too large");
    IF_ERROR(ENOSPC,          "No space left on device");
    IF_ERROR(ESPIPE,          "Illegal seek");
    IF_ERROR(EROFS,           "Read-only file system");
    IF_ERROR(EMLINK,          "Too many links");
    IF_ERROR(EPIPE,           "Broken pipe");
    IF_ERROR(EDOM,            "Numerical argument out of domain");
    IF_ERROR(ERANGE,          "Numerical result out of range");
    IF_ERROR(EDEADLK,         "Resource deadlock avoided");
    IF_ERROR(ENAMETOOLONG,    "File name too long");
    IF_ERROR(ENOLCK,          "No locks available");
    IF_ERROR(ENOSYS,          "Function not implemented");
    IF_ERROR(ENOTEMPTY,       "Directory not empty");
    IF_ERROR(ELOOP,           "Too many levels of symbolic links");
    IF_ERROR(ENOMSG,          "No message of desired type");
    IF_ERROR(EIDRM,           "Identifier removed");
    IF_ERROR(ENOSTR,          "Device not a stream");
    IF_ERROR(ENODATA,         "No data available");
    IF_ERROR(ETIME,           "Timer expired");
    IF_ERROR(ENOSR,           "Out of streams resources");
    IF_ERROR(ENOLINK,         "Link has been severed");
    IF_ERROR(EPROTO,          "Protocol error");
    IF_ERROR(EBADMSG,         "Bad message");
    IF_ERROR(EOVERFLOW,       "Value too large for defined data type");
    IF_ERROR(EILSEQ,          "Invalid or incomplete multibyte or wide character");
    IF_ERROR(ENOTSOCK,        "Socket operation on non-socket");
    IF_ERROR(EDESTADDRREQ,    "Destination address required");
    IF_ERROR(EMSGSIZE,        "Message too long");
    IF_ERROR(EPROTOTYPE,      "Protocol wrong type for socket");
    IF_ERROR(ENOPROTOOPT,     "Protocol not available");
    IF_ERROR(EPROTONOSUPPORT, "Protocol not supported");
    IF_ERROR(EOPNOTSUPP,      "Operation not supported");
    IF_ERROR(ENOTSUP,         "Not supported");
    IF_ERROR(EAFNOSUPPORT,    "Address family not supported by protocol");
    IF_ERROR(EADDRINUSE,      "Address already in use");
    IF_ERROR(EADDRNOTAVAIL,   "Cannot assign requested address");
    IF_ERROR(ENETDOWN,        "Network is down");
    IF_ERROR(ENETUNREACH,     "Network is unreachable");
    IF_ERROR(ECONNABORTED,    "Software caused connection abort");
    IF_ERROR(ECONNRESET,      "Connection reset by peer");
    IF_ERROR(ENOBUFS,         "No buffer space available");
    IF_ERROR(EISCONN,         "Transport endpoint is already connected");
    IF_ERROR(ENOTCONN,        "Transport endpoint is not connected");
    IF_ERROR(ETIMEDOUT,       "Connection timed out");
    IF_ERROR(ECONNREFUSED,    "Connection refused");
    IF_ERROR(EHOSTUNREACH,    "No route to host");
    IF_ERROR(EALREADY,        "Operation already in progress");
    IF_ERROR(EINPROGRESS,     "Operation now in progress");
    IF_ERROR(ESTALE,          "Stale file handle");
    IF_ERROR(EDQUOT,          "Disk quota exceeded");
    IF_ERROR(ECANCELED,       "Operation canceled");
    IF_ERROR(EOWNERDEAD,      "Owner died");
    IF_ERROR(ENOTRECOVERABLE, "State not recoverable");
    return NULL;
}

char* strerror ( int number )
{
    const char* text = message(number);
    return (char*)(text != NULL ? text : "Unknown error");
}

int strerror_r ( int number, char* buffer, size_t size )
{
    const char* text = message(number);
    if (buffer == NULL || size == 0)
    {
        return ERANGE;
    }
    size_t length = text != NULL ? strlen(text) : 0;
    if (text == NULL)
    {
        Dmod_SnPrintf(buffer, size, "Unknown error %d", number);
        return EINVAL;
    }
    if (length >= size)
    {
        memcpy(buffer, text, size - 1);
        buffer[size - 1] = '\0';
        return ERANGE;
    }
    memcpy(buffer, text, length + 1);
    return 0;
}

void perror ( const char* prefix )
{
    int number = errno;
    if (prefix != NULL && prefix[0] != '\0')
    {
        Dmod_FPrintf(DMOD_STDERR, "%s: %s\n", prefix, strerror(number));
    }
    else
    {
        Dmod_FPrintf(DMOD_STDERR, "%s\n", strerror(number));
    }
}
