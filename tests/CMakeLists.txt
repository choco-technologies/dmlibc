# A test module can require only a handful of modules (the loader's limit), so the groups are
# tested in sets: one test module per header family.
function(dmlibc_test name)
    cmake_parse_arguments(T "" "" "SOURCES;GROUPS" ${ARGN})
    set(DMOD_MODULE_NAME        ${name})
    set(DMOD_MODULE_VERSION     ${PROJECT_VERSION})
    set(DMOD_AUTHOR_NAME        "Patryk Kubiak")
    set(DMOD_STACK_SIZE         1024)
    set(DMOD_PRIORITY           0)

    dmod_add_test(${name} ${DMOD_MODULE_VERSION} ${T_SOURCES})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
    foreach(group ${T_GROUPS})
        target_link_libraries(${name} ${group}_if)
    endforeach()
    list(APPEND DMLIBC_TEST_MODULES ${name})
    set(DMLIBC_TEST_MODULES ${DMLIBC_TEST_MODULES} PARENT_SCOPE)
endfunction()

# The shell of the test of system(): it needs nothing but the SAL
set(DMOD_MODULE_NAME        dmlibc_fake_shell)
set(DMOD_AUTHOR_NAME        "Patryk Kubiak")
set(DMOD_STACK_SIZE         1024)
set(DMOD_PRIORITY           0)
dmod_add_executable(dmlibc_fake_shell ${PROJECT_VERSION} fake_shell.c)

dmlibc_test(test_dmlibc
    SOURCES stdio_test.c
    GROUPS  dmlibc dmlibc_errno dmlibc_stdio_fmt dmlibc_stdio_scan)
dmlibc_test(test_dmlibc_pthread
    SOURCES pthread_test.c
    GROUPS  dmlibc dmlibc_errno dmlibc_pthread dmlibc_pthread_mutex dmlibc_pthread_cond)
dmlibc_test(test_dmlibc_time
    SOURCES time_test.c
    GROUPS  dmlibc dmlibc_time dmlibc_time_fmt)
dmlibc_test(test_dmlibc_ctype
    SOURCES ctype_test.c
    GROUPS  dmlibc dmlibc_ctype)
dmlibc_test(test_dmlibc_string
    SOURCES string_test.c
    GROUPS  dmlibc dmlibc_errno dmlibc_stdlib dmlibc_string_mem dmlibc_string dmlibc_string_search)
dmlibc_test(test_dmlibc_posix
    SOURCES posix_test.c
    GROUPS  dmlibc dmlibc_errno dmlibc_posix dmlibc_string_mem dmlibc_string)
dmlibc_test(test_dmlibc_stdlib
    SOURCES stdlib_test.c
    GROUPS  dmlibc dmlibc_errno dmlibc_stdlib dmlibc_stdlib_conv dmlibc_stdlib_float dmlibc_stdlib_algo dmlibc_stdlib_system)

# Register the test module with ctest - this replays the same two steps CI
# runs (see .github/templates/ci.yml.template): install the test module's
# dependencies with dmf-get, then execute it through dmod_loader. The test's
# exit code equals its number of failed steps (see dmod_add_test).
find_program(DMF_GET_EXECUTABLE dmf-get HINTS ${DMOD_TOOLS_BIN_DIR} PATHS ENV PATH)
find_program(DMOD_LOADER_EXECUTABLE dmod_loader HINTS ${DMOD_TOOLS_BIN_DIR} PATHS ENV PATH)

if(DMF_GET_EXECUTABLE AND DMOD_LOADER_EXECUTABLE)
    foreach(test_module ${DMLIBC_TEST_MODULES})
        add_test(
            NAME ${test_module}
            COMMAND ${CMAKE_COMMAND} -E env DMOD_DMF_DIR=${DMOD_DMF_DIR}
                bash -c "${DMF_GET_EXECUTABLE} install -d ${DMOD_DMF_DIR}/${test_module}-local.dmd -y -m ${CMAKE_BINARY_DIR}/packages/manifest-local.dmm && ${DMOD_LOADER_EXECUTABLE} ${DMOD_DMF_DIR}/${test_module}.dmf"
        )
    endforeach()
else()
    message(WARNING "dmf-get/dmod_loader not found - 'ctest' will not run the tests. Build the tools first with -DDMOD_BUILD_TOOLS=ON")
endif()
