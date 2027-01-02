#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_arithmetic.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/config/warnings.hpp"

namespace vx {
namespace traits {
namespace detail {

// For arithmetic types, T(0) < T(-1) is true exactly when T cannot hold
// negative values (-1 wraps to the maximum value). Non-arithmetic types must
// not reach the comparison.
template <typename T, bool = is_arithmetic<T>::value>
struct is_unsigned_impl : public bool_constant<false>
{};

VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4296)

template <typename T>
struct is_unsigned_impl<T, true> : public bool_constant<(T(0) < T(-1))>
{};

VX_WARNING_POP()

} // namespace detail

//==============================================================================

// Matches std::is_unsigned: true for unsigned integers, bool, and char/wchar_t
// when unsigned on the target. False for floating point types and enums.
template <typename T>
struct is_unsigned : public detail::is_unsigned_impl<T>
{};

//==============================================================================

// Unsigned integer types only. Since bool is an integral type that is
// unsigned, this is true for bool, as with std::is_unsigned.
template <typename T>
struct is_unsigned_integral : public bool_constant<is_integral<T>::value && is_unsigned<T>::value>
{};

//==============================================================================
// Shorthand

template <typename T>
using is_unsigned_int = is_unsigned_integral<T>;

} // namespace traits
} // namespace vx
