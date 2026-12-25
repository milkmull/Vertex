#pragma once

#include "vertex/config/cxx_features.hpp"

#if VX_HAVE_STD_BYTE

    #include <cstddef>

namespace vx {

using std::byte;

} // namespace vx

#else

    #include "vertex/core/requires.hpp"
    #include "vertex/core/traits/is_integral.hpp"

namespace vx {

enum class byte : unsigned char
{
};

inline constexpr byte operator|(byte lhs, byte rhs) noexcept
{
    return static_cast<byte>(
        static_cast<unsigned char>(lhs) |
        static_cast<unsigned char>(rhs));
}

inline constexpr byte operator&(byte lhs, byte rhs) noexcept
{
    return static_cast<byte>(
        static_cast<unsigned char>(lhs) &
        static_cast<unsigned char>(rhs));
}

inline constexpr byte operator^(byte lhs, byte rhs) noexcept
{
    return static_cast<byte>(
        static_cast<unsigned char>(lhs) ^
        static_cast<unsigned char>(rhs));
}

inline constexpr byte operator~(byte b) noexcept
{
    return static_cast<byte>(
        ~static_cast<unsigned char>(b));
}

inline byte& operator|=(byte& lhs, byte rhs) noexcept
{
    return lhs = lhs | rhs;
}

inline byte& operator&=(byte& lhs, byte rhs) noexcept
{
    return lhs = lhs & rhs;
}

inline byte& operator^=(byte& lhs, byte rhs) noexcept
{
    return lhs = lhs ^ rhs;
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline constexpr I to_byte(I value) noexcept
{
    return static_cast<byte>(value);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline constexpr I to_integer(byte value) noexcept
{
    return static_cast<I>(value);
}

} // namespace vx

#endif
