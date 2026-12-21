#pragma once

#include "vertex/core/types.hpp"

namespace vx {
namespace hashing {

using hash_t = size_t;

namespace detail {

// Primary templates are left undefined so unsupported sizes fail to compile.
template <size_t Size>
struct mixer;

template <size_t Size>
struct folder;

template <>
struct mixer<4>
{
    static uint32_t mix(uint32_t v) noexcept
    {
        v ^= v >> 16;
        v *= 0x85ebca6bu;
        v ^= v >> 13;
        v *= 0xc2b2ae35u;
        v ^= v >> 16;
        return v;
    }
};

template <>
struct mixer<8>
{
    static uint64_t mix(uint64_t v) noexcept
    {
        v ^= v >> 33;
        v *= 0xff51afd7ed558ccdull;
        v ^= v >> 33;
        v *= 0xc4ceb9fe1a85ec53ull;
        v ^= v >> 33;
        return v;
    }
};

template <>
struct folder<4>
{
    static uint32_t fold(uint64_t u) noexcept
    {
        return static_cast<uint32_t>(u ^ (u >> 32));
    }
};

template <>
struct folder<8>
{
    static uint64_t fold(uint64_t u) noexcept
    {
        return u;
    }
};

} // namespace detail

// murmur3 finalizer. Note: mix_bits(0) == 0, so don't use hash 0 as a sentinel.
inline hash_t mix_bits(hash_t x) noexcept
{
    return static_cast<hash_t>(detail::mixer<sizeof(hash_t)>::mix(x));
}

// Reduce a 64-bit value to hash_t, keeping information from both halves
// when hash_t is 32 bits.
inline hash_t fold(uint64_t u) noexcept
{
    return static_cast<hash_t>(detail::folder<sizeof(hash_t)>::fold(u));
}

} // namespace hashing
} // namespace vx
