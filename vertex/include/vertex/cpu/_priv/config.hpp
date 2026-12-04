#pragma once

// https://github.com/boostorg/atomic/blob/8903e3ab03ab2f08c287608f204770f70cd1d6e9/include/boost/atomic/detail/platform.hpp

#if defined(__GNUC__) && defined(__arm__)

    // Newer gcc versions define __ARM_ARCH. Older ones don't, so we have to deduce ARM arch version from a bunch of version-specific macros.
    #if defined(__ARM_ARCH)

        #define VX_CPU_PRIV_ARM_ARCH __ARM_ARCH

    #elif defined(__ARM_ARCH_8A__)

        #define VX_CPU_PRIV_ARM_ARCH 8

    #elif defined(__ARM_ARCH_7__) || defined(__ARM_ARCH_7A__) || \
        defined(__ARM_ARCH_7R__) || defined(__ARM_ARCH_7M__) || \
        defined(__ARM_ARCH_7EM__) || defined(__ARM_ARCH_7S__)

        #define VX_CPU_PRIV_ARM_ARCH 7

    #elif defined(__ARM_ARCH_6__) || defined(__ARM_ARCH_6J__) || \
        defined(__ARM_ARCH_6K__) || defined(__ARM_ARCH_6Z__) || \
        defined(__ARM_ARCH_6ZK__)

        #define VX_CPU_PRIV_ARM_ARCH 6

    #else

        // We are not interested in older versions - they don't support atomic ops
        #define VX_CPU_PRIV_ARM_ARCH 0

    #endif

#endif // defined(__GNUC__) && defined(__arm__)
