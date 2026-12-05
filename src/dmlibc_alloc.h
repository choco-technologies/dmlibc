/*
 * The owner of memory allocated inside a libc function that cannot learn it from the caller.
 *
 * malloc() & co get the owner from the caller's own compilation (macros in <stdlib.h>,
 * <string.h>); the plain functions and the pthread control blocks fall back on the process
 * that is running (Dmod_GetCurrentAllocatorName()) - the group's own name would make
 * Dmod_FreeModule() of the group take the memory from the application.
 */
#ifndef DMLIBC_ALLOC_H
#define DMLIBC_ALLOC_H

#define DMLIBC_ALLOCATOR                    Dmod_GetCurrentAllocatorName()
#define dmlibc_malloc(Size)                 Dmod_MallocEx(Size, DMLIBC_ALLOCATOR)

#endif
