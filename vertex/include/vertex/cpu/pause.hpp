#pragma once

#include "vertex/config/attributes.hpp"

#if defined(_MSC_VER)
    #include <intrin.h>
#endif

namespace vx {
namespace cpu {

// https://github.com/libsdl-org/SDL/blob/main/include/SDL3/SDL_atomic.h#L346

VX_FORCE_INLINE void pause() noexcept
{
//#if defined(_MSC_VER)
//
//    VX_COMPILER_BARRIER();
//
//    // ARM64EC defines _M_AMD64/_M_X64 as well, so test ARM first.
//    #if defined(_M_ARM64) || defined(_M_ARM64EC)
//    __isb(0xF); // ISB SY
//    #elif defined(_M_ARM)
//    __yield();
//    #elif defined(_M_AMD64) || defined(_M_X64) || defined(_M_IX86)
//    _mm_pause();
//    #endif
//
//    VX_COMPILER_BARRIER();
//
//#elif defined(__GNUC__) || defined(__clang__)
//
//    #if defined(__i386__) || defined(__x86_64__)
//    __asm__ __volatile__("pause" ::: "memory");
//    #elif defined(__aarch64__)
//    __asm__ __volatile__("isb" ::: "memory");
//    #elif (defined(__ARM_ARCH) && __ARM_ARCH >= 8) || defined(__ARM_ARCH_8A__)
//    // 32 bit ARM. YIELD assembles from ARMv6K on, but only ARMv8 is
//    // enabled here (conservative).
//    __asm__ __volatile__("yield" ::: "memory");
//    #elif defined(__POWERPC__) || defined(__PPC__)
//        // "or 27,27,27" is the yield pseudo-instruction.
//        #if defined(__APPLE__)
//    __asm__ __volatile__("or r27,r27,r27" ::: "memory");
//        #else
//    __asm__ __volatile__("or 27,27,27" ::: "memory");
//        #endif
//    #elif defined(__riscv) && (__riscv_xlen == 64)
//        #if defined(__riscv_zihintpause)
//    __asm__ __volatile__("pause" ::: "memory");
//        #else
//    // Raw encoding of PAUSE; executes as a harmless hint on cores
//    // without Zihintpause.
//    __asm__ __volatile__(".4byte 0x100000F" ::: "memory");
//        #endif
//    #elif defined(sun) || defined(__sun)
//    smt_pause();
//    #else
//    VX_COMPILER_BARRIER();
//    #endif
//
//#elif defined(sun) || defined(__sun)
//
//    smt_pause();
//
//#else
//
//    VX_COMPILER_BARRIER();
//
//#endif
}

} // namespace cpu
} // namespace vx
