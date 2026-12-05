# ======================================================================
#   dmlibc groups
#
#   Every group is a module of its own (a few kB), built from the sources
#   listed here. A group's functions are exported under their plain libc names.
#   All groups share this directory, so all <group>_defs.h land in one place.
# ======================================================================

function(dmlibc_group name)
    set(DMOD_MODULE_NAME    ${name})
    set(DMOD_AUTHOR_NAME    "Patryk Kubiak")
    set(DMOD_STACK_SIZE     1024)
    set(DMOD_DMR_PATH       ${CMAKE_SOURCE_DIR}/dmlibc_group.dmr)
    set(DMOD_MAL_IMPLS)
    set(DMOD_DIF_IMPLS)

    dmod_add_library(${name} ${DMOD_MODULE_VERSION} ${ARGN} ${CMAKE_CURRENT_SOURCE_DIR}/group.c)

    # The generated header of every group in one place: dmlibc.dmr ships that directory,
    # a list of one [origin] per group would outgrow what the .dmr parser accepts.
    configure_file(${CMAKE_CURRENT_BINARY_DIR}/${name}_defs.h
                   ${CMAKE_BINARY_DIR}/headers/${name}_defs.h COPYONLY)

    target_include_directories(${name} BEFORE PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/stdio
    )
    target_include_directories(${name}_if INTERFACE
        ${CMAKE_SOURCE_DIR}/include
    )
endfunction()

dmlibc_group(dmlibc_stdio       stdio/stream.c)
dmod_link_modules(dmlibc_stdio dmvfs dmfsi)
dmlibc_group(dmlibc_stdio_fmt   stdio/fmt.c)
dmlibc_group(dmlibc_stdio_scan  stdio/scan.c)

dmlibc_group(dmlibc_pthread       pthread/thread.c)
dmod_link_modules(dmlibc_pthread dmosi)
dmlibc_group(dmlibc_pthread_mutex pthread/mutex.c)
dmod_link_modules(dmlibc_pthread_mutex dmosi)
dmlibc_group(dmlibc_pthread_cond  pthread/cond.c)
dmod_link_modules(dmlibc_pthread_cond dmosi)

dmlibc_group(dmlibc_time          time/time.c)
dmod_link_modules(dmlibc_time dmutc)
dmlibc_group(dmlibc_time_fmt      time/fmt.c)
dmod_link_modules(dmlibc_time_fmt dmutc)

dmlibc_group(dmlibc_errno         errno/errno.c)
dmod_link_modules(dmlibc_errno dmosi)

dmlibc_group(dmlibc_posix         posix/fs.c)

dmlibc_group(dmlibc_stdlib        stdlib/stdlib.c)
dmod_link_modules(dmlibc_stdlib dmosi)
dmlibc_group(dmlibc_stdlib_conv   stdlib/conv.c)
dmlibc_group(dmlibc_stdlib_float  stdlib/float.c)
dmlibc_group(dmlibc_stdlib_algo   stdlib/algo.c)
dmod_link_modules(dmlibc_stdlib_algo dmosi)
dmlibc_group(dmlibc_stdlib_system stdlib/system.c)
dmod_link_modules(dmlibc_stdlib_system dmosi)

dmlibc_group(dmlibc_ctype         ctype/ctype.c)

dmlibc_group(dmlibc_string_mem    string/mem.c)
dmlibc_group(dmlibc_string        string/string.c)
dmlibc_group(dmlibc_string_search string/search.c)
