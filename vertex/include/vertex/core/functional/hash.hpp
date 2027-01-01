#pragma once

#include "vertex/core/float/float_bits.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_enum.hpp"
#include "vertex/core/traits/is_integral.hpp"
#include "vertex/core/traits/is_null_pointer.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/requires.hpp"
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

//=========================================================================
// avalanching
//=========================================================================

// A hash is avalanching if every input bit affects every output bit. Hash tables
// use the low bits of a hash, so they need this. A hasher declares it with
//     using is_avalanching = void;
// The tables pass the result of any other hasher (an identity hash for example)
// through finalize() first.
template <typename H, typename = void>
struct is_avalanching : traits::false_type
{};

template <typename H>
struct is_avalanching<H, traits::void_t<typename H::is_avalanching>> : traits::true_type
{};

// Cheaper than mix_bits: the multiply moves entropy up, the shift brings it back down
inline hash_t finalize(hash_t h) noexcept
{
    h *= static_cast<hash_t>(0x9e3779b97f4a7c15ull);
    return h ^ (h >> (sizeof(hash_t) * 4));
}

//=========================================================================
// scalars
//=========================================================================

namespace detail {

// Wider types (long double, __int128) are left out: long double has padding, and
// both would need more than one word.
template <typename K, typename U = typename traits::remove_cv<K>::type>
struct is_hashable_scalar : traits::bool_constant<(traits::is_integral<U>::value || traits::is_enum<U>::value || traits::is_pointer<U>::value || traits::is_null_pointer<U>::value || traits::is_same<U, float>::value || traits::is_same<U, double>::value) && sizeof(U) <= sizeof(uint64_t)>
{};

// Values that compare equal give equal bits
template <typename K>
hash_t scalar_bits(K k) noexcept
{
    if constexpr (traits::is_null_pointer<K>::value)
    {
        return 0;
    }
    else if constexpr (traits::is_pointer<K>::value)
    {
        return static_cast<hash_t>(reinterpret_cast<uintptr_t>(k));
    }
    else if constexpr (traits::is_same<K, float>::value || traits::is_same<K, double>::value)
    {
        const float_bits<K> f(k);
        return f.is_zero() ? 0 : fold(f.bits); // -0.0 == +0.0
    }
    else if constexpr (sizeof(K) <= sizeof(hash_t))
    {
        return static_cast<hash_t>(k);
    }
    else
    {
        return fold(static_cast<uint64_t>(k));
    }
}

} // namespace detail
} // namespace hashing

using hashing::hash_t;

//=========================================================================
// hash
//=========================================================================

// Specialize for your own types. The call operator is deleted here, so that
// "is this type hashable" can be detected.
template <typename K, typename = void>
struct hash
{
    hash_t operator()(const K&) const = delete;
};

// integers, enums, pointers, nullptr, float and double
template <typename K>
struct hash<K, VX_TRAITS_REQUIRES_TYPE(hashing::detail::is_hashable_scalar<K>::value)>
{
    using is_avalanching = void;

    hash_t operator()(K k) const noexcept
    {
        return hashing::mix_bits(hashing::detail::scalar_bits(k));
    }
};

//=========================================================================
// seeded hash
//=========================================================================

// Mixes a seed into the result of another hasher. Keys with the same inner hash
// still collide.
template <typename K, typename Inner = hash<K>>
struct seeded_hash
{
    using is_avalanching = void;

    hash_t seed = 0;
    Inner inner{};

    seeded_hash() = default;

    explicit seeded_hash(hash_t s, const Inner& i = Inner()) noexcept
        : seed(s), inner(i)
    {}

    hash_t operator()(const K& k) const noexcept(noexcept(traits::declval<const Inner&>()(k)))
    {
        // the odd constant spreads small seeds over the whole word
        return hashing::mix_bits(static_cast<hash_t>(inner(k)) + seed * static_cast<hash_t>(0x9e3779b97f4a7c15ull));
    }
};

} // namespace vx
