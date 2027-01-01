#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/strip.hpp"

namespace vx {

namespace detail {

template <typename Slot, typename Hash, typename Eq, typename Allocator, typename Options>
class node_hash_table;

} // namespace detail

template <typename Table, typename Hash, typename Eq, typename Allocator>
class basic_hash_map;

template <typename Table, typename Hash, typename Eq, typename Allocator>
class basic_hash_set;

//=========================================================================

namespace traits {
namespace detail {

template <typename>
struct is_hash_map_impl : false_type
{};

template <typename Table, typename Hash, typename Eq, typename Allocator>
struct is_hash_map_impl<basic_hash_map<Table, Hash, Eq, Allocator>> : true_type
{};

template <typename>
struct is_hash_set_impl : false_type
{};

template <typename Table, typename Hash, typename Eq, typename Allocator>
struct is_hash_set_impl<basic_hash_set<Table, Hash, Eq, Allocator>> : true_type
{};

template <typename>
struct is_node_hash_container_impl : false_type
{};

template <typename Slot, typename H, typename E, typename A, typename O, typename Hash, typename Eq, typename Allocator>
struct is_node_hash_container_impl<basic_hash_map<vx::detail::node_hash_table<Slot, H, E, A, O>, Hash, Eq, Allocator>> : true_type
{};

template <typename Slot, typename H, typename E, typename A, typename O, typename Hash, typename Eq, typename Allocator>
struct is_node_hash_container_impl<basic_hash_set<vx::detail::node_hash_table<Slot, H, E, A, O>, Hash, Eq, Allocator>> : true_type
{};

} // namespace detail

// flat_map, node_map and hash_map, with any options. The types are members: key_type,
// mapped_type, value_type, hasher_type, eq_type and allocator_type.
template <typename T>
struct is_hash_map : detail::is_hash_map_impl<VX_TRAITS_STRIP_T(T)>
{};

// flat_set, node_set and hash_set. The same members, without mapped_type.
template <typename T>
struct is_hash_set : detail::is_hash_set_impl<VX_TRAITS_STRIP_T(T)>
{};

// either of them
template <typename T>
struct is_hash_container : bool_constant<is_hash_map<T>::value || is_hash_set<T>::value>
{};

// Only node_map and node_set: pointers to their elements stay valid when it grows
template <typename T>
struct is_node_hash_container : detail::is_node_hash_container_impl<VX_TRAITS_STRIP_T(T)>
{};

} // namespace traits
} // namespace vx
