#pragma once

#include "vertex/core/container/_hash/flat_hash_table.hpp"
#include "vertex/core/container/_hash/hash_table_base.hpp"
#include "vertex/core/container/_hash/node_hash_table.hpp"
#include "vertex/core/memory/default_allocator.hpp"

namespace vx {

//=========================================================================
// hash set
//=========================================================================

template <typename Table, typename Hash, typename Eq, typename Allocator>
class basic_hash_set : public detail::hash_table_base<basic_hash_set<Table, Hash, Eq, Allocator>, Table, Hash, Eq, Allocator>
{
    using base = detail::hash_table_base<basic_hash_set, Table, Hash, Eq, Allocator>;

public:

    basic_hash_set() = default;
    using base::base;
    using base::operator=;
};

//=========================================================================

// Elements are stored in one array, and move when it grows. The fastest choice for most uses.
template <
    typename K,
    typename Hash = hash<K>,
    typename Eq = typename detail::select_eq<K, Hash>::type,
    typename Allocator = mem::default_allocator<K>,
    typename Options = flat_hash_options>
using flat_set = basic_hash_set<detail::flat_hash_table<detail::set_slot<K>, Hash, Eq, Allocator, Options>, Hash, Eq, Allocator>;

// Every element has its own allocation and never moves
template <
    typename K,
    typename Hash = hash<K>,
    typename Eq = typename detail::select_eq<K, Hash>::type,
    typename Allocator = mem::default_allocator<K>,
    typename Options = node_hash_options>
using node_set = basic_hash_set<detail::node_hash_table<detail::set_slot<K>, Hash, Eq, Allocator, Options>, Hash, Eq, Allocator>;

template <
    typename K,
    typename Hash = hash<K>,
    typename Eq = typename detail::select_eq<K, Hash>::type,
    typename Allocator = mem::default_allocator<K>,
    typename Options = flat_hash_options>
using hash_set = flat_set<K, Hash, Eq, Allocator, Options>;

} // namespace vx
