#pragma once

#include "vertex/core/bit/_common/bit_ops.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_trivially_constructible.hpp"
#include "vertex/core/traits/is_trivially_copyable.hpp"
#include "vertex/core/traits/is_unsigned.hpp"

namespace vx {
namespace bit {

namespace detail {

// clang-format off
template <typename T>
struct is_bit_unsigned : traits::bool_constant<
    traits::is_unsigned_int<T>::value &&
    !traits::is_same<T, bool>::value>
{};
// clang-format on

template <typename T, size_t Bits>
struct is_n_bit
{
    static constexpr bool value = is_bit_unsigned<T>::value && (sizeof(T) * 8 == Bits);
};

template <typename T>
struct is_u8_bit : is_n_bit<T, 8>
{};

template <typename T>
struct is_u16_bit : is_n_bit<T, 16>
{};

template <typename T>
struct is_u32_bit : is_n_bit<T, 32>
{};

template <typename T>
struct is_u64_bit : is_n_bit<T, 64>
{};

#define VX_DETAIL_BIT_ENABLE_8(T)  VX_REQUIRES(detail::is_u8_bit<T>::value)
#define VX_DETAIL_BIT_ENABLE_16(T) VX_REQUIRES(detail::is_u16_bit<T>::value)
#define VX_DETAIL_BIT_ENABLE_32(T) VX_REQUIRES(detail::is_u32_bit<T>::value)
#define VX_DETAIL_BIT_ENABLE_64(T) VX_REQUIRES(detail::is_u64_bit<T>::value)

} // namespace detail

//=============================================================================
// bit_cast
//=============================================================================

#if !defined(VX_DETAIL_BIT_CAST_CONSTEXPR)
    #define VX_DETAIL_BIT_CAST_CONSTEXPR
#endif

template <typename To, typename From, VX_REQUIRES(sizeof(To) == sizeof(From) && traits::is_trivially_copyable<From>::value && traits::is_trivially_copyable<To>::value)>
VX_DETAIL_BIT_CAST_CONSTEXPR To bit_cast(const From& src) noexcept
{
    static_assert(traits::is_trivially_constructible<To>::value,
        "This implementation additionally requires "
        "destination type to be trivially constructible");

    return detail::bit_ops::template bit_cast<To>(src);
}

//=============================================================================
// byteswap
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T byteswap(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::byteswap_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T byteswap(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::byteswap_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T byteswap(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::byteswap_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T byteswap(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::byteswap_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_reverse
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_reverse(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_reverse_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_reverse_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_reverse(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_reverse_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_reverse_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_reverse(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_reverse_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_reverse_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_reverse(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_reverse_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_reverse_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// popcount
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int popcount(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::popcount_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int popcount(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::popcount_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int popcount(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::popcount_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int popcount(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::popcount_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// parity
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr bool parity(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::generic_ops::parity_8(static_cast<uint8_t>(x));
    }
    return detail::bit_ops::parity_8(static_cast<uint8_t>(x));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool parity(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::generic_ops::parity_16(static_cast<uint16_t>(x));
    }
    return detail::bit_ops::parity_16(static_cast<uint16_t>(x));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool parity(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::generic_ops::parity_32(static_cast<uint32_t>(x));
    }
    return detail::bit_ops::parity_32(static_cast<uint32_t>(x));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool parity(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::generic_ops::parity_64(static_cast<uint64_t>(x));
    }
    return detail::bit_ops::parity_64(static_cast<uint64_t>(x));
}

//=============================================================================
// has_single_bit
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_8(static_cast<uint8_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_16(static_cast<uint16_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_32(static_cast<uint32_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_64(static_cast<uint64_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countl_zero
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countl_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countl_one
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countl_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countr_zero
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countr_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_zero(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countr_one
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countr_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_one(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_width
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int bit_width(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::bit_width_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int bit_width(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::bit_width_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int bit_width(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::bit_width_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int bit_width(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::bit_width_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// log2_floor
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int log2_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int log2_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int log2_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int log2_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// log2_ceil
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int log2_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_ceil_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_ceil_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int log2_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_ceil_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_ceil_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int log2_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_ceil_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_ceil_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int log2_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_ceil_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_ceil_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_floor
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_floor(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_ceil
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// rotl
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T rotl(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (8u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotl_8(static_cast<uint8_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotl_8(static_cast<uint8_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T rotl(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (16u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotl_16(static_cast<uint16_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotl_16(static_cast<uint16_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T rotl(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (32u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotl_32(static_cast<uint32_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotl_32(static_cast<uint32_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T rotl(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (64u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotl_64(static_cast<uint64_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotl_64(static_cast<uint64_t>(x), r));
}

//=============================================================================
// rotr
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T rotr(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (8u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotr_8(static_cast<uint8_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotr_8(static_cast<uint8_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T rotr(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (16u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotr_16(static_cast<uint16_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotr_16(static_cast<uint16_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T rotr(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (32u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotr_32(static_cast<uint32_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotr_32(static_cast<uint32_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T rotr(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (64u - 1u);
    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::rotr_64(static_cast<uint64_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotr_64(static_cast<uint64_t>(x), r));
}

//=============================================================================
// has_single_bit_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr bool has_single_bit_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool has_single_bit_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool has_single_bit_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool has_single_bit_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countl_zero_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countl_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countr_zero_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countr_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countl_one_nmax
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countl_one_nmax(T x) noexcept
{
    VX_ASSERT(x != 0xFF);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nmax_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nmax_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_one_nmax(T x) noexcept
{
    VX_ASSERT(x != 0xFFFF);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nmax_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nmax_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_one_nmax(T x) noexcept
{
    VX_ASSERT(x != 0xFFFFFFFFul);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nmax_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nmax_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_one_nmax(T x) noexcept
{
    VX_ASSERT(x != 0xFFFFFFFFFFFFFFFFull);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nmax_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nmax_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countr_one_nmax
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countr_one_nmax(T x) noexcept
{
    VX_ASSERT(x != static_cast<T>(~static_cast<T>(0)));

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nmax_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nmax_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_one_nmax(T x) noexcept
{
    VX_ASSERT(x != static_cast<T>(~static_cast<T>(0)));

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nmax_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nmax_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_one_nmax(T x) noexcept
{
    VX_ASSERT(x != static_cast<T>(~static_cast<T>(0)));

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nmax_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nmax_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_one_nmax(T x) noexcept
{
    VX_ASSERT(x != static_cast<T>(~static_cast<T>(0)));

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nmax_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nmax_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// log2_floor_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int log2_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int log2_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int log2_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int log2_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_floor_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_ceil_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_ceil_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_ceil_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_ceil_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_ceil_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (traits::is_constant_evaluated())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// is_pow2
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr bool is_pow2(T x) noexcept
{
    return has_single_bit(x);
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool is_pow2(T x) noexcept
{
    return has_single_bit(x);
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool is_pow2(T x) noexcept
{
    return has_single_bit(x);
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool is_pow2(T x) noexcept
{
    return has_single_bit(x);
}

//=============================================================================
// is_aligned
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr bool is_aligned(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    return (x % alignment) == 0;
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool is_aligned(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    return (x % alignment) == 0;
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool is_aligned(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    return (x % alignment) == 0;
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool is_aligned(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    return (x % alignment) == 0;
}

//=============================================================================
// is_aligned_pow2
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr bool is_aligned_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return (x & (alignment - 1u)) == 0;
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool is_aligned_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return (x & (alignment - 1u)) == 0;
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool is_aligned_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return (x & (alignment - 1u)) == 0;
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool is_aligned_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return (x & (alignment - 1u)) == 0;
}

//=============================================================================
// align_down_pow2
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T align_down_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>(x & ~(alignment - 1u));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T align_down_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>(x & ~(alignment - 1u));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T align_down_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>(x & ~(alignment - 1u));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T align_down_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>(x & ~(alignment - 1u));
}

//=============================================================================
// align_up_pow2
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T align_up_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>((x + (alignment - 1u)) & ~(alignment - 1u));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T align_up_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>((x + (alignment - 1u)) & ~(alignment - 1u));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T align_up_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>((x + (alignment - 1u)) & ~(alignment - 1u));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T align_up_pow2(T x, T alignment) noexcept
{
    VX_ASSERT(alignment != 0);
    VX_ASSERT(is_pow2(alignment));

    return static_cast<T>((x + (alignment - 1u)) & ~(alignment - 1u));
}

//=============================================================================

#undef VX_DETAIL_BIT_ENABLE_8
#undef VX_DETAIL_BIT_ENABLE_16
#undef VX_DETAIL_BIT_ENABLE_32
#undef VX_DETAIL_BIT_ENABLE_64

} // namespace bit
} // namespace vx
