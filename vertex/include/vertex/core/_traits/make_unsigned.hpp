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
struct unsigned_counterpart
{
    using type = typename unsigned_by_size<sizeof(T)>::type;
};

//==============================================================================

template <>
struct unsigned_counterpart<signed char>
{
    using type = unsigned char;
};

template <>
struct unsigned_counterpart<unsigned char>
{
    using type = unsigned char;
};

template <>
struct unsigned_counterpart<short>
{
    using type = unsigned short;
};

template <>
struct unsigned_counterpart<unsigned short>
{
    using type = unsigned short;
};

template <>
struct unsigned_counterpart<int>
{
    using type = unsigned int;
};

template <>
struct unsigned_counterpart<unsigned int>
{
    using type = unsigned int;
};

template <>
struct unsigned_counterpart<long>
{
    using type = unsigned long;
};

template <>
struct unsigned_counterpart<unsigned long>
{
    using type = unsigned long;
};

template <>
struct unsigned_counterpart<long long>
{
    using type = unsigned long long;
};

template <>
struct unsigned_counterpart<unsigned long long>
{
    using type = unsigned long long;
};

//==============================================================================

template <typename T>
struct make_unsigned_impl
{
    static_assert(is_integral<T>::value || is_enum<T>::value, "make_unsigned requires an integral or enum type");
    static_assert(!is_same<T, bool>::value, "make_unsigned must not be used with bool");

    using type = typename unsigned_counterpart<T>::type;

    static_assert(sizeof(type) == sizeof(T), "make_unsigned found no unsigned type of the same size");
};

//==============================================================================

template <typename T>
struct make_unsigned_impl<const T>
{
    using type = const typename make_unsigned_impl<T>::type;
};

template <typename T>
struct make_unsigned_impl<volatile T>
{
    using type = volatile typename make_unsigned_impl<T>::type;
};

template <typename T>
struct make_unsigned_impl<const volatile T>
{
    using type = const volatile typename make_unsigned_impl<T>::type;
};

} // namespace detail

//==============================================================================

template <typename T>
struct make_unsigned
{
    using type = typename detail::make_unsigned_impl<T>::type;
};

//==============================================================================

template <typename T>
using make_unsigned_t = typename make_unsigned<T>::type;

} // namespace traits
} // namespace vx
