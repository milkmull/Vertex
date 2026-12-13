#pragma once

#include "vertex/config/types.hpp"
#include "vertex/core/_bit/_backends/gcc/caps.hpp"
#include "vertex/core/_bit/_backends/gcc/intrinsics.hpp"

// Every hook below is gated by the macro it calls, so a missing builtin falls
// through to the generic layer. The macros do the argument casts; the
// functions only select them.
//
// The builtins are portable across targets and widths (the compiler lowers the
// 64-bit forms itself on 32-bit targets), so nothing here is split into hi/lo
// halves and Derived is never called back. The parameter stays so the struct
// has the same shape as the other backends.

namespace vx {
namespace bit {
namespace detail {

template <typename Base, typename Derived>
struct bit_ops_gcc : public Base
{
    //=========================================================================
    // bit_cast
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_BIT_CAST)

    template <typename To, typename From>
    static constexpr To bit_cast(const From& src) noexcept
    {
        return VX_DETAIL_BIT_GCC_BIT_CAST(To, src);
    }

#endif

    //=========================================================================
    // byteswap (byteswap_8 is the identity and stays generic)
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_BYTESWAP_16)

    static inline uint16_t byteswap_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_BYTESWAP_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_BYTESWAP_32)

    static inline uint32_t byteswap_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_BYTESWAP_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_BYTESWAP_64)

    static inline uint64_t byteswap_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_BYTESWAP_64(x);
    }

#endif

    //=========================================================================
    // rotates (Clang builtins, total: the count is taken modulo the bit width)
    //
    // GCC has no rotate builtins and inherits the generic version, which it
    // recognizes. rotr is overridden too: generic rotr is rotl(0 - r), an extra
    // negate.
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_ROTL_8)

    static inline uint8_t rotl_8(uint8_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTL_8(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_ROTL_16)

    static inline uint16_t rotl_16(uint16_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTL_16(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_ROTL_32)

    static inline uint32_t rotl_32(uint32_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTL_32(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_ROTL_64)

    static inline uint64_t rotl_64(uint64_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTL_64(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_ROTR_8)

    static inline uint8_t rotr_8(uint8_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTR_8(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_ROTR_16)

    static inline uint16_t rotr_16(uint16_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTR_16(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_ROTR_32)

    static inline uint32_t rotr_32(uint32_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTR_32(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_ROTR_64)

    static inline uint64_t rotr_64(uint64_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_GCC_ROTR_64(x, r);
    }

#endif

    //=========================================================================
    // popcount
    //
    // Clang always; GCC only where the target has a hardware popcount (x86
    // POPCNT, AArch64, RISC-V Zbb), because otherwise it calls into libgcc.
    // Without it the generic SWAR version is inherited.
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_POPCOUNT_8)

    static inline int popcount_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_POPCOUNT_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_POPCOUNT_16)

    static inline int popcount_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_POPCOUNT_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_POPCOUNT_32)

    static inline int popcount_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_POPCOUNT_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_POPCOUNT_64)

    static inline int popcount_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_POPCOUNT_64(x);
    }

#endif

    //=========================================================================
    // log2_floor_nz (x != 0): (width - 1) - clz
    //
    // 8/16-bit inputs are zero-extended, which leaves the index unchanged.
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_8)

    static inline int log2_floor_nz_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_16)

    static inline int log2_floor_nz_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_32)

    static inline int log2_floor_nz_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_64)

    static inline int log2_floor_nz_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_64(x);
    }

#endif

    //=========================================================================
    // countl_zero_nz (x != 0) / countl_zero
    //
    // __builtin_clz serves the nz forms. The total forms use __builtin_clzg
    // (GCC 14+, Clang 19+), so they exist only there and are one instruction
    // where a zero-safe clz exists. Without it the total form stays generic
    // (x == 0 ? width : nz).
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_8)

    static inline int countl_zero_nz_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_16)

    static inline int countl_zero_nz_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_32)

    static inline int countl_zero_nz_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_64)

    static inline int countl_zero_nz_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_64(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_8)

    static inline int countl_zero_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_16)

    static inline int countl_zero_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_32)

    static inline int countl_zero_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTL_ZERO_64)

    static inline int countl_zero_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTL_ZERO_64(x);
    }

#endif

    //=========================================================================
    // countr_zero_nz (x != 0) / countr_zero
    //
    // __builtin_ctz serves the nz forms. The total forms use __builtin_ctzg
    // (GCC 14+, Clang 19+) and otherwise stay generic.
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_8)

    static inline int countr_zero_nz_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_16)

    static inline int countr_zero_nz_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_32)

    static inline int countr_zero_nz_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_64)

    static inline int countr_zero_nz_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_64(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_8)

    static inline int countr_zero_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_16)

    static inline int countr_zero_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_32)

    static inline int countr_zero_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_COUNTR_ZERO_64)

    static inline int countr_zero_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_GCC_COUNTR_ZERO_64(x);
    }

#endif

    //=========================================================================
    // bit_floor_nz / bit_ceil_nz (x != 0)
    //
    // The generic versions smear the highest bit down (about 12 ops for 32
    // bits, a serial chain). With a clz they are one clz plus a shift, so they
    // are overridden per width wherever log2_floor_nz is. The totals
    // (bit_floor / bit_ceil) only call these, so they pick this up.
    //
    // bit_ceil_nz is 1 for x == 1 and 2 << log2_floor(x - 1) otherwise. The
    // shifted value is unsigned, so an unrepresentable result wraps to 0 like
    // the generic version (8/16-bit: the shift is in unsigned int and the
    // narrowing cast wraps it).
    //=========================================================================

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_8)

    static inline uint8_t bit_floor_nz_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(1u << Derived::log2_floor_nz_8(x));
    }

    static inline uint8_t bit_ceil_nz_8(uint8_t x) noexcept
    {
        const unsigned int m = x - 1u;
        return m == 0u ? static_cast<uint8_t>(1) : static_cast<uint8_t>(2u << Derived::log2_floor_nz_8(static_cast<uint8_t>(m)));
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_16)

    static inline uint16_t bit_floor_nz_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(1u << Derived::log2_floor_nz_16(x));
    }

    static inline uint16_t bit_ceil_nz_16(uint16_t x) noexcept
    {
        const unsigned int m = x - 1u;
        return m == 0u ? static_cast<uint16_t>(1) : static_cast<uint16_t>(2u << Derived::log2_floor_nz_16(static_cast<uint16_t>(m)));
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_32)

    static inline uint32_t bit_floor_nz_32(uint32_t x) noexcept
    {
        return static_cast<uint32_t>(1u) << Derived::log2_floor_nz_32(x);
    }

    static inline uint32_t bit_ceil_nz_32(uint32_t x) noexcept
    {
        const uint32_t m = x - 1u;
        return m == 0u ? static_cast<uint32_t>(1) : (static_cast<uint32_t>(2u) << Derived::log2_floor_nz_32(m));
    }

#endif

#if defined(VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_64)

    static inline uint64_t bit_floor_nz_64(uint64_t x) noexcept
    {
        return static_cast<uint64_t>(1u) << Derived::log2_floor_nz_64(x);
    }

    static inline uint64_t bit_ceil_nz_64(uint64_t x) noexcept
    {
        const uint64_t m = x - 1ull;
        return m == 0ull ? static_cast<uint64_t>(1) : (static_cast<uint64_t>(2u) << Derived::log2_floor_nz_64(m));
    }

#endif
};

template <typename Base, typename Derived>
struct bit_compiler_ops : bit_ops_gcc<Base, Derived>
{};

} // namespace detail
} // namespace bit
} // namespace vx
