# dmlibc API reference

The functions are exported under their plain libc names; the module that provides
them is the group they belong to.

## dmlibc_stdio (`<stdio.h>`)

`stdin`, `stdout`, `stderr`, `stdlog` (macros for `DMOD_STDIN/OUT/ERR/LOG`), `fopen`, `fclose`, `fflush`, `fread`, `fwrite`,
`fgetc`, `getc`, `getchar`, `ungetc`, `fgets`, `fputc`, `putc`, `putchar`, `fputs`, `puts`,
`fseek`, `ftell`, `fseeko`, `ftello`, `rewind`, `fgetpos`, `fsetpos`, `feof`, `ferror`,
`setvbuf`, `setbuf`, `remove`, `rename`.

## dmlibc_stdio_fmt (`<stdio.h>`)

`printf`, `fprintf`, `sprintf`, `snprintf`, `vprintf`, `vfprintf`, `vsprintf`, `vsnprintf`.
Formatting is done by the SAL (`Dmod_VFPrintf`, `Dmod_VSnPrintf`).

## dmlibc_stdio_scan (`<stdio.h>`)

`scanf`, `sscanf`, `vscanf`, `vsscanf` - the SAL scanner (`Dmod_Vsscanf`, `Dmod_Vscanf`), strings and stdin only.

## dmlibc_pthread (`<pthread.h>`, `<sched.h>`)

`pthread_attr_init/destroy/setstacksize/getstacksize/setdetachstate/getdetachstate/setschedparam/getschedparam`,
`pthread_create`, `pthread_join`, `pthread_detach`, `pthread_self`, `pthread_equal`, `pthread_exit`, `sched_yield`.
Functions return the error number and do not touch errno (the numbers are those of `<errno.h>`).

## dmlibc_pthread_mutex (`<pthread.h>`)

`pthread_mutexattr_init/destroy/settype/gettype`, `pthread_mutex_init/destroy/lock/trylock/unlock`, `pthread_once`.
Static initialisers (`PTHREAD_MUTEX_INITIALIZER`, `PTHREAD_ONCE_INIT`) work.

## dmlibc_pthread_cond (`<pthread.h>`)

`pthread_condattr_init/destroy`, `pthread_cond_init/destroy/wait/signal/broadcast`,
`pthread_rwlock_init/destroy/rdlock/tryrdlock/wrlock/trywrlock/unlock`,
`pthread_barrier_init/destroy/wait`.

## dmlibc_time (`<time.h>`)

`time`, `clock`, `difftime`, `clock_gettime`, `clock_getres`, `nanosleep`, `gmtime(_r)`, `localtime(_r)`, `timegm`, `mktime`.
The wall clock is dmutc (fails while no RTC source is bound), the monotonic one `Dmod_GetUptime()`; no time zones
(`localtime` is `gmtime`), years 1..9999.

## dmlibc_time_fmt (`<time.h>`)

`strftime` (the "C" locale: `a A b B c C d D e F g G h H I j m M n p r R s S t T u U V w W x X y Y z Z %`),
`asctime(_r)`, `ctime(_r)`.

## dmlibc_errno (`<errno.h>`, `<string.h>`, `<stdio.h>`)

`errno` (a macro: `(*__dmlibc_errno())`), `strerror`, `strerror_r` (the XSI one), `perror`.
The error numbers are those of the platform's own `<errno.h>` (newlib, glibc): what dmod and dmosi return as `-ENOENT`.
errno is the error number of the calling thread, kept by dmosi (`dmosi_thread_get_errno_ptr`): every thread has its own, 0 at the start.
A call that succeeds does not change it.

## dmlibc_posix (`<sys/stat.h>`, `<dirent.h>`, `<unistd.h>`)

`stat`, `mkdir`; `opendir` (a macro: the `DIR` belongs to the calling module), `readdir`, `closedir`;
`access`, `unlink`, `rmdir`, `chdir`, `getcwd`, `getpid`, `sleep`, `usleep`.
Built on the file SAL of dmod (`Dmod_FileStat`, `Dmod_MakeDir`, `Dmod_OpenDir`, ...). The SAL says only 0 or -1, so errno is
worked out from the path afterwards (`ENOENT`, `ENOTDIR`, `EISDIR`, `ENOTEMPTY`, `EEXIST`, `EACCES`, otherwise `EIO`).
`stat` knows the size and whether the path is a directory: `st_mode` is `S_IFDIR|0755` or `S_IFREG|0644`, the times are 0.
No file descriptors (`fstat`, `read`, `close`, `fileno`): a `FILE*` is not one.

## dmlibc_stdlib (`<stdlib.h>`)

`malloc`, `calloc`, `realloc`, `aligned_alloc`, `posix_memalign` (macros of `<stdlib.h>` over `_malloc`, `_calloc`, `_realloc`, `_aligned_alloc`, `_posix_memalign`, which take the allocator as the last argument: the macros pass `DMOD_CURRENT_ALLOCATOR` of the caller, so the memory belongs to the calling module), `free`, `getenv`, `setenv`, `unsetenv`,
`atexit`, `exit`, `_Exit`, `abort`, `abs`, `labs`, `llabs`, `div`, `ldiv`, `lldiv`.
`atexit` is a process exit callback of dmosi (`dmosi_process_register_exit_callback`): the handlers run, the last registered first,
when the process ends, however it ends - `_Exit` and `abort` do not skip them.
The allocation functions set `ENOMEM` (`aligned_alloc`: `EINVAL` for a bad alignment).

## dmlibc_stdlib_conv (`<stdlib.h>`)

`atoi`, `atol`, `atoll`, `strtol`, `strtoul`, `strtoll`, `strtoull`: bases 0 and 2..36, the limit of the type and `ERANGE` on overflow, `EINVAL` for a base that does not exist.

## dmlibc_stdlib_float (`<stdlib.h>`)

`atof`, `strtod`, `strtof`, `strtold`: decimal, `inf`, `infinity`, `nan`; no hexadecimal floats; a few ulp.

## dmlibc_stdlib_algo (`<stdlib.h>`)

`rand`, `srand`, `random`, `srandom`, `rand_r`, `arc4random`, `arc4random_buf`, `arc4random_uniform`, `qsort` (heapsort), `bsearch`.
The numbers come from the hardware generator when there is one (`/dev/rng` of dmrng, name set by `DMLIBC_RANDOM_DEVICE`),
else from the system's pseudo-random one (`dmosi_rand32`, `dmosi_rand_bytes`); without a hardware generator not for keys or tokens.
`srand()` switches `rand()` to a repeatable xorshift32 sequence, `rand_r()` is always that one.

`memcpy`, `memmove`, `memset`, `memcmp`, `strlen`, `strcmp`, `strncmp`, `strcpy`, `strncpy`, `strcat`, `strncat`, `strchr` and `strrchr`
are not provided by dmlibc: they are dmod's (`string.c` of dmod is linked into every module). The groups hold what dmod lacks.

## dmlibc_stdlib_system (`<stdlib.h>`)

`system`: runs `<shell> -c <command>` with `Dmod_RunModule` (a process of its own when there is not enough stack), the shell being
the module named by the `DMOD_SHELL` environment variable, the one the console service starts on a terminal (dmell).
The result is a wait status: `WEXITSTATUS()` is the exit code, and a failure of the shell or of its start is 1.
`-1` with `ENOENT` when `DMOD_SHELL` is not set; `system(NULL)` says whether it is. Streams are the caller's.

## dmlibc_ctype (`<ctype.h>`)

`isalnum`, `isalpha`, `isblank`, `iscntrl`, `isdigit`, `isgraph`, `islower`, `isprint`, `ispunct`, `isspace`, `isupper`, `isxdigit`,
`isascii`, `tolower`, `toupper`, `toascii`: the "C" locale, ASCII only (a character above 127 is in no class and converts to itself).
They are functions, not macros of a table: newlib's `<ctype.h>` reads `_ctype_`, which a module does not have.

## dmlibc_string_mem (`<string.h>`)

`memchr`, `memrchr`.

## dmlibc_string (`<string.h>`)

`strnlen`, `strcoll`, `stpcpy`, `strlcpy`, `strlcat`, `strdup`, `strndup` (macros over `_strdup`, `_strndup`, which take the allocator:
the copy belongs to the calling module).

## dmlibc_string_search (`<string.h>`)

`strstr`, `strcasestr`, `strspn`, `strcspn`, `strpbrk`, `strtok_r`, `strtok` (one position for the whole system), `strsep`,
`strcasecmp`, `strncasecmp`.
