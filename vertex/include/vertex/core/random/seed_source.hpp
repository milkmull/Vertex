#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/architecture.hpp"
#include "vertex/config/compiler.hpp"

#if defined(VX_COMPILER_MSVC)
    #include <intrin.h>
#endif

namespace vx {
namespace random {

namespace detail {

// CPU cycle or timer counter, or 0 where there is none we can read without the OS
inline uint64_t seed_counter() noexcept
{
#if defined(VX_COMPILER_MSVC) && defined(VX_ARCH_X86)
    return __rdtsc();
#elif defined(VX_COMPILER_MSVC) && defined(VX_ARCH_ARM64)
    // 0x5F02 is CNTVCT_EL0, the name for it lives in the Windows headers
    return static_cast<uint64_t>(_ReadStatusReg(0x5F02));
#elif defined(VX_ARCH_X86)
    return __builtin_ia32_rdtsc();
#elif defined(VX_ARCH_ARM64)
    uint64_t value;
    __asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(value));
    return value;
#else
    return 0;
#endif
}

// SplitMix64 finalizer: every input bit affects every output bit
inline uint64_t seed_mix(uint64_t x) noexcept
{
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

} // namespace detail

// A seed source is any type with `uint64_t operator()()`. basic_rng takes one as a
// template parameter, the way containers take an allocator.
//
// The default makes no OS calls. It mixes the CPU counter with a stack and a code
// address (randomized by the OS where ASLR is on). This is enough to make runs
// differ, but it is predictable: do not use it for anything security related.
// Where no counter is readable, such as WebAssembly, it can repeat.
struct default_seed_source
{
    uint64_t operator()() const noexcept
    {
        const uint64_t local = 0;

        uint64_t seed = detail::seed_mix(detail::seed_counter());
        seed = detail::seed_mix(seed ^ static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&local)));
        seed = detail::seed_mix(seed ^ static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&detail::seed_mix)));
        return seed;
    }
};

} // namespace random
} // namespace vx
