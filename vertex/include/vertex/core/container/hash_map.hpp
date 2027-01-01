#pragma once

#include "vertex/core/container/_hash/flat_hash_table.hpp"
#include "vertex/core/container/_hash/hash_table_base.hpp"
#include "vertex/core/container/_hash/node_hash_table.hpp"
#include "vertex/core/memory/default_allocator.hpp"

namespace vx {

//=========================================================================
// hash map
//=========================================================================

// Elements are map_pair<const K, V>, with the members key and value
template <typename Table, typename Hash, typename Eq, typename Allocator>
class basic_hash_map : public detail::hash_table_base<basic_hash_map<Table, Hash, Eq, Allocator>, Table, Hash, Eq, Allocator>
{
    using base = detail::hash_table_base<basic_hash_map, Table, Hash, Eq, Allocator>;
    using base::m_table;
    using base::verified;

public:

    using typename base::const_iterator;
    using typename base::insert_result;
    using typename base::iterator;
    using typename base::key_type;
    using mapped_type = typename Table::slot::mapped_type;

    template <typename Q>
    using key_arg = typename base::template key_arg<Q>;

    basic_hash_map() = default;
    using base::base;
    using base::operator=;

    //=========================================================================
    // element access
    //=========================================================================

    // the value of a key, or nullptr
    template <typename Q = key_type>
    mapped_type* get(const key_arg<Q>& key) noexcept
    {
        auto* element = m_table.find_value(key);
        return element ? mem::addressof(element->value) : nullptr;
    }

    template <typename Q = key_type>
    const mapped_type* get(const key_arg<Q>& key) const noexcept
    {
        return const_cast<basic_hash_map*>(this)->template get<Q>(key);
    }

    template <typename Q = key_type>
    expected<mapped_type&, error> at(const key_arg<Q>& key) noexcept
    {
        mapped_type* p = get<Q>(key);
        VX_RET_UNEXPECTED_ERR_IF(!p, err::out_of_range);
        return *p;
    }

    template <typename Q = key_type>
    expected<const mapped_type&, error> at(const key_arg<Q>& key) const noexcept
    {
        const mapped_type* p = get<Q>(key);
        VX_RET_UNEXPECTED_ERR_IF(!p, err::out_of_range);
        return *p;
    }

    // Inserts a value-initialized element if the key is missing. Use try_emplace_checked
    // to handle a failure.
    mapped_type& operator[](const key_type& key)
    {
        return try_emplace(key).it->value;
    }

    mapped_type& operator[](key_type&& key)
    {
        return try_emplace(vx::move(key)).it->value;
    }

    //=========================================================================
    // try_emplace
    //=========================================================================

    // Builds the value from args, but only if the key is missing. Otherwise args are
    // not touched.
    template <typename... Args>
    insert_result try_emplace(const key_type& key, Args&&... args)
    {
        return verified(m_table.find_or_emplace(key, key, vx::forward<Args>(args)...));
    }

    template <typename... Args>
    insert_result try_emplace(key_type&& key, Args&&... args)
    {
        return verified(m_table.find_or_emplace(key, vx::move(key), vx::forward<Args>(args)...));
    }

    template <typename... Args>
    expected<insert_result, error> try_emplace_checked(const key_type& key, Args&&... args)
    {
        return m_table.find_or_emplace(key, key, vx::forward<Args>(args)...);
    }

    template <typename... Args>
    expected<insert_result, error> try_emplace_checked(key_type&& key, Args&&... args)
    {
        return m_table.find_or_emplace(key, vx::move(key), vx::forward<Args>(args)...);
    }

    //=========================================================================
    // insert_or_assign
    //=========================================================================

private:

    template <typename Value>
    static expected<insert_result, error> assign_existing(expected<insert_result, error> r, Value&& value)
    {
        // value is only moved from if it was inserted
        if (r && !r.value().inserted)
        {
            r.value().it->value = vx::forward<Value>(value);
        }
        return r;
    }

public:

    template <typename Value>
    insert_result insert_or_assign(const key_type& key, Value&& value)
    {
        return verified(insert_or_assign_checked(key, vx::forward<Value>(value)));
    }

    template <typename Value>
    insert_result insert_or_assign(key_type&& key, Value&& value)
    {
        return verified(insert_or_assign_checked(vx::move(key), vx::forward<Value>(value)));
    }

    template <typename Value>
    expected<insert_result, error> insert_or_assign_checked(const key_type& key, Value&& value)
    {
        return assign_existing(try_emplace_checked(key, vx::forward<Value>(value)), vx::forward<Value>(value));
    }

    template <typename Value>
    expected<insert_result, error> insert_or_assign_checked(key_type&& key, Value&& value)
    {
        return assign_existing(try_emplace_checked(vx::move(key), vx::forward<Value>(value)), vx::forward<Value>(value));
    }

    //=========================================================================
    // precondition ops, see hash_table_base
    //=========================================================================

private:

    // Key is key_type, const or not
    template <detail::hash_assume Assume, typename Key, typename... Args>
    insert_result try_emplace_assume(Key&& key, Args&&... args)
    {
        VX_ASSERT(!(Assume & detail::assume_unique) || !this->contains(key));
        return verified(m_table.template find_or_emplace<Assume>(key, static_cast<Key&&>(key), vx::forward<Args>(args)...));
    }

public:

    template <typename... Args>
    insert_result try_emplace_assume_capacity(const key_type& key, Args&&... args)
    {
        return try_emplace_assume<detail::assume_capacity>(key, vx::forward<Args>(args)...);
    }

    template <typename... Args>
    insert_result try_emplace_assume_capacity(key_type&& key, Args&&... args)
    {
        return try_emplace_assume<detail::assume_capacity>(vx::move(key), vx::forward<Args>(args)...);
    }

    // Unlike emplace_assume_unique, these build the value in place. It does not have to
    // be movable in a node_map.
    template <typename... Args>
    iterator try_emplace_assume_unique(const key_type& key, Args&&... args)
    {
        return try_emplace_assume<detail::assume_unique>(key, vx::forward<Args>(args)...).it;
    }

    template <typename... Args>
    iterator try_emplace_assume_unique(key_type&& key, Args&&... args)
    {
        return try_emplace_assume<detail::assume_unique>(vx::move(key), vx::forward<Args>(args)...).it;
    }

    template <typename... Args>
    iterator try_emplace_assume_unique_and_capacity(const key_type& key, Args&&... args)
    {
        return try_emplace_assume<detail::assume_unique | detail::assume_capacity>(key, vx::forward<Args>(args)...).it;
    }

    template <typename... Args>
    iterator try_emplace_assume_unique_and_capacity(key_type&& key, Args&&... args)
    {
        return try_emplace_assume<detail::assume_unique | detail::assume_capacity>(vx::move(key), vx::forward<Args>(args)...).it;
    }

    // the value of a key that is in the map
    template <typename Q = key_type>
    mapped_type& get_assume_present(const key_arg<Q>& key) noexcept
    {
        return this->template find_assume_present<Q>(key)->value;
    }

    template <typename Q = key_type>
    const mapped_type& get_assume_present(const key_arg<Q>& key) const noexcept
    {
        return this->template find_assume_present<Q>(key)->value;
    }
};

//=========================================================================

// Elements are stored in one array, and move when it grows. The fastest choice for most uses.
template <
    typename K,
    typename V,
    typename Hash = hash<K>,
    typename Eq = typename detail::select_eq<K, Hash>::type,
    typename Allocator = mem::default_allocator<map_pair<const K, V>>,
    typename Options = flat_hash_options>
using flat_map = basic_hash_map<detail::flat_hash_table<detail::map_slot<K, V>, Hash, Eq, Allocator, Options>, Hash, Eq, Allocator>;

// Every element has its own allocation and never moves
template <
    typename K,
    typename V,
    typename Hash = hash<K>,
    typename Eq = typename detail::select_eq<K, Hash>::type,
    typename Allocator = mem::default_allocator<map_pair<const K, V>>,
    typename Options = node_hash_options>
using node_map = basic_hash_map<detail::node_hash_table<detail::map_slot<K, V>, Hash, Eq, Allocator, Options>, Hash, Eq, Allocator>;

template <
    typename K,
    typename V,
    typename Hash = hash<K>,
    typename Eq = typename detail::select_eq<K, Hash>::type,
    typename Allocator = mem::default_allocator<map_pair<const K, V>>,
    typename Options = flat_hash_options>
using hash_map = flat_map<K, V, Hash, Eq, Allocator, Options>;

} // namespace vx
