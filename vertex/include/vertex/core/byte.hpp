#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_integral.hpp"

#if VX_HAVE_STD_BYTE

    #include <cstddef>

namespace vx {

using std::byte;
using std::to_integer;

} // namespace vx

#else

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
inline constexpr byte operator<<(byte b, I shift) noexcept
{
    return static_cast<byte>(static_cast<unsigned char>(static_cast<unsigned int>(b) << shift));
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline constexpr byte operator>>(byte b, I shift) noexcept
{
    return static_cast<byte>(static_cast<unsigned char>(static_cast<unsigned int>(b) >> shift));
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline byte& operator<<=(byte& b, I shift) noexcept
{
    return b = b << shift;
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline byte& operator>>=(byte& b, I shift) noexcept
{
    return b = b >> shift;
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline constexpr I to_integer(byte value) noexcept
{
    return static_cast<I>(value);
}

} // namespace vx

#endif

namespace vx {

// Not part of std, so it is provided for both implementations.
template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline constexpr byte to_byte(I value) noexcept
{
    return static_cast<byte>(static_cast<unsigned char>(value));
}

} // namespace vx
