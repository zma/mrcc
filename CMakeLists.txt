cmake_minimum_required(VERSION 3.16)

project(mrcc
    VERSION 0.1.0
    DESCRIPTION "A distributed C compiler system on MapReduce"
    LANGUAGES C)

# The legacy Makefile sits in the source root; an in-source build would
# overwrite it.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR
        "In-source builds are not allowed because they overwrite Makefile. "
        "Run: cmake -S . -B build")
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CheckCCompilerFlag)
include(CheckCSourceCompiles)
include(CheckCSourceRuns)
include(CheckSymbolExists)

#
# C library features. stringutils.c carries replacements for vsnprintf,
# asprintf and strlcpy that are only meant for systems without them. On a
# modern system the libc versions must be used: overriding them breaks
# against the fortified libc headers on macOS. The results are passed to
# the sources as the HAVE_* macros the code already tests.
#

# glibc declares asprintf only under _GNU_SOURCE.
set(CMAKE_REQUIRED_DEFINITIONS -D_GNU_SOURCE)
check_symbol_exists(asprintf "stdio.h" HAVE_ASPRINTF)
unset(CMAKE_REQUIRED_DEFINITIONS)
check_symbol_exists(strlcpy "string.h" HAVE_STRLCPY)

# C99 vsnprintf returns the length the output would have had, which the
# callers rely on. If this cannot be run (cross build) the replacement is kept.
check_c_source_runs([=[
#include <stdarg.h>
#include <stdio.h>
static int fmt(char *buf, size_t len, ...)
{
    va_list ap;
    int ret;
    va_start(ap, len);
    ret = vsnprintf(buf, len, "%d", ap);
    va_end(ap);
    return ret;
}
int main(void)
{
    char buf[2];
    if (fmt(NULL, 0, 12345) != 5)
        return 1;
    if (fmt(buf, sizeof buf, 12345) != 5)
        return 1;
    return buf[1] != 0;
}
]=] HAVE_C99_VSNPRINTF)

foreach(feature HAVE_C99_VSNPRINTF HAVE_ASPRINTF HAVE_STRLCPY)
    if(${feature})
        add_compile_definitions(${feature})
    endif()
endforeach()
if(HAVE_ASPRINTF)
    # The check above saw asprintf with _GNU_SOURCE; keep it visible.
    add_compile_definitions(_GNU_SOURCE)
endif()

#
# Warnings and hardening.
#
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)

    check_c_compiler_flag(-fstack-protector-strong HAVE_STACK_PROTECTOR_STRONG)
    if(HAVE_STACK_PROTECTOR_STRONG)
        add_compile_options(-fstack-protector-strong)
    endif()

    # _FORTIFY_SOURCE has no effect without optimization; -Werror makes the
    # check fail on toolchains that already enable it.
    if(CMAKE_BUILD_TYPE AND NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_REQUIRED_FLAGS "-O2 -Werror")
        check_c_source_compiles([=[
            #define _FORTIFY_SOURCE 2
            #include <string.h>
            int main(void)
            {
                char buf[8];
                strcpy(buf, "x");
                return buf[0] == 'x' ? 0 : 1;
            }
        ]=] HAVE_FORTIFY_SOURCE)
        unset(CMAKE_REQUIRED_FLAGS)
        if(HAVE_FORTIFY_SOURCE)
            add_compile_definitions(_FORTIFY_SOURCE=2)
        endif()
    endif()
endif()

#
# Targets. Everything but the two main() files is shared by mrcc and mrcc-map.
#
set(MRCC_COMMON_SOURCES
    src/args.c
    src/cleanup.c
    src/compile.c
    src/exec.c
    src/files.c
    src/io.c
    src/mrutils.c
    src/netfsutils.c
    src/remote.c
    src/safeguard.c
    src/stringutils.c
    src/tempfile.c
    src/trace.c
    src/traceenv.c
    src/utils.c)

add_library(mrcc_common STATIC ${MRCC_COMMON_SOURCES})
target_include_directories(mrcc_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(mrcc src/mrcc.c)
target_link_libraries(mrcc PRIVATE mrcc_common)

add_executable(mrcc-map src/mrcc-map.c)
target_link_libraries(mrcc-map PRIVATE mrcc_common)

install(TARGETS mrcc mrcc-map RUNTIME DESTINATION bin)

#
# Smoke tests: run ctest in the build directory.
#
enable_testing()
add_test(NAME mrcc-version COMMAND mrcc --version)
add_test(NAME mrcc-map-version COMMAND mrcc-map --version)
add_test(NAME mrcc-local-compile
    COMMAND ${CMAKE_COMMAND}
        -DMRCC_BIN=$<TARGET_FILE:mrcc>
        -DMRCC_CC=${CMAKE_C_COMPILER}
        -DMRCC_WORK_DIR=${CMAKE_BINARY_DIR}/mrcc-local-compile
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/TestLocalCompile.cmake)
