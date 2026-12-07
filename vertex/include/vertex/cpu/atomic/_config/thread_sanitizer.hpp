#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/config/macro.hpp"

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/config.hpp

#if defined(__SANITIZE_THREAD__) || VX_HAS_FEATURE(thread_sanitizer)
    #define VX_DETAIL_CPU_ATOMIC_TSAN 1
#endif

// Instrumentation macros to make TSan aware of the memory order semantics of asm blocks
#if defined(VX_DETAIL_CPU_ATOMIC_TSAN)

extern "C" void __tsan_acquire(void*);
extern "C" void __tsan_release(void*);

    #define VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(ptr, mo) \
        { \
            if ((static_cast<unsigned int>(mo) & static_cast<unsigned int>(memory_order::acquire)) != 0u) \
                __tsan_acquire((void*)(ptr)); \
        }
    #define VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(ptr, mo) \
        { \
            if ((static_cast<unsigned int>(mo) & static_cast<unsigned int>(memory_order::release)) != 0u) \
                __tsan_release((void*)(ptr)); \
        }

#else // defined(VX_DETAIL_CPU_ATOMIC_TSAN)

    #define VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(ptr, mo)
    #define VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(ptr, mo)

#endif // defined(VX_DETAIL_CPU_ATOMIC_TSAN)
