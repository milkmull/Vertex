#pragma once

#include "vertex/config/warnings.hpp"
#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_arithmetic.hpp"
#include "vertex/core/_traits/is_floating_point.hpp"
#include "vertex/core/_traits/is_integral.hpp"

namespace vx {
namespace traits {
namespace detail {

// For arithmetic types, T(-1) < T(0) is true exactly when T can hold negative
// values. Non-arithmetic types must not reach the comparison.
template <typename T, bool = is_arithmetic<T>::value>
struct is_signed_impl : public bool_constant<false>
{};

VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4296)

template <typename T>
struct is_signed_impl<T, true> : public bool_constant<(T(-1) < T(0))>
{};

VX_WARNING_POP()

} // namespace detail

//==============================================================================

template <typename T>
struct is_signed : public detail::is_signed_impl<T>
{};

//==============================================================================

// Signed integer types only (excludes floating point).
template <typename T>
struct is_signed_integral : public bool_constant<is_integral<T>::value && is_signed<T>::value>
{};

//==============================================================================

// Signed floating point types. Every floating point type is signed, so this is
// equivalent to is_floating_point; it exists for symmetry with the above.
template <typename T>
struct is_signed_floating_point : public bool_constant<is_floating_point<T>::value && is_signed<T>::value>
{};

//==============================================================================
// Shorthands

template <typename T>
using is_signed_int = is_signed_integral<T>;

template <typename T>
using is_signed_float = is_signed_floating_point<T>;

} // namespace traits
} // namespace vx
