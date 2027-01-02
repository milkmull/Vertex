#--------------------------------------------------------------------
# Checks
#
# Detects optional platform features. Each check defines a HAVE_* macro
# on the target when it succeeds.
#--------------------------------------------------------------------

include(CheckCXXSourceCompiles)
include(CheckFunctionExists)
include(CheckIncludeFile)
include(CheckSymbolExists)
include(CMakePushCheckState)

function(vx_check_function TARGET FUNCTION MACRO)

    check_function_exists(${FUNCTION} ${MACRO})

    if(${MACRO})
        target_compile_definitions(${TARGET} PRIVATE ${MACRO})
    endif()

endfunction()

function(vx_check_symbol TARGET SYMBOL HEADERS MACRO)

    check_symbol_exists(${SYMBOL} "${HEADERS}" ${MACRO})

    if(${MACRO})
        target_compile_definitions(${TARGET} PRIVATE ${MACRO})
    endif()

endfunction()

function(vx_check_include TARGET HEADER MACRO)

    check_include_file(${HEADER} ${MACRO})

    if(${MACRO})
        target_compile_definitions(${TARGET} PRIVATE ${MACRO})
    endif()

endfunction()

#--------------------------------------------------------------------
# Libraries
#--------------------------------------------------------------------

# Links the library that provides dlopen, if it isn't part of libc
# https://github.com/libsdl-org/SDL/blob/6b13d69105721ac54cd7224b0493065c57776c89/cmake/sdlchecks.cmake#L45
function(vx_link_dlopen TARGET)

    vx_check_symbol(${TARGET} "dlopen" "dlfcn.h" HAVE_DLOPEN_IN_LIBC)

    if(HAVE_DLOPEN_IN_LIBC)

        target_compile_definitions(${TARGET} PRIVATE HAVE_DLOPEN)

    elseif(CMAKE_DL_LIBS)

        target_link_libraries(${TARGET} PRIVATE ${CMAKE_DL_LIBS})
        target_compile_definitions(${TARGET} PRIVATE HAVE_DLOPEN)

    else()

        message(WARNING "dlopen was not found. Dynamic loading may not be supported.")

    endif()

endfunction()

# Links the platform thread library and reports what it supports.
#
# Defines (PUBLIC, because they affect the layout of public headers):
#   VX_HAVE_PTHREADS                 the thread library is pthreads
#   VX_HAVE_PTHREAD_MUTEX_RECURSIVE  pthreads has native recursive mutexes
function(vx_link_threads TARGET)

    find_package(Threads REQUIRED)
    target_link_libraries(${TARGET} PUBLIC Threads::Threads)

    if(CMAKE_USE_PTHREADS_INIT)

        target_compile_definitions(${TARGET} PUBLIC VX_HAVE_PTHREADS)

        # PTHREAD_MUTEX_RECURSIVE is an enumerator on glibc, which
        # check_symbol_exists cannot detect, so compile a real use of it.
        cmake_push_check_state()
        set(CMAKE_REQUIRED_LIBRARIES Threads::Threads)

        check_cxx_source_compiles("
            #include <pthread.h>
            int main()
            {
                pthread_mutexattr_t attr;
                pthread_mutexattr_init(&attr);
                return pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
            }"
            VX_PTHREAD_MUTEX_RECURSIVE_COMPILES)

        cmake_pop_check_state()

        if(VX_PTHREAD_MUTEX_RECURSIVE_COMPILES)
            target_compile_definitions(${TARGET} PUBLIC VX_HAVE_PTHREAD_MUTEX_RECURSIVE)
        endif()

    endif()

endfunction()

#--------------------------------------------------------------------
# Features
#--------------------------------------------------------------------

function(vx_check_features TARGET)

    vx_link_threads(${TARGET})

    # Signals
    vx_check_include(${TARGET} "signal.h" HAVE_SIGNAL_H)
    vx_check_symbol(${TARGET} "sigaction" "signal.h" HAVE_SIGACTION)

    if(VX_CMAKE_OS_UNIX)

        # Time
        vx_check_function(${TARGET} "gmtime_r" HAVE_GMTIME_R)
        vx_check_function(${TARGET} "localtime_r" HAVE_LOCALTIME_R)
        vx_check_function(${TARGET} "clock_gettime" HAVE_CLOCK_GETTIME)
        vx_check_function(${TARGET} "nanosleep" HAVE_NANOSLEEP)

        # Filesystem
        vx_check_function(${TARGET} "statx" HAVE_STATX)
        vx_check_function(${TARGET} "copy_file_range" HAVE_COPY_FILE_RANGE)

        # Shared libraries
        vx_link_dlopen(${TARGET})

        # Processes
        vx_check_symbol(${TARGET} "posix_spawn_file_actions_addchdir" "spawn.h" HAVE_POSIX_SPAWN_FILE_ACTIONS_ADDCHDIR)
        vx_check_symbol(${TARGET} "posix_spawn_file_actions_addchdir_np" "spawn.h" HAVE_POSIX_SPAWN_FILE_ACTIONS_ADDCHDIR_NP)

        # System
        vx_check_symbol(${TARGET} "getrandom" "sys/random.h" HAVE_GETRANDOM)
        vx_check_symbol(${TARGET} "sysctl" "sys/types.h;sys/sysctl.h" HAVE_SYSCTL)
        vx_check_symbol(${TARGET} "sysctlbyname" "sys/types.h;sys/sysctl.h" HAVE_SYSCTLBYNAME)

    endif()

endfunction()
