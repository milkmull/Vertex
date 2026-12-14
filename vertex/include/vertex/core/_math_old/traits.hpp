#pragma once

#include "vertex/core/type_traits.hpp"

namespace vx {
namespace math {
namespace detail {

// the only floating-point types this library supports
template <typename F>
struct is_fp : traits::integral_constant<bool, traits::is_same<F, float>::value || traits::is_same<F, double>::value>
{};

// supported scalar types (integers + float / double)
template <typename T>
struct is_num : traits::integral_constant<bool, traits::is_integral<T>::value || is_fp<T>::value>
{};

template <typename T>
struct promote_one
{
    using type = typename traits::conditional<traits::is_integral<T>::value, double, T>::type;
};

template <typename A, typename B>
using promote_t = typename traits::common_type<typename promote_one<A>::type, typename promote_one<B>::type>::type;

template <typename A, typename B, typename C>
using promote3_t = promote_t<promote_t<A, B>, C>;

template <typename A, typename B>
struct is_mixed : traits::integral_constant<bool, is_num<A>::value && is_num<B>::value && !(traits::is_same<A, B>::value && is_fp<A>::value)>
{};

} // namespace detail
} // namespace math
} // namespace vx
