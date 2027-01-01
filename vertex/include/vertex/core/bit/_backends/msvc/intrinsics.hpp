#pragma once

#include "vertex/config/compiler.hpp"
#include "vertex/config/macro.hpp"
#include "vertex/core/bit/_backends/msvc/caps.hpp"
#include "vertex/core/types.hpp"

//=========================================================================
// Headers
//=========================================================================

// Before MSVC 2005 (1400) there is no <intrin.h>. The only intrinsics this
// backend can use there are the byteswap and 32/64-bit rotate ones, and those
// are declared by the CRT in <stdlib.h> (declared by hand they would clash
// with its _CRTIMP/__cdecl declarations). Everything else needs <intrin.h>,
// and caps.hpp leaves it undefined on those versions.
#include <stdlib.h>

#if defined(_MSC_VER) && _MSC_VER >= 1400
    #include <intrin.h>
#endif

//=========================================================================
// #pragma intrinsic
//=========================================================================

// Without it the byteswap/rotate/scan functions are only inlined when the
// optimizer is on (/Oi); with it they are inlined always. Only genuine MSVC
// needs (and understands) the pragma. Compilers that merely define _MSC_VER
// (clang-cl, Intel) skip it, which is why the guard is VX_COMPILER_MSVC and
// not _MSC_VER. The ARM64 _Count* intrinsics exist only as intrinsics, so they
// need no pragma.
#if defined(VX_COMPILER_MSVC)

    #if defined(VX_DETAIL_BIT_MSVC_HAVE_BYTESWAP)
        #pragma intrinsic(_byteswap_ushort)
        #pragma intrinsic(_byteswap_ulong)
        #pragma intrinsic(_byteswap_uint64)
    #endif

    #if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTL)
        #pragma intrinsic(_rotl)
        #pragma intrinsic(_rotl64)
    #endif

    #if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTR)
        #pragma intrinsic(_rotr)
        #pragma intrinsic(_rotr64)
    #endif

    // _rotl8/_rotl16 and the _rotr equivalents arrived with <intrin.h> (2005).
    #if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTL_SMALL)
        #pragma intrinsic(_rotl8)
        #pragma intrinsic(_rotl16)
    #endif

    #if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTR_SMALL)
        #pragma intrinsic(_rotr8)
        #pragma intrinsic(_rotr16)
    #endif

    #if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN32)
        #pragma intrinsic(_BitScanForward)
        #pragma intrinsic(_BitScanReverse)
    #endif

    #if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN64)
        #pragma intrinsic(_BitScanForward64)
        #pragma intrinsic(_BitScanReverse64)
    #endif

#endif // defined(VX_COMPILER_MSVC)

//=========================================================================
// byteswap: _byteswap_ushort / _byteswap_ulong / _byteswap_uint64
//=========================================================================

// _byteswap_ulong takes `unsigned long`, which is 32-bit on all Windows
// targets. byteswap_8 is the identity and stays generic.
#if defined(VX_DETAIL_BIT_MSVC_HAVE_BYTESWAP)

    #define VX_DETAIL_BIT_MSVC_BYTESWAP_16(x) static_cast<uint16_t>(_byteswap_ushort(static_cast<unsigned short>(x)))
    #define VX_DETAIL_BIT_MSVC_BYTESWAP_32(x) static_cast<uint32_t>(_byteswap_ulong(static_cast<unsigned long>(x)))
    #define VX_DETAIL_BIT_MSVC_BYTESWAP_64(x) static_cast<uint64_t>(_byteswap_uint64(static_cast<unsigned __int64>(x)))

#endif

//=========================================================================
// rotates (total: the count is masked to the bit width before the call)
//=========================================================================

// _rotl/_rotl64 take an `int` count, _rotl8/_rotl16 an `unsigned char` count.
// rotr is provided too: generic rotr is rotl(0 - r), an extra negate.
// The 8/16-bit forms have their own capability because they need <intrin.h>.
#if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTL)

    #define VX_DETAIL_BIT_MSVC_ROTL_32(x, r) \
        static_cast<uint32_t>(_rotl(static_cast<unsigned int>(x), static_cast<int>((r) & 31u)))
    #define VX_DETAIL_BIT_MSVC_ROTL_64(x, r) \
        static_cast<uint64_t>(_rotl64(static_cast<unsigned __int64>(x), static_cast<int>((r) & 63u)))

#endif

#if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTL_SMALL)

    #define VX_DETAIL_BIT_MSVC_ROTL_8(x, r) \
        static_cast<uint8_t>(_rotl8(static_cast<unsigned char>(x), static_cast<unsigned char>((r) & 7u)))
    #define VX_DETAIL_BIT_MSVC_ROTL_16(x, r) \
        static_cast<uint16_t>(_rotl16(static_cast<unsigned short>(x), static_cast<unsigned char>((r) & 15u)))

#endif

#if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTR)

    #define VX_DETAIL_BIT_MSVC_ROTR_32(x, r) \
        static_cast<uint32_t>(_rotr(static_cast<unsigned int>(x), static_cast<int>((r) & 31u)))
    #define VX_DETAIL_BIT_MSVC_ROTR_64(x, r) \
        static_cast<uint64_t>(_rotr64(static_cast<unsigned __int64>(x), static_cast<int>((r) & 63u)))

#endif

#if defined(VX_DETAIL_BIT_MSVC_HAVE_ROTR_SMALL)

    #define VX_DETAIL_BIT_MSVC_ROTR_8(x, r) \
        static_cast<uint8_t>(_rotr8(static_cast<unsigned char>(x), static_cast<unsigned char>((r) & 7u)))
    #define VX_DETAIL_BIT_MSVC_ROTR_16(x, r) \
        static_cast<uint16_t>(_rotr16(static_cast<unsigned short>(x), static_cast<unsigned char>((r) & 15u)))

#endif

//=========================================================================
// Bit scans: the out parameter makes these functions, not expressions.
// x != 0 for every call; the index is left at 0 otherwise.
//=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN32)

namespace vx {
namespace bit {
namespace detail {
namespace msvc_intrin {

inline int scan_reverse_32(uint32_t x) noexcept
{
    unsigned long index = 0;
    _BitScanReverse(&index, static_cast<unsigned long>(x));
    return static_cast<int>(index);
}

inline int scan_forward_32(uint32_t x) noexcept
{
    unsigned long index = 0;
    _BitScanForward(&index, static_cast<unsigned long>(x));
    return static_cast<int>(index);
}

} // namespace msvc_intrin
} // namespace detail
} // namespace bit
} // namespace vx

    #define VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_32(x) ::vx::bit::detail::msvc_intrin::scan_reverse_32(static_cast<uint32_t>(x))
    #define VX_DETAIL_BIT_MSVC_INTRIN_SCAN_FORWARD_32(x) ::vx::bit::detail::msvc_intrin::scan_forward_32(static_cast<uint32_t>(x))

#endif

#if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN64)

namespace vx {
namespace bit {
namespace detail {
namespace msvc_intrin {

inline int scan_reverse_64(uint64_t x) noexcept
{
    unsigned long index = 0;
    _BitScanReverse64(&index, static_cast<unsigned __int64>(x));
    return static_cast<int>(index);
}

inline int scan_forward_64(uint64_t x) noexcept
{
    unsigned long index = 0;
    _BitScanForward64(&index, static_cast<unsigned __int64>(x));
    return static_cast<int>(index);
}

} // namespace msvc_intrin
} // namespace detail
} // namespace bit
} // namespace vx

    #define VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_64(x) ::vx::bit::detail::msvc_intrin::scan_reverse_64(static_cast<uint64_t>(x))
    #define VX_DETAIL_BIT_MSVC_INTRIN_SCAN_FORWARD_64(x) ::vx::bit::detail::msvc_intrin::scan_forward_64(static_cast<uint64_t>(x))

#endif

//=========================================================================
// popcount (ARM32 has none and keeps the generic SWAR version)
//=========================================================================

// There are no 8/16-bit forms: the zero-extended value is counted.

#if defined(VX_DETAIL_BIT_MSVC_HAVE_POPCNT)

    #define VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_32(x) static_cast<int>(__popcnt(static_cast<unsigned int>(x)))

    #if defined(VX_DETAIL_BIT_MSVC_ARCH_X64)

        #define VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_64(x) static_cast<int>(__popcnt64(static_cast<unsigned __int64>(x)))

    #else

        // 32-bit target: count the halves
        #define VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_64(x) \
            (VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_32(static_cast<uint32_t>(x)) + VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_32(static_cast<uint32_t>((x) >> 32)))

    #endif

    #if defined(__AVX__)

        // /arch:AVX and above guarantee POPCNT
        #define VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_OR(popcnt, fallback) popcnt

    #else

// set by the CRT at startup to the highest instruction set the CPU supports.
// 2 (__ISA_AVAILABLE_SSE42) and above include POPCNT.
extern "C" int __isa_available;

        #define VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_OR(popcnt, fallback) (__isa_available >= 2 ? popcnt : fallback)

    #endif

    // Base is the base class of the backend, so these only work inside of it.
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_8(x) \
        VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_OR(VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_32(static_cast<uint8_t>(x)), Base::popcount_8(x))
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_16(x) \
        VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_OR(VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_32(static_cast<uint16_t>(x)), Base::popcount_16(x))
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_32(x) \
        VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_OR(VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_32(x), Base::popcount_32(x))
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_64(x) \
        VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_OR(VX_DETAIL_BIT_MSVC_INTRIN_POPCNT_64(x), Base::popcount_64(x))

#elif defined(VX_DETAIL_BIT_MSVC_HAVE_COB) && defined(VX_DETAIL_BIT_MSVC_HAVE_COB64)

    // part of the ARM64 baseline, so there is nothing to check
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_8(x)  static_cast<int>(_CountOneBits(static_cast<unsigned long>(static_cast<uint8_t>(x))))
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_16(x) static_cast<int>(_CountOneBits(static_cast<unsigned long>(static_cast<uint16_t>(x))))
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_32(x) static_cast<int>(_CountOneBits(static_cast<unsigned long>(x)))
    #define VX_DETAIL_BIT_MSVC_POPCOUNT_64(x) static_cast<int>(_CountOneBits64(static_cast<unsigned __int64>(x)))

#endif

//=========================================================================
// log2_floor_nz (x != 0): the scan result is the answer
//=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN32)

    // 8/16-bit inputs are zero-extended, which leaves the index unchanged.
    #define VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_8(x)  VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_32(static_cast<uint8_t>(x))
    #define VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_16(x) VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_32(static_cast<uint16_t>(x))
    #define VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_32(x) VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_32(x)

#endif

#if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN64)
    #define VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_64(x) VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_64(x)
#endif

//=========================================================================
// countl_zero_nz (x != 0) / countl_zero
//=========================================================================

// Where a zero-safe CLZ exists (ARM64), one instruction serves both forms.
// Narrow types are widened to 32-bit and the extra width is subtracted.
// Everywhere else only the _nz form is provided (via the scan), and the zero
// test is inherited from the generic layer.

#if defined(VX_DETAIL_BIT_MSVC_HAVE_CLZ)

    #define VX_DETAIL_BIT_MSVC_INTRIN_CLZ_32(x) static_cast<int>(_CountLeadingZeros(static_cast<unsigned long>(x)))

    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_8(x)  (VX_DETAIL_BIT_MSVC_INTRIN_CLZ_32(static_cast<uint8_t>(x)) - 24)
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_16(x) (VX_DETAIL_BIT_MSVC_INTRIN_CLZ_32(static_cast<uint16_t>(x)) - 16)
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_32(x) VX_DETAIL_BIT_MSVC_INTRIN_CLZ_32(x)

    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_8(x)  VX_DETAIL_BIT_MSVC_COUNTL_ZERO_8(x)
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_16(x) VX_DETAIL_BIT_MSVC_COUNTL_ZERO_16(x)
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_32(x) VX_DETAIL_BIT_MSVC_COUNTL_ZERO_32(x)

#elif defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN32)

    // No native clz: the scan, zero test inherited.
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_8(x)  (7 - VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_32(static_cast<uint8_t>(x)))
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_16(x) (15 - VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_32(static_cast<uint16_t>(x)))
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_32(x) (31 - VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_32(x))

#endif

#if defined(VX_DETAIL_BIT_MSVC_HAVE_CLZ64)

    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_64(x)    static_cast<int>(_CountLeadingZeros64(static_cast<unsigned __int64>(x)))
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_64(x) VX_DETAIL_BIT_MSVC_COUNTL_ZERO_64(x)

#elif defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN64)

    // 64-bit target without a native 64-bit clz (x64): the scan, zero test inherited.
    #define VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_64(x) (63 - VX_DETAIL_BIT_MSVC_INTRIN_SCAN_REVERSE_64(x))

#endif

//=========================================================================
// countr_zero_nz (x != 0)
//=========================================================================

// _BitScanForward already returns the count, so it serves every target. On
// ARM64 it lowers to RBIT + CLZ, which is shorter than the ~x & (x - 1)
// identity. There is no total form here: the zero test is inherited from the
// generic layer.

#if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN32)

    #define VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_8(x)  VX_DETAIL_BIT_MSVC_INTRIN_SCAN_FORWARD_32(static_cast<uint8_t>(x))
    #define VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_16(x) VX_DETAIL_BIT_MSVC_INTRIN_SCAN_FORWARD_32(static_cast<uint16_t>(x))
    #define VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_32(x) VX_DETAIL_BIT_MSVC_INTRIN_SCAN_FORWARD_32(x)

#endif

#if defined(VX_DETAIL_BIT_MSVC_HAVE_SCAN64)

    #define VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_64(x) VX_DETAIL_BIT_MSVC_INTRIN_SCAN_FORWARD_64(x)

#endif

//=========================================================================
// bit_cast
//=========================================================================

// __builtin_bit_cast: VS 2019 16.7 (_MSC_VER 1927). It is constexpr, so it
// needs no constant-evaluation routing.
#if defined(VX_DETAIL_BIT_MSVC_HAVE_BUILTIN_BIT_CAST)
    #define VX_DETAIL_BIT_MSVC_BIT_CAST(T, src) __builtin_bit_cast(T, src)
#endif
