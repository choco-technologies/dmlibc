/*
 * Allocations made for the caller of a libc function.
 *
 * The libc groups are library modules, so a plain Dmod_Malloc() would tag the memory with the name
 * of the group ("dmlibc_stdlib") and Dmod_FreeModule() of the group would take it away from the
 * application. malloc() & co must tag it the way the application's own Dmod_Malloc() does: with the
 * allocator of the running process (Dmod_GetCurrentAllocatorName()).
 */
#ifndef DMLIBC_ALLOC_H
#define DMLIBC_ALLOC_H

#define DMLIBC_ALLOCATOR                    Dmod_GetCurrentAllocatorName()
#define dmlibc_malloc(Size)                 Dmod_MallocEx(Size, DMLIBC_ALLOCATOR)
#define dmlibc_realloc(Ptr, Size)           Dmod_ReallocEx(Ptr, Size, DMLIBC_ALLOCATOR)
#define dmlibc_aligned_malloc(Size, Align)  Dmod_AlignedMallocEx(Size, Align, DMLIBC_ALLOCATOR)
#define dmlibc_strdup(Text)                 Dmod_StrDupEx(Text, DMLIBC_ALLOCATOR)

#endif
