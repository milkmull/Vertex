#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {
namespace detail {

// sizeof is ill-formed for incomplete class types, enums without a definition,
// void, arrays of unknown bound and function types, so it is a substitution
// failure. cv-qualifiers do not change the answer, so no cv handling is needed.
struct is_complete_probe
{
    template <typename T, size_t = sizeof(T)>
    static true_type test(int);

    template <typename>
    static false_type test(...);
};

// Function types are not incomplete (sizeof just does not apply to them).
template <typename T, bool = is_function<T>::value>
struct is_complete_impl
{
    using type = decltype(is_complete_probe::test<T>(0));
};

template <typename T>
struct is_complete_impl<T, true>
{
    using type = true_type;
};

// A reference is answered by its referent.
template <typename T>
struct is_complete_impl<T&, false> : is_complete_impl<T>
{};

template <typename T>
struct is_complete_impl<T&&, false> : is_complete_impl<T>
{};

} // namespace detail

//==============================================================================

// Warning: the result reflects the type at the point of first instantiation.
// If T is completed later in the same translation unit, a previously
// instantiated is_complete<T> still says false (an ODR hazard if it is used in
// headers). Use it for diagnostics and static_asserts, not to select layout or
// behavior.
template <typename T>
struct is_complete : public detail::is_complete_impl<T>::type
{};

} // namespace traits
} // namespace vx
