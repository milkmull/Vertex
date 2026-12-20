#pragma once

namespace vx {
namespace traits {

namespace detail {

// We can't filter out rvalue_references at the same level as
// references or we get ambiguities from msvc:

template <typename T>
struct add_reference_impl
{
    using type = T&;
};

template <typename T>
struct add_reference_impl<T&&>
{
    using type = T&&;
};

} // namespace detail

//==============================================================================

template <typename T>
struct add_reference
{
    using type = typename detail::add_reference_impl<T>::type;
};

template <typename T>
struct add_reference<T&>
{
    using type = T&;
};

//==============================================================================

template <>
struct add_reference<void>
{
    using type = void;
};

template <>
struct add_reference<const void>
{
    using type = const void;
};

template <>
struct add_reference<const volatile void>
{
    using type = const volatile void;
};

template <>
struct add_reference<volatile void>
{
    using type = volatile void;
};

//==============================================================================

template <typename T>
using add_reference_t = typename add_reference<T>::type;

} // namespace traits
} // namespace vx
