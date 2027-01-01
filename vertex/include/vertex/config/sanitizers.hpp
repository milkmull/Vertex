#pragma once

#include "vertex/config/feature_detection.hpp"

//=========================================================================
// Sanitizers
//=========================================================================

// Each macro is 1 if this file is compiled with the sanitizer, else 0.
// GCC and MSVC define __SANITIZE_*__. Clang uses __has_feature.

#if defined(__SANITIZE_ADDRESS__) || VX_HAS_FEATURE(address_sanitizer)
    #define VX_HAVE_ASAN 1
#else
    #define VX_HAVE_ASAN 0
#endif

#if defined(__SANITIZE_THREAD__) || VX_HAS_FEATURE(thread_sanitizer)
    #define VX_HAVE_TSAN 1
#else
    #define VX_HAVE_TSAN 0
#endif

// Clang only
#if VX_HAS_FEATURE(memory_sanitizer)
    #define VX_HAVE_MSAN 1
#else
    #define VX_HAVE_MSAN 0
#endif
