# dmlibc

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![CI](https://github.com/choco-technologies/dmlibc/actions/workflows/ci.yml/badge.svg)](https://github.com/choco-technologies/dmlibc/actions/workflows/ci.yml)

DMOD library with libc interface and modules implementations.

## Description

The C library and POSIX for dmodOS, written on top of the DMOD SAL and the modules
we already have. The API is split into **groups of a few kB**, each one a module
of its own: an application links only the groups whose functions it calls, and
the unused ones can be unloaded from RAM.

`dmlibc` is the base module: it holds no code, only the headers (`<stdio.h>`, ...)
and the generated `*_defs.h` of all the groups. An application does

```cmake
dmod_link_modules(my_app dmlibc)
```

includes `<stdio.h>` (or `<pthread.h>`) and calls `snprintf()`; the `.dmd` of the application
then lists just `dmlibc_stdio_fmt` (and what that one needs).

| Module | Header | Contents | Size (cortex-m7) |
|---|---|---|---|
| `dmlibc_stdio` | `stdio.h` | streams: `fopen`, `fread`, `fgets`, `fseek`, `fflush`, `feof`, `remove`, ... (`stdin`/`stdout`/`stderr`/`stdlog` are `DMOD_STDIN/OUT/ERR/LOG`) | 3.3 kB |
| `dmlibc_stdio_fmt` | `stdio.h` | `printf` family (the SAL formatter) | 1.1 kB |
| `dmlibc_stdio_scan` | `stdio.h` | `scanf`, `sscanf`, `vscanf`, `vsscanf` (the SAL scanner) | 0.7 kB |
| `dmlibc_pthread` | `pthread.h`, `sched.h` | threads: `pthread_create/join/detach/self/exit`, attributes, `sched_yield` | 2.9 kB |
| `dmlibc_pthread_mutex` | `pthread.h` | mutexes (normal, recursive, errorcheck, trylock), `pthread_once` | 1.8 kB |
| `dmlibc_pthread_cond` | `pthread.h` | condition variables, read-write locks, barriers | 3.1 kB |
| `dmlibc_time` | `time.h` | clocks and conversions: `time`, `clock_gettime`, `nanosleep`, `gmtime`, `localtime`, `mktime`, `timegm` (dmutc, `Dmod_GetUptime`) | 3.9 kB |
| `dmlibc_time_fmt` | `time.h` | `strftime`, `asctime`, `ctime` | 4.1 kB |
| `dmlibc_errno` | `errno.h` | `errno` (one per thread, kept by dmosi), `strerror`, `strerror_r`, `perror` (error numbers of the platform) | 5.7 kB |
| `dmlibc_posix` | `sys/stat.h`, `dirent.h`, `unistd.h` | `stat`, `mkdir`, `opendir/readdir/closedir`, `access`, `unlink`, `rmdir`, `chdir`, `getcwd`, `getpid`, `sleep` (the file SAL of dmod) | 4.2 kB |
| `dmlibc_stdlib` | `stdlib.h` | `malloc` family, `getenv`/`setenv`, `exit`/`atexit`/`abort`, `abs`, `div` (SAL heap and env, `Dmod_Exit`) | 3.5 kB |
| `dmlibc_stdlib_conv` | `stdlib.h` | `atoi`, `strtol`, `strtoul`, `strtoll`, `strtoull` | 2.6 kB |
| `dmlibc_stdlib_float` | `stdlib.h` | `atof`, `strtod`, `strtof`, `strtold` | 3.9 kB |
| `dmlibc_stdlib_algo` | `stdlib.h` | `rand`/`srand`/`arc4random` (`/dev/rng` when there is one, else dmosi), `qsort`, `bsearch` | 1.4 kB |
| `dmlibc_stdlib_system` | `stdlib.h` | `system` (`<shell> -c <command>`, the shell is the module named by `DMOD_SHELL`: dmell) | 1.1 kB |
| `dmlibc_ctype` | `ctype.h` | `isalpha`, `isdigit`, `isspace`, `tolower`, `toupper` and the rest, the "C" locale, ASCII | 1.4 kB |
| `dmlibc_string_mem` | `string.h` | `memchr`, `memrchr` | 0.6 kB |
| `dmlibc_string` | `string.h` | `strnlen`, `strcoll`, `stpcpy`, `strlcpy`, `strlcat`, `strdup`, `strndup` | 2.4 kB |
| `dmlibc_string_search` | `string.h` | `strstr`, `strspn`, `strcspn`, `strpbrk`, `strtok(_r)`, `strsep`, `strcasecmp` | 2.7 kB |

Nothing is re-implemented: a `FILE*` is the DMOD file handle, the modules give SAL and dmvfs (`feof`, `ferror`, `fflush`) the names of libc. `dmlibc_stdio` needs `dmvfs`, which is a system module, so `dmod_loader` on x86 cannot run it; the smoke test covers `fmt` and `scan`.

What differs from a hosted libc is described at the top of each header (`include/stdio.h`, `include/pthread.h`, `include/time.h`, `include/stdlib.h`, `include/string.h`).

`pthread` is built on dmosi: threads and semaphores. dmosi has no trylock, return values, detach or thread-specific data, so a mutex is a dmosi semaphore plus owner and count, and every thread carries a small control block. The timed variants (`pthread_mutex_timedlock`, `pthread_cond_timedwait`) are next, now that `<time.h>` exists; `pthread_key_*` is not here yet.

### Adding a group

Add the sources under `src/<header>/`, declare the functions in the public
header with `dmod_<group>_global_api(...)`, define them as ordinary functions in
the group's sources and list the group in `src/CMakeLists.txt` with
`dmlibc_group()`. Add the group's `*_defs.h` to the `inc` line of `dmlibc.dmr`
and a line to `manifest.dmm`.

## Building

### Using CMake

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

CMake automatically uses an installed `dmod-dev` SDK. Without an SDK it fetches
dmod's `develop` branch from GitHub. With the SDK installed, a self-contained
module builds without a DMOD checkout or network access.

Pass `-DDMOD_DIR=/path/to/local/dmod` to select a local checkout, even when the
SDK is installed. The checkout needs its submodules: use `git clone --recursive`
or run `git submodule update --init --recursive` in an existing checkout.
To force the GitHub source build while an SDK is installed, pass
`-DDMOD_USE_INSTALLED_SDK=OFF`. Use separate build directories when switching
between source and installed SDK builds.

For an SDK in a custom prefix, pass `-DCMAKE_PREFIX_PATH=/path/to/prefix`.
Existing `DMOD_TOOLS_NAME` profiles also work with the SDK, for example
`-DDMOD_TOOLS_NAME=arch/armv7/cortex-m7` with the corresponding compiler
installed.

### Using Make

```bash
make DMOD_MODE=DMOD_MODULE DMOD_DIR=/path/to/dmod
```

The legacy Make integration uses a source checkout. For a `dmod-dev` installation,
use the CMake commands above.

## Testing

Tests are built automatically alongside the module (see `tests/`). Once built,
run them with `ctest`:

```bash
cd build
ctest --output-on-failure
```

`ctest` installs the test module's dependencies with `dmf-get` and then runs
it through `dmod_loader`. To run it manually instead:

```bash
export DMOD_DMF_DIR=$(pwd)/build/dmf
dmf-get install -d ${DMOD_DMF_DIR}/test_dmlibc-local.dmd -y
dmod_loader build/dmf/test_dmlibc.dmf
```

## Usage

<TBD>

This library module provides functions that can be used by other modules:

```c
#include "dmlibc.h"
```

## API

| Function | Description |
|----------|-------------|
| `dmlibc_create()` | Create a new `dmlibc_t` instance. |
| `dmlibc_destroy()` | Destroy an instance created by `_create()`. |
| `dmlibc_is_valid()` | Check whether a handle is a valid instance. |

See [include/dmlibc.h](include/dmlibc.h) for the full
declarations and [docs/api-reference.md](docs/api-reference.md) for the
complete reference.

## Documentation

See the `docs/` directory:

- **[api-reference.md](docs/api-reference.md)** - Complete API documentation

View documentation using `dmf-man dmlibc`.
## Project Structure

```
dmlibc/
├── docs/              # Documentation (markdown format)
├── include/           # Public headers
│   └── dmlibc.h
├── src/
│   └── dmlibc.c
├── tests/
│   ├── CMakeLists.txt
│   └── dmlibc_test.c
├── CMakeLists.txt
├── Makefile
├── dmlibc.dmr
└── manifest.dmm
```

## Author

Patryk Kubiak

## License

MIT
