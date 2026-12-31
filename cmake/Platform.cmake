#--------------------------------------------------------------------
# Platform
#
# Detects the target OS, compiler and architecture, and stops early if
# one is not supported.
#
# Sets VX_CMAKE_OS_<name>, VX_CMAKE_OS_UNIX and VX_CMAKE_COMPILER_<name>.
#--------------------------------------------------------------------

#--------------------------------------------------------------------
# Operating system
#--------------------------------------------------------------------

if(NOT VX_DUMMY_PLATFORM)

    if(WIN32)
        set(VX_OS_NAME "WINDOWS")
    elseif(CMAKE_SYSTEM_NAME MATCHES "Darwin|MacOS")
        set(VX_OS_NAME "MACOS")
    elseif(CMAKE_SYSTEM_NAME MATCHES "iOS")
        set(VX_OS_NAME "IOS")
    elseif(CMAKE_SYSTEM_NAME MATCHES "Linux")
        set(VX_OS_NAME "LINUX")
    elseif(CMAKE_SYSTEM_NAME MATCHES "BSD|DragonFly")
        set(VX_OS_NAME "BSD")
    elseif(CMAKE_SYSTEM_NAME MATCHES "Android")
        set(VX_OS_NAME "ANDROID")
    else()
        message(FATAL_ERROR "Unsupported OS: ${CMAKE_SYSTEM_NAME}")
    endif()

    set(VX_CMAKE_OS_${VX_OS_NAME} 1)
    message(STATUS "Detected OS: ${VX_OS_NAME}")

    # Any Unix-like system (Linux, Android, BSD, Apple). These share the unix
    # backends; use the specific VX_CMAKE_OS_* flag where they differ.
    if(UNIX)
        set(VX_CMAKE_OS_UNIX 1)
    endif()

endif()

#--------------------------------------------------------------------
# Compiler
#--------------------------------------------------------------------

# Clang is checked first because Visual Studio can use it too (clang-cl)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|IntelLLVM")

    if(MSVC)
        set(VX_COMPILER_NAME "MSVC_CLANG")
    else()
        set(VX_COMPILER_NAME "CLANG")
    endif()

elseif(MSVC)
    set(VX_COMPILER_NAME "MSVC")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    set(VX_COMPILER_NAME "GCC")
else()
    message(FATAL_ERROR "Unsupported compiler: ${CMAKE_CXX_COMPILER_ID}")
endif()

set(VX_CMAKE_COMPILER_${VX_COMPILER_NAME} 1)
message(STATUS "Detected compiler: ${VX_COMPILER_NAME}")

#--------------------------------------------------------------------
# Architecture
#--------------------------------------------------------------------

if(NOT CMAKE_SIZEOF_VOID_P MATCHES "^(4|8)$")
    message(FATAL_ERROR "Unsupported pointer size: ${CMAKE_SIZEOF_VOID_P} bytes")
endif()

if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64|i[3-6]86|armv7|armv8|aarch64|arm64|ARM64")
    message(FATAL_ERROR "Unsupported processor architecture: ${CMAKE_SYSTEM_PROCESSOR}")
endif()

message(STATUS "Detected processor: ${CMAKE_SYSTEM_PROCESSOR}")
