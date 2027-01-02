#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/strip.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {

namespace mem {

template <typename T>
class default_allocator;

} // namespace mem

template <typename T>
class basic_path_view;

template <typename T>
class basic_cpath_view;

// Defaults live here only
template <typename T = os::native_char, typename Allocator = mem::default_allocator<T>>
class basic_path;

//=========================================================================

namespace traits {
namespace detail {

template <typename>
struct is_path_view_impl : false_type
{};

template <typename T>
struct is_path_view_impl<basic_path_view<T>> : true_type
{};

template <typename T>
struct is_path_view_impl<basic_cpath_view<T>> : true_type
{};

template <typename P>
struct is_path_impl : is_path_view_impl<P>
{};

template <typename T, typename Allocator>
struct is_path_impl<basic_path<T, Allocator>> : true_type
{};

} // namespace detail

// path_view and cpath_view
template <typename P>
struct is_path_view : detail::is_path_view_impl<VX_TRAITS_STRIP_T(P)>
{};

// path_view, cpath_view and path
template <typename P>
struct is_path : detail::is_path_impl<VX_TRAITS_STRIP_T(P)>
{};

} // namespace traits
} // namespace vx
