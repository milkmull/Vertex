#pragma once

#include <bit>

#include "vertex/config/assert.hpp"
#include "vertex/core/_bit/_common/bit_ops.hpp"

namespace vx {
namespace bit {

namespace detail {

template <typename T>
struct is_bit_unsigned : traits::integral_constant<bool, traits::is_integral<T>::value && traits::is_unsigned<T>::value && !traits::is_same<T, bool>::value>
{};

template <typename T, size_t N>
struct is_un_bit
{
    static constexpr bool value = is_bit_unsigned<T>::value && (sizeof(T) == N);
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

template <typename To, typename From, VX_REQUIRES(sizeof(To) == sizeof(From) && traits::is_trivially_copyable<From>::value && traits::is_trivially_copyable<To>::value)>
To bit_cast(const From& src) noexcept
{
    static_assert(traits::is_trivially_constructible<To>::value,
        "This implementation additionally requires "
        "destination type to be trivially constructible");

    return detail::bit_ops::bit_cast(src);
}

//=============================================================================
// byteswap
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::byteswap_8(x);
    }
    return detail::bit_ops::byteswap_8();
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::byteswap_16(x);
    }
    return detail::bit_ops::byteswap_16();
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::byteswap_32(x);
    }
    return detail::bit_ops::byteswap_32();
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::byteswap_64(x);
    }
    return detail::bit_ops::byteswap_64();
}

//=============================================================================
// popcount
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::popcount_8(x);
    }
    return detail::bit_ops::popcount_8();
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::popcount_16(x);
    }
    return detail::bit_ops::popcount_16();
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::popcount_32(x);
    }
    return detail::bit_ops::popcount_32();
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::generic_ops::popcount_64(x);
    }
    return detail::bit_ops::popcount_64();
}

//=============================================================================

#undef VX_DETAIL_BIT_ENABLE_8
#undef VX_DETAIL_BIT_ENABLE_16
#undef VX_DETAIL_BIT_ENABLE_32
#undef VX_DETAIL_BIT_ENABLE_64

} // namespace bit
} // namespace vx
