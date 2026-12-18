#pragma once

#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/is_convertible.hpp"

namespace vx {
namespace traits {
namespace detail {

#if !defined(VX_DETAIL_TRAITS_IS_NOTHROW_CONVERTIBLE)

//------------------------------------------------------------------------------
// Implicit conversion
//------------------------------------------------------------------------------

// Passing the source expression as an argument tests implicit conversion.
// noexcept also accounts for any conversion function or constructor involved.
template <typename From, typename To>
struct is_nothrow_convertible_impl
{
    template <typename T>
    static void conversion_aux(T) noexcept;

    template <typename T>
    static bool_constant<noexcept(conversion_aux<T>(declval<From>()))> test(int);

    template <typename>
    static false_type test(...);

    using type = decltype(test<To>(0));
};

//------------------------------------------------------------------------------
// Special cases
//------------------------------------------------------------------------------

// Conversion to void is always non-throwing when the conversion is valid.
template <typename From>
struct is_nothrow_convertible_impl<From, void> : true_type
{};

//------------------------------------------------------------------------------
// Only evaluate the nothrow test when conversion is valid
//------------------------------------------------------------------------------

template <bool Convertible, typename From, typename To>
struct is_nothrow_convertible_gate : false_type
{};

template <typename From, typename To>
struct is_nothrow_convertible_gate<true, From, To> : is_nothrow_convertible_impl<From, To>::type
{};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_NOTHROW_CONVERTIBLE)

template <typename From, typename To>
struct is_nothrow_convertible : bool_constant<VX_DETAIL_TRAITS_IS_NOTHROW_CONVERTIBLE(From, To)>
{};

#else

template <typename From, typename To>
struct is_nothrow_convertible : bool_constant<detail::is_nothrow_convertible_gate<is_convertible<From, To>::value, From, To>::value>
{};

#endif

} // namespace traits
} // namespace vx
