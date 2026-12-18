#pragma once

namespace vx {
namespace traits {

namespace detail {

// We can't filter out rvalue_references at the same level as
// references or we get ambiguities from msvc:

template <typename T>
struct remove_rvalue_ref
{
    using type = T;
};

template <typename T>
struct remove_rvalue_ref<T&&>
{
    using type = T;
};

} // namespace detail

//==============================================================================

template <typename T>
struct remove_reference
{
    using type = typename detail::remove_rvalue_ref<T>::type;
};

template <typename T>
struct remove_reference<T&>
{
    using type = T;
};

template <typename T>
struct remove_reference<T& const>
{
    using type = T;
};

template <typename T>
struct remove_reference<T& volatile>
{
    using type = T;
};

template <typename T>
struct remove_reference<T& const volatile>
{
    using type = T;
};

//==============================================================================

template <typename T>
using remove_reference_t = typename remove_reference<T>::type;

} // namespace traits
} // namespace vx
