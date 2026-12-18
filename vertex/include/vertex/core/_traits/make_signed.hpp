#pragma once

#include "vertex/core/_traits/integer_by_size.hpp"
#include "vertex/core/_traits/is_enum.hpp"
#include "vertex/core/_traits/is_integral.hpp"
#include "vertex/core/_traits/is_same.hpp"

namespace vx {
namespace traits {
namespace detail {

// Default: anything that is not one of the standard integer types below.
template <typename T>
struct signed_counterpart
{
    using type = typename signed_by_size<sizeof(T)>::type;
};

//==============================================================================

template <>
struct signed_counterpart<signed char>
{
    using type = signed char;
};

template <>
struct signed_counterpart<unsigned char>
{
    using type = signed char;
};

template <>
struct signed_counterpart<short>
{
    using type = short;
};

template <>
struct signed_counterpart<unsigned short>
{
    using type = short;
};

template <>
struct signed_counterpart<int>
{
    using type = int;
};

template <>
struct signed_counterpart<unsigned int>
{
    using type = int;
};

template <>
struct signed_counterpart<long>
{
    using type = long;
};

template <>
struct signed_counterpart<unsigned long>
{
    using type = long;
};

template <>
struct signed_counterpart<long long>
{
    using type = long long;
};

template <>
struct signed_counterpart<unsigned long long>
{
    using type = long long;
};

//==============================================================================

template <typename T>
struct make_signed_impl
{
    static_assert(is_integral<T>::value || is_enum<T>::value, "make_signed requires an integral or enum type");
    static_assert(!is_same<T, bool>::value, "make_signed must not be used with bool");

    using type = typename signed_counterpart<T>::type;

    static_assert(sizeof(type) == sizeof(T), "make_signed found no signed type of the same size");
};

//==============================================================================

template <typename T>
struct make_signed_impl<const T>
{
    using type = const typename make_signed_impl<T>::type;
};

template <typename T>
struct make_signed_impl<volatile T>
{
    using type = volatile typename make_signed_impl<T>::type;
};

template <typename T>
struct make_signed_impl<const volatile T>
{
    using type = const volatile typename make_signed_impl<T>::type;
};

} // namespace detail

//==============================================================================

template <typename T>
struct make_signed
{
    using type = typename detail::make_signed_impl<T>::type;
};

//==============================================================================

template <typename T>
using make_signed_t = typename make_signed<T>::type;

} // namespace traits
} // namespace vx
