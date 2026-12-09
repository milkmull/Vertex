#pragma once

#include <immintrin.h>
#include <intrin.h>

#include "vertex/config/types.hpp"
#include "vertex/core/_bit/_backends/msvc_x86/caps.hpp"

namespace vx {
namespace bit {
namespace detail {

template <typename Base, typename Derived>
struct bit_ops_msvc_x86 : Base
{
    //=========================================================================
    // popcount
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_X86_HAVE_POPCNT)

    // There is no 8-bit __popcnt; the zero-extended value is counted as 16-bit.
    static VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEXPR int popcount_8(uint8_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEVAL(return base::popcount_8(x);)
        return static_cast<int>(__popcnt16(x));
    }

    static VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEXPR int popcount_16(uint16_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEVAL(return base::popcount_16(x);)
        return static_cast<int>(__popcnt16(x));
    }

    static VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEXPR int popcount_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEVAL(return base::popcount_32(x);)
        return static_cast<int>(__popcnt(x));
    }

    #if defined(VX_DETAIL_BIT_MSVC_X86_HAVE_POPCNT64)

    static VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEXPR int popcount_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEVAL(return base::popcount_64(x);)
        return static_cast<int>(__popcnt64(x));
    }

    #else

    // x86: two 32-bit popcounts.
    static VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEXPR int popcount_64(uint64_t x) noexcept
    {
        return Derived::popcount_32(static_cast<uint32_t>(x)) + Derived::popcount_32(static_cast<uint32_t>(x >> 32));
    }

    #endif

#endif // VX_DETAIL_BIT_MSVC_X86_HAVE_POPCNT

    //=========================================================================
    // countl_zero_nz / countl_zero
    //=========================================================================

    // LZCNT is zero-safe (returns the width for 0), so one instruction serves
    // both forms.

#if defined(VX_DETAIL_BIT_MSVC_X86_HAVE_LZCNT)

    static VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEXPR int countl_zero_nz_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEVAL(return base::countl_zero_nz_32(x);)
        return static_cast<int>(__lzcnt(x));
    }

    static VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEXPR int countl_zero_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEVAL(return base::countl_zero_32(x);)
        return static_cast<int>(__lzcnt(x));
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_X86_HAVE_LZCNT64)

    static VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEXPR int countl_zero_nz_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEVAL(return base::countl_zero_nz_64(x);)
        return static_cast<int>(__lzcnt64(x));
    }

    static VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEXPR int countl_zero_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEVAL(return base::countl_zero_64(x);)
        return static_cast<int>(__lzcnt64(x));
    }

#elif defined(VX_DETAIL_BIT_MSVC_X86_HAVE_SCAN64)

    static VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEXPR int countl_zero_nz_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEVAL(return base::countl_zero_nz_64(x);)
        unsigned long idx = 0;
        _BitScanReverse64(&idx, x);
        return static_cast<int>(idx ^ 63u);
    }

    static VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEXPR int countl_zero_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEVAL(return base::countl_zero_64(x);)
        unsigned long idx = 0;
        return _BitScanReverse64(&idx, x) ? static_cast<int>(idx ^ 63u) : 64;
    }

#endif

    //=========================================================================
    // countr_zero_nz / countr_zero
    //=========================================================================

    // TZCNT is zero-safe (returns the width for 0), so one instruction serves
    // both forms.

#if defined(VX_DETAIL_BIT_MSVC_X86_HAVE_TZCNT)

    static VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEXPR int countr_zero_nz_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEVAL(return base::countr_zero_nz_32(x);)
        return static_cast<int>(_tzcnt_u32(x));
    }

    static VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEXPR int countr_zero_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEVAL(return base::countr_zero_32(x);)
        return static_cast<int>(_tzcnt_u32(x));
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_X86_HAVE_TZCNT64)

    static VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEXPR int countr_zero_nz_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEVAL(return base::countr_zero_nz_64(x);)
        return static_cast<int>(_tzcnt_u64(x));
    }

    static VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEXPR int countr_zero_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEVAL(return base::countr_zero_64(x);)
        return static_cast<int>(_tzcnt_u64(x));
    }

#elif defined(VX_DETAIL_BIT_MSVC_X86_HAVE_SCAN64)

    static VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEXPR int countr_zero_nz_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEVAL(return base::countr_zero_nz_64(x);)
        unsigned long idx = 0;
        _BitScanForward64(&idx, x);
        return static_cast<int>(idx);
    }

    static VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEXPR int countr_zero_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEVAL(return base::countr_zero_64(x);)
        unsigned long idx = 0;
        return _BitScanForward64(&idx, x) ? static_cast<int>(idx) : 64;
    }

#endif

    //=========================================================================
    // log2_floor_64 (x != 0): the bit index is the scan result itself
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_X86_HAVE_SCAN64)

    static VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEXPR int log2_floor_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEVAL(return base::log2_floor_64(x);)
        unsigned long idx = 0;
        _BitScanReverse64(&idx, x);
        return static_cast<int>(idx);
    }

#endif
};

template <typename Base, typename Derived>
struct bit_arch_ops : public bit_ops_msvc_x86<Base, Derived>
{};

} // namespace detail
} // namespace bit
} // namespace vx
