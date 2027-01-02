#pragma once

// Pieces shared by the flat and the node hash table: sizing, slots and storage.

#include <new>

#include "vertex/base/bit.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/memory/addressof.hpp"
#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_trivially_copyable.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/std/functional/functional.hpp"
#include "vertex/base/hash.hpp"

namespace vx {

//=========================================================================
// map pair
//=========================================================================

// The element of a map. An aggregate, so that { key, value } works.
template <typename K, typename V>
struct map_pair
{
    K key;
    V value;
};

template <typename K1, typename V1, typename K2, typename V2>
constexpr bool operator==(const map_pair<K1, V1>& a, const map_pair<K2, V2>& b)
{
    return a.key == b.key && a.value == b.value;
}

template <typename K1, typename V1, typename K2, typename V2>
constexpr bool operator!=(const map_pair<K1, V1>& a, const map_pair<K2, V2>& b)
{
    return !(a == b);
}

namespace detail {

//=========================================================================
// default eq
//=========================================================================

// Hash::default_eq if there is one, else equal_to<K>
template <typename K, typename Hash, typename = void>
struct select_eq
{
    using type = equal_to<K>;
};

template <typename K, typename Hash>
struct select_eq<K, Hash, traits::void_t<typename Hash::default_eq>>
{
    using type = typename Hash::default_eq;
};

//=========================================================================
// lookup key
//=========================================================================

template <typename T, typename = void>
struct is_transparent : traits::false_type
{};

template <typename T>
struct is_transparent<T, traits::void_t<typename T::is_transparent>> : traits::true_type
{};

// The key type of a lookup: K, or any type if the hasher and eq are transparent. A
// transparent hasher can have a lookup_type, which all of them are converted to, so that
// there is only one version of the code. Not std::conditional, because Q has to stay deducible.
template <typename Hash, typename = void>
struct transparent_key
{
    template <typename Q, typename K>
    using type = Q;
};

template <typename Hash>
struct transparent_key<Hash, traits::void_t<typename Hash::lookup_type>>
{
    template <typename Q, typename K>
    using type = typename Hash::lookup_type;
};

template <bool Transparent, typename Hash>
struct lookup_key : transparent_key<Hash>
{};

template <typename Hash>
struct lookup_key<false, Hash>
{
    template <typename Q, typename K>
    using type = K;
};

//=========================================================================
// sizing
//=========================================================================

// The size of a table is stored as a mask: 2^k - 1, or 0 if nothing is allocated.
//   flat: mask slots        (the control byte at [mask] is the sentinel)
//   node: mask + 1 buckets
// Sizing wraps the options of a backend:
//   min_mask, growth_shift
//   load(mask)     how many elements a table of that size holds before it grows

// largest mask <= n
constexpr size_t floor_mask(size_t n) noexcept
{
    return bit::bit_floor(n + 1) - 1;
}

// Smallest mask that is a growth step above `mask` and holds `required` elements.
// With mask == 0 it is the tightest fit. Returns 0 if that would exceed max_mask.
// Not inlined: all tables with the same options share it.
template <typename Sizing>
VX_NO_INLINE constexpr size_t next_mask(size_t mask, size_t required, size_t max_mask) noexcept
{
    size_t next = Sizing::min_mask;
    if (mask != 0)
    {
        next = mask > (max_mask >> Sizing::growth_shift) ? max_mask : ((mask + 1) << Sizing::growth_shift) - 1;
    }

    while (next < max_mask && Sizing::load(next) < required)
    {
        next = next * 2 + 1;
    }

    return (next > mask && next <= max_mask && Sizing::load(next) >= required) ? next : 0;
}

// Checks the options for every size a table can have. min_free is how many slots
// must stay free (1 for flat: a lookup only ends at an empty slot).
template <typename Sizing>
constexpr bool is_valid_sizing(size_t min_free) noexcept
{
    if (Sizing::min_mask == 0 || (Sizing::min_mask & (Sizing::min_mask + 1)) != 0 ||
        Sizing::growth_shift == 0 || Sizing::growth_shift >= 16)
    {
        return false;
    }

    // no array of buckets can be larger
    constexpr size_t max_mask = static_cast<size_t>(PTRDIFF_MAX) / sizeof(void*);

    size_t previous = 1;
    for (size_t mask = Sizing::min_mask; mask <= max_mask; mask = mask * 2 + 1)
    {
        const size_t load = Sizing::load(mask);
        if (load < previous || (min_free != 0 && load > mask - min_free))
        {
            return false;
        }
        previous = load;
    }
    return true;
}

//=========================================================================
// assumptions
//=========================================================================

// What the caller of an insert guarantees. Flags, to be combined.
using hash_assume = unsigned int;

constexpr hash_assume assume_nothing = 0;
constexpr hash_assume assume_unique = 1;   // the key is missing: don't search for it
constexpr hash_assume assume_capacity = 2; // there is room: don't check, never grow

//=========================================================================
// slots
//=========================================================================

// A slot type tells the tables how to treat an element:
//   value_type     what is stored, and what iterators refer to
//   init_type      what insert takes
//   construct(p, key, args...)
//   insert(table, value)   calls table.find_or_emplace(key, construct args...)
//   extract(table, value)  the same, but moves out of a stored element. It must be
//                          destroyed afterwards without being used again.

template <typename K>
struct set_slot
{
    using key_type = K;
    using value_type = K;
    using init_type = K;
    using iterator_value = const K; // changing a key would lose it

    static const K& key(const K& v) noexcept
    {
        return v;
    }

    static bool mapped_equal(const K&, const K&) noexcept
    {
        return true;
    }

    template <typename... Args>
    static K make(Args&&... args)
    {
        return mem::make_value<K>(vx::forward<Args>(args)...);
    }

    template <typename Arg>
    static void construct(K* p, Arg&& arg)
    {
        mem::construct_in_place(p, vx::forward<Arg>(arg));
    }

    static void move_construct(K* p, K& v)
    {
        mem::construct_in_place(p, vx::move(v));
    }

    template <hash_assume Assume = assume_nothing, typename Table, typename Value>
    static auto insert(Table& table, Value&& v)
    {
        return table.template find_or_emplace<Assume>(v, vx::forward<Value>(v));
    }

    template <typename Table>
    static auto extract(Table& table, K& v)
    {
        return table.find_or_emplace(v, vx::move(v));
    }
};

template <typename K, typename V>
struct map_slot
{
    using key_type = K;
    using mapped_type = V;
    using value_type = map_pair<const K, V>;
    using init_type = map_pair<K, V>;
    using iterator_value = value_type;

    static const K& key(const value_type& v) noexcept
    {
        return v.key;
    }

    static const K& key(const init_type& v) noexcept
    {
        return v.key;
    }

    static bool mapped_equal(const value_type& a, const value_type& b)
    {
        return a.value == b.value;
    }

    template <typename Key, typename... Args>
    static init_type make(Key&& k, Args&&... args)
    {
        return init_type{ mem::make_value<K>(vx::forward<Key>(k)), mem::make_value<V>(vx::forward<Args>(args)...) };
    }

    // both members are built in place, so V does not have to be movable
    template <typename Key, typename... Args>
    static void construct(value_type* p, Key&& k, Args&&... args)
    {
        mem::construct_in_place_with(p, [&]
            { return value_type{ mem::make_value<K>(vx::forward<Key>(k)), mem::make_value<V>(vx::forward<Args>(args)...) }; });
    }

    // The key is only const to protect it from users. The table owns the element
    // and destroys it right after moving out of it.
    static void move_construct(value_type* p, value_type& v)
    {
        construct(p, vx::move(const_cast<K&>(v.key)), vx::move(v.value));
    }

    template <hash_assume Assume = assume_nothing, typename Table, typename Value>
    static auto insert(Table& table, Value&& v)
    {
        return table.template find_or_emplace<Assume>(v.key, vx::forward<Value>(v).key, vx::forward<Value>(v).value);
    }

    template <typename Table>
    static auto extract(Table& table, value_type& v)
    {
        return table.find_or_emplace(v.key, vx::move(const_cast<K&>(v.key)), vx::move(v.value));
    }
};

// moves *src into raw memory at dst and ends the lifetime of *src
template <typename Slot>
void relocate_slot(typename Slot::value_type* dst, typename Slot::value_type* src) noexcept
{
    if constexpr (traits::is_trivially_copyable<typename Slot::value_type>::value)
    {
        mem::copy(static_cast<void*>(dst), src, sizeof(*src));
    }
    else
    {
        Slot::move_construct(dst, *src);
        mem::destroy_in_place(src);
    }
}

//=========================================================================
// storage
//=========================================================================

// Everything a table holds. Stateless members take no space. Data is a plain
// struct whose default value is the empty table.
template <typename Allocator, typename Hash, typename Eq, typename Data>
struct hash_storage
{
    VX_NO_UNIQUE_ADDRESS Allocator allocator{};
    VX_NO_UNIQUE_ADDRESS Hash hasher{};
    VX_NO_UNIQUE_ADDRESS Eq eq{};
    Data data{};

    hash_storage() = default;

    hash_storage(const Hash& h, const Eq& e, const Allocator& a)
        : allocator(a), hasher(h), eq(e)
    {}

    hash_storage(hash_storage&& other) noexcept
        : allocator(vx::move(other.allocator))
        , hasher(vx::move(other.hasher))
        , eq(vx::move(other.eq))
        , data(vx::exchange(other.data, Data{}))
    {}

    template <typename Q>
    hash_t hash_of(const Q& key) const noexcept
    {
        const hash_t h = static_cast<hash_t>(hasher(key));
        return hashing::is_avalanching<Hash>::value ? h : hashing::finalize(h);
    }

    void swap(hash_storage& other) noexcept
    {
        vx::swap(allocator, other.allocator);
        vx::swap(hasher, other.hasher);
        vx::swap(eq, other.eq);
        vx::swap(data, other.data);
    }
};

} // namespace detail
} // namespace vx
