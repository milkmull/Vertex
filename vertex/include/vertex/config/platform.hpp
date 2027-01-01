#pragma once

#include "vertex/config/os.hpp"
#include "vertex/config/version_number.hpp"

// Based on: https://github.com/boostorg/predef/tree/develop/include/boost/predef/platform

// Define VX_PLATFORM_DISABLE_DETECTION to skip this file and supply the
// VX_PLATFORM_* tags yourself.

#if !defined(VX_PLATFORM_DISABLE_DETECTION)

//=============================================================================
// android
//=============================================================================

    #if defined(__ANDROID__)

        #define VX_PLATFORM_ANDROID VX_VERSION_NUMBER_AVAILABLE
        #define VX_DETAIL_PLATFORM_DETECTED

    #endif // android

//=============================================================================
// emscripten
//=============================================================================

    #if defined(__EMSCRIPTEN__)

        #define VX_PLATFORM_EMSCRIPTEN VX_VERSION_NUMBER_AVAILABLE
        #define VX_DETAIL_PLATFORM_DETECTED

    #endif // emscripten

//=============================================================================
// ios, tvos, watchos, visionos (simulator vs. device)
//=============================================================================

// The OS macros come from os.hpp. TARGET_OS_SIMULATOR covers every Apple OS;
// TARGET_IPHONE_SIMULATOR is the legacy iOS-only form for old SDKs.

    #if defined(VX_OS_IOS) || defined(VX_OS_TVOS) || defined(VX_OS_WATCHOS) || defined(VX_OS_VISIONOS)

        #include <TargetConditionals.h>

        #if ((defined(TARGET_OS_SIMULATOR) && (TARGET_OS_SIMULATOR == 1)) || \
            (defined(TARGET_IPHONE_SIMULATOR) && (TARGET_IPHONE_SIMULATOR == 1)))

            #define VX_DETAIL_APPLE_SIMULATOR

        #endif

        #if defined(VX_OS_IOS)

            #if defined(VX_DETAIL_APPLE_SIMULATOR)
                #define VX_PLATFORM_IOS_SIMULATOR VX_VERSION_NUMBER_AVAILABLE
            #else
                #define VX_PLATFORM_IOS_DEVICE VX_VERSION_NUMBER_AVAILABLE
            #endif

        #elif defined(VX_OS_TVOS)

            #if defined(VX_DETAIL_APPLE_SIMULATOR)
                #define VX_PLATFORM_TVOS_SIMULATOR VX_VERSION_NUMBER_AVAILABLE
            #else
                #define VX_PLATFORM_TVOS_DEVICE VX_VERSION_NUMBER_AVAILABLE
            #endif

        #elif defined(VX_OS_WATCHOS)

            #if defined(VX_DETAIL_APPLE_SIMULATOR)
                #define VX_PLATFORM_WATCHOS_SIMULATOR VX_VERSION_NUMBER_AVAILABLE
            #else
                #define VX_PLATFORM_WATCHOS_DEVICE VX_VERSION_NUMBER_AVAILABLE
            #endif

        #else // visionOS

            #if defined(VX_DETAIL_APPLE_SIMULATOR)
                #define VX_PLATFORM_VISIONOS_SIMULATOR VX_VERSION_NUMBER_AVAILABLE
            #else
                #define VX_PLATFORM_VISIONOS_DEVICE VX_VERSION_NUMBER_AVAILABLE
            #endif

        #endif

        #undef VX_DETAIL_APPLE_SIMULATOR
        #define VX_DETAIL_PLATFORM_DETECTED

    #endif // apple mobile

//=============================================================================
// mingw
//=============================================================================

// mingw-w64 defines __MINGW32__ on both 32- and 64-bit targets, and also
// __MINGW64__ on 64-bit targets. __MINGW64__ therefore takes priority.
// VX_PLATFORM_MINGW is the general tag covering both variants.

    #if defined(__MINGW32__) || defined(__MINGW64__)

        #include <_mingw.h>

        #define VX_PLATFORM_MINGW VX_VERSION_NUMBER_AVAILABLE

        #if defined(__MINGW64__)

            #if defined(__MINGW64_VERSION_MAJOR) && defined(__MINGW64_VERSION_MINOR)
                #define VX_PLATFORM_MINGW64 VX_VERSION_NUMBER(__MINGW64_VERSION_MAJOR, __MINGW64_VERSION_MINOR, 0)
            #else
                #define VX_PLATFORM_MINGW64 VX_VERSION_NUMBER_AVAILABLE
            #endif

        #else // __MINGW32__ only

            #if defined(__MINGW32_VERSION_MAJOR) && defined(__MINGW32_VERSION_MINOR)
                #define VX_PLATFORM_MINGW32 VX_VERSION_NUMBER(__MINGW32_VERSION_MAJOR, __MINGW32_VERSION_MINOR, 0)
            #else
                #define VX_PLATFORM_MINGW32 VX_VERSION_NUMBER_AVAILABLE
            #endif

        #endif

        #define VX_DETAIL_PLATFORM_DETECTED

    #endif // mingw

//=============================================================================
// windows
//=============================================================================

    #if defined(VX_OS_WINDOWS)

    // Windows SDK version

        // MinGW (32-bit), WinCE, and wineg++ don't have a ntverp.h header
        #if !defined(__MINGW32__) && !defined(_WIN32_WCE) && !defined(__WINE__)

            #include <ntverp.h>
            #define VX_PLATFORM_WINDOWS_SDK_VERSION VX_VERSION_NUMBER(0, 0, VER_PRODUCTBUILD)

        #else

            #define VX_PLATFORM_WINDOWS_SDK_VERSION VX_VERSION_NUMBER_NOT_AVAILABLE

        #endif

    // WINAPI_FAMILY support

        // 9200 is Windows SDK 8.0 from ntverp.h, which introduced family support
        #if ((VX_PLATFORM_WINDOWS_SDK_VERSION >= VX_VERSION_NUMBER(0, 0, 9200)) || \
            (defined(__MINGW64__) && defined(__MINGW64_VERSION_MAJOR) && (__MINGW64_VERSION_MAJOR >= 3)))

            #include <winapifamily.h>
            #define VX_DETAIL_WINAPI_FAMILY_SUPPORT

        #endif

    // UWP

        #if defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT) && defined(WINAPI_FAMILY_APP) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)

            #define VX_PLATFORM_WINDOWS_UWP VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // uwp

    // Desktop

        #if (defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT) && defined(WINAPI_FAMILY_DESKTOP_APP) && (WINAPI_FAMILY == WINAPI_FAMILY_DESKTOP_APP)) || \
            !defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT)

            #define VX_PLATFORM_WINDOWS_DESKTOP VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // desktop

    // Phone

        #if defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT) && defined(WINAPI_FAMILY_PHONE_APP) && (WINAPI_FAMILY == WINAPI_FAMILY_PHONE_APP)

            #define VX_PLATFORM_WINDOWS_PHONE VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // phone

    // System

        #if defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT) && defined(WINAPI_FAMILY_SYSTEM) && (WINAPI_FAMILY == WINAPI_FAMILY_SYSTEM)

            #define VX_PLATFORM_WINDOWS_SYSTEM VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // system

    // Server

        #if defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT) && defined(WINAPI_FAMILY_SERVER) && (WINAPI_FAMILY == WINAPI_FAMILY_SERVER)

            #define VX_PLATFORM_WINDOWS_SERVER VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // server

    // Store

        #if defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT) && \
            ((defined(WINAPI_FAMILY_PC_APP) && (WINAPI_FAMILY == WINAPI_FAMILY_PC_APP)) || \
                (defined(WINAPI_FAMILY_APP) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)))

            #define VX_PLATFORM_WINDOWS_STORE VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // store

    // Games (Microsoft GDK, on PC and Xbox)

        #if defined(VX_DETAIL_WINAPI_FAMILY_SUPPORT) && defined(WINAPI_FAMILY_GAMES) && (WINAPI_FAMILY == WINAPI_FAMILY_GAMES)

            #define VX_PLATFORM_WINDOWS_GAMES VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // games

    // Xbox. The GDK defines _GAMING_XBOX for every Xbox target.

        #if defined(_GAMING_XBOX)

            #define VX_PLATFORM_XBOX VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // xbox

    // Runtime (phone or store)

        #if defined(VX_PLATFORM_WINDOWS_PHONE) || defined(VX_PLATFORM_WINDOWS_STORE)

            #define VX_PLATFORM_WINDOWS_RUNTIME VX_VERSION_NUMBER_AVAILABLE
            #define VX_DETAIL_PLATFORM_DETECTED

        #endif // runtime

    // Cleanup

        #undef VX_DETAIL_WINAPI_FAMILY_SUPPORT

    #endif // windows

//=============================================================================
// unknown
//=============================================================================

    #if !defined(VX_DETAIL_PLATFORM_DETECTED)
        #define VX_PLATFORM_UNKNOWN VX_VERSION_NUMBER_AVAILABLE
    #endif

#endif // !VX_PLATFORM_DISABLE_DETECTION

//=============================================================================
// cleanup
//=============================================================================

#undef VX_DETAIL_PLATFORM_DETECTED
