#pragma once

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/float/float_bits.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/is_enum.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_null_pointer.hpp"
#include "vertex/base/traits/is_pointer.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/traits/remove_cv.hpp"
#include "vertex/base/traits/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"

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
        v *= 0x85EBCA6Bu;
        v ^= v >> 13;
        v *= 0xC2B2AE35u;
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
        v *= 0xFF51AFD7ED558CCDull;
        v ^= v >> 33;
        v *= 0xC4CEB9FE1A85EC53ull;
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
    h *= static_cast<hash_t>(0x9E3779B97F4A7C15ull);
    return h ^ (h >> (sizeof(hash_t) * 4));
}

//=========================================================================
// bytes
//=========================================================================

namespace detail {

template <typename Word>
uint64_t load_bytes(const unsigned char* p) noexcept
{
    Word w;
    mem::copy(&w, p, sizeof(w));
    return w;
}

} // namespace detail

// Hashes a block of memory, 8 bytes at a time (MurmurHash2 steps, with the finalizer of
// MurmurHash3). Only for values without padding that are equal if all of their bytes are.
// The result depends on the endianness and on the size of hash_t, so don't store it. Not
// inlined: everything that has a length shares it.
VX_NO_INLINE inline hash_t hash_bytes(const void* data, size_t size) noexcept
{
    constexpr uint64_t factor = 0xC6A4A7935BD1E995ull;

    const unsigned char* p = static_cast<const unsigned char*>(data);
    uint64_t h = size * factor;
    const auto add = [&h](uint64_t w)
    {
        // w is mixed before it gets into h. Otherwise, changes in two words can cancel out.
        w *= factor;
        w ^= w >> 47;
        h = (h ^ (w * factor)) * factor;
    };

    if (size >= 8)
    {
        const unsigned char* const last = p + size - 8;
        for (; p < last; p += 8)
        {
            add(detail::load_bytes<uint64_t>(p));
        }
        add(detail::load_bytes<uint64_t>(last)); // can overlap the one before
    }
    else if (size >= 4)
    {
        // two halves that can overlap
        add(detail::load_bytes<uint32_t>(p) | detail::load_bytes<uint32_t>(p + size - 4) << 32);
    }
    else if (size != 0)
    {
        // 1 to 3 bytes: the first, middle and last one are all of them
        add(p[0] | static_cast<uint64_t>(p[size / 2]) << 8 | static_cast<uint64_t>(p[size - 1]) << 16);
    }
    return static_cast<hash_t>(detail::mixer<8>::mix(h));
}

// Adds the hash of another value to `seed`. The order matters.
inline hash_t combine(hash_t seed, hash_t h) noexcept
{
    return mix_bits(seed * static_cast<hash_t>(0x9E3779B97F4A7C15ull) + h);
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
        return f.is_zero() ? 0 : scalar_bits(f.bits); // -0.0 == +0.0
    }
    else if constexpr (sizeof(K) <= sizeof(hash_t))
    {
        return static_cast<hash_t>(k);
    }
    else
    {
        // hash_t has 32 bits. Mixed first, so that both halves count.
        return static_cast<hash_t>(mixer<8>::mix(static_cast<uint64_t>(k)));
    }
}

} // namespace detail
} // namespace hashing

using hashing::hash_t;

//=========================================================================
// hash
//=========================================================================

// Specialize for your own types, for example with hash_values:
//
//   template <>
//   struct vx::hash<point>
//   {
//       using is_avalanching = void;
//
//       hash_t operator()(const point& p) const noexcept
//       {
//           return vx::hashing::hash_values(p.x, p.y);
//       }
//   };
//
// The call operator is deleted here, so that hashing::is_hashable works.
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

namespace hashing {

template <typename K, typename = void>
struct is_hashable : traits::false_type
{};

template <typename K>
struct is_hashable<K, traits::void_t<decltype(traits::declval<const hash<K>&>()(traits::declval<const K&>()))>> : traits::true_type
{};

// the hash of several values together
template <typename... Ts>
hash_t hash_values(const Ts&... values) noexcept
{
    hash_t h = 0;
    ((h = combine(h, static_cast<hash_t>(hash<Ts>()(values)))), ...);
    return h;
}

namespace detail {

template <typename K, typename = void>
struct is_enum_wrapper : traits::false_type
{};

template <typename K>
struct is_enum_wrapper<K, traits::void_t<typename K::enum_type, decltype(static_cast<typename K::underlying_type>(traits::declval<const K&>()))>> : traits::true_type
{};

} // namespace detail
} // namespace hashing

// types made with VX_FLAGS and VX_SCOPED_ENUM
template <typename K>
struct hash<K, VX_TRAITS_REQUIRES_TYPE(hashing::detail::is_enum_wrapper<K>::value)>
{
    using is_avalanching = void;

    hash_t operator()(const K& k) const noexcept
    {
        return hash<typename K::underlying_type>()(static_cast<typename K::underlying_type>(k));
    }
};

template <>
struct hash<error>
{
    using is_avalanching = void;

    hash_t operator()(const error& e) const noexcept
    {
        return hashing::mix_bits(static_cast<hash_t>(e.value()));
    }
};

template <>
struct hash<success>
{
    using is_avalanching = void;

    hash_t operator()(const success& s) const noexcept
    {
        return hashing::mix_bits(static_cast<hash_t>(s.value()));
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
        return hashing::mix_bits(static_cast<hash_t>(inner(k)) + seed * static_cast<hash_t>(0x9E3779B97F4A7C15ull));
    }
};

} // namespace vx
