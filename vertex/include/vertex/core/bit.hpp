#pragma once

#include "vertex/config/assert.hpp"
#include "vertex/core/_bit/_common/bit_ops.hpp"

namespace vx {
namespace bit {

namespace detail {

template <typename T>
struct is_bit_unsigned : traits::integral_constant<bool, traits::is_integral<T>::value && traits::is_unsigned<T>::value && !traits::is_same<T, bool>::value && !traits::is_same<T, char16_t>::value && !traits::is_same<T, char32_t>::value && !traits::is_same<T, wchar_t>::value>
{};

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

// Unary op: RET f(T x), dispatching to generic_ops (constant evaluation) or bit_ops (runtime)
#define VX_DETAIL_BIT_UNARY_N(NAME, RET, N, UT) \
    template <typename T, VX_DETAIL_BIT_ENABLE_##N(T)> \
    constexpr RET NAME(T x) noexcept \
    { \
        if (VX_IS_CONSTANT_EVALUATED()) \
        { \
            return static_cast<RET>(detail::generic_ops::NAME##_##N(static_cast<UT>(x))); \
        } \
        return static_cast<RET>(detail::bit_ops::NAME##_##N(static_cast<UT>(x))); \
    }

#define VX_DETAIL_BIT_UNARY(NAME, RET) \
    VX_DETAIL_BIT_UNARY_N(NAME, RET, 8, uint8_t) \
    VX_DETAIL_BIT_UNARY_N(NAME, RET, 16, uint16_t) \
    VX_DETAIL_BIT_UNARY_N(NAME, RET, 32, uint32_t) \
    VX_DETAIL_BIT_UNARY_N(NAME, RET, 64, uint64_t)

// Rotate: T f(T x, int s). Masking makes any s valid (negative rotates the other way).
#define VX_DETAIL_BIT_ROTATE_N(NAME, N, UT) \
    template <typename T, VX_DETAIL_BIT_ENABLE_##N(T)> \
    constexpr T NAME(T x, int s) noexcept \
    { \
        const unsigned int r = static_cast<unsigned int>(s) & (N##u - 1u); \
        if (VX_IS_CONSTANT_EVALUATED()) \
        { \
            return static_cast<T>(detail::generic_ops::NAME##_##N(static_cast<UT>(x), r)); \
        } \
        return static_cast<T>(detail::bit_ops::NAME##_##N(static_cast<UT>(x), r)); \
    }

#define VX_DETAIL_BIT_ROTATE(NAME) \
    VX_DETAIL_BIT_ROTATE_N(NAME, 8, uint8_t) \
    VX_DETAIL_BIT_ROTATE_N(NAME, 16, uint16_t) \
    VX_DETAIL_BIT_ROTATE_N(NAME, 32, uint32_t) \
    VX_DETAIL_BIT_ROTATE_N(NAME, 64, uint64_t)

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

    return detail::bit_ops::template bit_cast<To>(src);
}

//=============================================================================
// byteswap
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::byteswap_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::byteswap_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::byteswap_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T byteswap(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::byteswap_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::byteswap_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// popcount
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::popcount_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::popcount_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::popcount_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int popcount(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::popcount_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::popcount_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// has_single_bit
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_8(static_cast<uint8_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_16(static_cast<uint16_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_32(static_cast<uint32_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool has_single_bit(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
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
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_zero(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_zero(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_zero(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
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
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_one_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_one(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_one_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_one(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_one_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_one(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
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
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_zero(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_zero(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_zero(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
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
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_one_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_one(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_one_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_one(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_one_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_one(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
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
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::bit_width_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int bit_width(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::bit_width_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int bit_width(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::bit_width_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int bit_width(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::bit_width_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::bit_width_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_floor
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_64(static_cast<uint64_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_8(static_cast<uint8_t>(x)));
}

//=============================================================================
// bit_ceil
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_ceil(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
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
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::rotl_8(static_cast<uint8_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotl_8(static_cast<uint8_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T rotl(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (16u - 1u);
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::rotl_16(static_cast<uint16_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotl_16(static_cast<uint16_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T rotl(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (32u - 1u);
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::rotl_32(static_cast<uint32_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotl_32(static_cast<uint32_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T rotl(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (64u - 1u);
    if (VX_IS_CONSTANT_EVALUATED())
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
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::rotr_8(static_cast<uint8_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotr_8(static_cast<uint8_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T rotr(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (16u - 1u);
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::rotr_16(static_cast<uint16_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotr_16(static_cast<uint16_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T rotr(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (32u - 1u);
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::rotr_32(static_cast<uint32_t>(x), r));
    }
    return static_cast<T>(detail::bit_ops::rotr_32(static_cast<uint32_t>(x), r));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T rotr(T x, int s) noexcept
{
    const unsigned int r = static_cast<unsigned int>(s) & (64u - 1u);
    if (VX_IS_CONSTANT_EVALUATED())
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

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr bool has_single_bit_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr bool has_single_bit_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<bool>(detail::generic_ops::has_single_bit_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<bool>(detail::bit_ops::has_single_bit_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr bool has_single_bit_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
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

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_zero_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_zero_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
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

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_zero_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_zero_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_zero_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countl_one_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countl_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countl_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countl_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countl_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countl_one_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countl_one_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// countr_one_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int countr_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int countr_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int countr_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int countr_one_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::countr_one_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::countr_one_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// log2_floor
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr int log2_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_8(static_cast<uint8_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr int log2_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_16(static_cast<uint16_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr int log2_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_32(static_cast<uint32_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr int log2_floor(T x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<int>(detail::generic_ops::log2_floor_64(static_cast<uint64_t>(x)));
    }
    return static_cast<int>(detail::bit_ops::log2_floor_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_floor_nz
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_floor_nz(T x) noexcept
{
    VX_ASSERT(x != 0);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_floor_nz_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_floor_nz_64(static_cast<uint64_t>(x)));
}

//=============================================================================
// bit_ceil_gt1
//=============================================================================

template <typename T, VX_DETAIL_BIT_ENABLE_8(T)>
constexpr T bit_ceil_gt1(T x) noexcept
{
    VX_ASSERT(x > 1);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_gt1_8(static_cast<uint8_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_gt1_8(static_cast<uint8_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_16(T)>
constexpr T bit_ceil_gt1(T x) noexcept
{
    VX_ASSERT(x > 1);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_gt1_16(static_cast<uint16_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_gt1_16(static_cast<uint16_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_32(T)>
constexpr T bit_ceil_gt1(T x) noexcept
{
    VX_ASSERT(x > 1);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_gt1_32(static_cast<uint32_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_gt1_32(static_cast<uint32_t>(x)));
}

template <typename T, VX_DETAIL_BIT_ENABLE_64(T)>
constexpr T bit_ceil_gt1(T x) noexcept
{
    VX_ASSERT(x > 1);

    if (VX_IS_CONSTANT_EVALUATED())
    {
        return static_cast<T>(detail::generic_ops::bit_ceil_gt1_64(static_cast<uint64_t>(x)));
    }
    return static_cast<T>(detail::bit_ops::bit_ceil_gt1_64(static_cast<uint64_t>(x)));
}

//=============================================================================

#undef VX_DETAIL_BIT_ENABLE_8
#undef VX_DETAIL_BIT_ENABLE_16
#undef VX_DETAIL_BIT_ENABLE_32
#undef VX_DETAIL_BIT_ENABLE_64

} // namespace bit
} // namespace vx
