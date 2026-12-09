#pragma once

#include <intrin.h>

#include "vertex/config/types.hpp"
#include "vertex/core/_bit/_backends/msvc/caps.hpp"
#include "vertex/core/_bit/_common/bit_ops_log2_based.hpp"

namespace vx {
namespace bit {
namespace detail {

template <typename Derived>
struct bit_ops_msvc : public bit_ops_log2_based<Derived>
{
    using base = bit_ops_log2_based<Derived>;

    //=========================================================================
    // bit_cast (constexpr)
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_HAVE_BUILTIN_BIT_CAST)
    template <typename To, typename From>
    static constexpr To bit_cast(const From& src) noexcept
    {
        return __builtin_bit_cast(To, src);
    }
#endif

    //=========================================================================
    // byteswap (byteswap_8 is the identity in generic)
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_HAVE_BYTESWAP)
    static VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEXPR uint16_t byteswap_16(uint16_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEVAL(return base::byteswap_16(x);)
        return static_cast<uint16_t>(_byteswap_ushort(x));
    }

    static VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEXPR uint32_t byteswap_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEVAL(return base::byteswap_32(x);)
        return static_cast<uint32_t>(_byteswap_ulong(static_cast<unsigned long>(x)));
    }

    static VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEXPR uint64_t byteswap_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEVAL(return base::byteswap_64(x);)
        return static_cast<uint64_t>(_byteswap_uint64(static_cast<unsigned __int64>(x)));
    }
#endif

    //=========================================================================
    // rotl / rotr (r is in [0, digits - 1])
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTATE)
    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint8_t rotl_8(uint8_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotl_8(x, r);)
        return static_cast<uint8_t>(_rotl8(x, static_cast<unsigned char>(r)));
    }

    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint16_t rotl_16(uint16_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotl_16(x, r);)
        return static_cast<uint16_t>(_rotl16(x, static_cast<unsigned char>(r)));
    }

    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint32_t rotl_32(uint32_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotl_32(x, r);)
        return static_cast<uint32_t>(_rotl(x, static_cast<int>(r)));
    }

    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint64_t rotl_64(uint64_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotl_64(x, r);)
        return static_cast<uint64_t>(_rotl64(x, static_cast<int>(r)));
    }

    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint8_t rotr_8(uint8_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotr_8(x, r);)
        return static_cast<uint8_t>(_rotr8(x, static_cast<unsigned char>(r)));
    }

    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint16_t rotr_16(uint16_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotr_16(x, r);)
        return static_cast<uint16_t>(_rotr16(x, static_cast<unsigned char>(r)));
    }

    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint32_t rotr_32(uint32_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotr_32(x, r);)
        return static_cast<uint32_t>(_rotr(x, static_cast<int>(r)));
    }

    static VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR uint64_t rotr_64(uint64_t x, unsigned int r) noexcept
    {
        VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(return base::rotr_64(x, r);)
        return static_cast<uint64_t>(_rotr64(x, static_cast<int>(r)));
    }
#endif

    //=========================================================================
    // Scans: _BitScanForward / _BitScanReverse
    //=========================================================================
    //
    // The 32-bit scans are the base. 8/16-bit widen to 32-bit (zero-extended),
    // and the 64-bit versions split into hi/lo halves; the arch layers override
    // the 32-bit and 64-bit forms with native instructions where they exist.
    // The widening and splitting calls go through Derived, so those overrides
    // are picked up.

#if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN32)

    // countl_zero_nz (x != 0)

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_nz_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_SCAN32_CONSTEVAL(return base::countl_zero_nz_32(x);)
        unsigned long idx = 0;
        _BitScanReverse(&idx, x);
        return static_cast<int>(idx ^ 31u);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_nz_16(uint16_t x) noexcept
    {
        return Derived::countl_zero_nz_32(x) - 16;
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_nz_8(uint8_t x) noexcept
    {
        return Derived::countl_zero_nz_32(x) - 24;
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_nz_64(uint64_t x) noexcept
    {
        const uint32_t hi = static_cast<uint32_t>(x >> 32);
        const uint32_t lo = static_cast<uint32_t>(x);
        return hi != 0 ? Derived::countl_zero_nz_32(hi) : 32 + Derived::countl_zero_nz_32(lo);
    }

    // countr_zero_nz (x != 0)

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_nz_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_SCAN32_CONSTEVAL(return base::countr_zero_nz_32(x);)
        unsigned long idx = 0;
        _BitScanForward(&idx, x);
        return static_cast<int>(idx);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_nz_16(uint16_t x) noexcept
    {
        return Derived::countr_zero_nz_32(x);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_nz_8(uint8_t x) noexcept
    {
        return Derived::countr_zero_nz_32(x);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_nz_64(uint64_t x) noexcept
    {
        const uint32_t hi = static_cast<uint32_t>(x >> 32);
        const uint32_t lo = static_cast<uint32_t>(x);
        return lo != 0 ? Derived::countr_zero_nz_32(lo) : 32 + Derived::countr_zero_nz_32(hi);
    }

    // countl_zero (zero-safe). The scan's return value is the zero test, so
    // there is no separate compare.

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_SCAN32_CONSTEVAL(return base::countl_zero_32(x);)
        unsigned long idx = 0;
        return _BitScanReverse(&idx, x) ? static_cast<int>(idx ^ 31u) : 32;
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_16(uint16_t x) noexcept
    {
        return Derived::countl_zero_32(x) - 16;
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_8(uint8_t x) noexcept
    {
        return Derived::countl_zero_32(x) - 24;
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countl_zero_64(uint64_t x) noexcept
    {
        const uint32_t hi = static_cast<uint32_t>(x >> 32);
        const uint32_t lo = static_cast<uint32_t>(x);
        return hi != 0 ? Derived::countl_zero_nz_32(hi) : 32 + Derived::countl_zero_32(lo);
    }

    // countr_zero (zero-safe). 8/16-bit OR in a sentinel bit so zero gives the
    // width without a branch.

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_SCAN32_CONSTEVAL(return base::countr_zero_32(x);)
        unsigned long idx = 0;
        return _BitScanForward(&idx, x) ? static_cast<int>(idx) : 32;
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_16(uint16_t x) noexcept
    {
        return Derived::countr_zero_nz_32(static_cast<uint32_t>(x) | 0x10000u);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_8(uint8_t x) noexcept
    {
        return Derived::countr_zero_nz_32(static_cast<uint32_t>(x) | 0x100u);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int countr_zero_64(uint64_t x) noexcept
    {
        const uint32_t hi = static_cast<uint32_t>(x >> 32);
        const uint32_t lo = static_cast<uint32_t>(x);
        return lo != 0 ? Derived::countr_zero_nz_32(lo) : 32 + Derived::countr_zero_32(hi);
    }

    // log2_floor (x != 0). The bit index is the scan result itself, with no
    // xor / subtract. The ARM layers inherit this: _BitScanReverse already
    // lowers to a CLZ-based sequence there.

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int log2_floor_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_SCAN32_CONSTEVAL(return base::log2_floor_32(x);)
        unsigned long idx = 0;
        _BitScanReverse(&idx, x);
        return static_cast<int>(idx);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int log2_floor_16(uint16_t x) noexcept
    {
        return Derived::log2_floor_32(x);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int log2_floor_8(uint8_t x) noexcept
    {
        return Derived::log2_floor_32(x);
    }

    static VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR int log2_floor_64(uint64_t x) noexcept
    {
        const uint32_t hi = static_cast<uint32_t>(x >> 32);
        const uint32_t lo = static_cast<uint32_t>(x);
        return hi != 0 ? 32 + Derived::log2_floor_32(hi) : Derived::log2_floor_32(lo);
    }

#endif // VX_DETAIL_BIT_MSVC_HAVE_SCAN32
};

template <typename Derived>
struct bit_compiler_ops : public bit_ops_msvc<Derived>
{};

} // namespace detail
} // namespace bit
} // namespace vx
