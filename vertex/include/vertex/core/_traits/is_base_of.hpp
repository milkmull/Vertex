#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_class.hpp"
#include "vertex/core/_traits/is_complete.hpp"
#include "vertex/core/_traits/is_same.hpp"
#include "vertex/core/_traits/remove_cv.hpp"
#include "vertex/core/_traits/result_types.hpp"

namespace vx {
namespace traits {
namespace detail {

// Standard precondition: if Base and Derived are non-union class types and not
// the same type (ignoring cv), Derived must be complete. Listed as the first
// base of is_base_of so the diagnostic comes before the value computation.
template <typename Base, typename Derived, bool = is_class<Base>::value && is_class<Derived>::value && !is_same<Base, Derived>::value>
struct is_base_of_check
{};

template <typename Base, typename Derived>
struct is_base_of_check<Base, Derived, true>
{
    static_assert(is_complete<Derived>::value,
        "is_base_of requires Derived to be a complete type");
};

#if !defined(VX_DETAIL_TRAITS_IS_BASE_OF)

// Generic fallback (the classic overload-resolution technique).
// host converts to both Base* and Derived*. When Base is a base of Derived,
// the non-const conversion to Derived* wins and selects the template overload;
// otherwise the Base* overload is selected. Works for private, protected and
// ambiguous bases because only conversions are considered, not access.
template <typename Base, typename Derived>
struct is_base_of_host
{
    operator const volatile Base*() const;
    operator const volatile Derived*();
};

template <typename Base, typename Derived>
struct is_base_of_probe
{
    template <typename T>
    static success_type<T> test(const volatile Derived*, T);

    static failure_type test(const volatile Base*, int);
};

template <typename Base, typename Derived>
struct is_base_of_object
{
    using type = decltype(is_base_of_probe<Base, Derived>::test(is_base_of_host<Base, Derived>(), 0));
};

// Not applicable: non-class types, references, pointers, unions.
template <typename Base, typename Derived, bool = is_class<Base>::value && is_class<Derived>::value>
struct is_base_of_impl : false_type
{};

// Class types: a class is considered a base of itself. The probe can't detect
// that case (the non-template overload wins), so it is handled explicitly.
template <typename Base, typename Derived>
struct is_base_of_impl<Base, Derived, true> : bool_constant<is_same<Base, Derived>::value || is_base_of_object<Base, Derived>::type::value>
{};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_BASE_OF)

// Compiler intrinsic. Handles cv-qualification, references, pointers, unions
// and non-class types itself (all false).
template <typename Base, typename Derived>
struct is_base_of : private detail::is_base_of_check<typename remove_cv<Base>::type, typename remove_cv<Derived>::type>, public bool_constant<VX_DETAIL_TRAITS_IS_BASE_OF(Base, Derived)>
{};

#else

template <typename Base, typename Derived>
struct is_base_of : private detail::is_base_of_check<typename remove_cv<Base>::type, typename remove_cv<Derived>::type>, public bool_constant<detail::is_base_of_impl<typename remove_cv<Base>::type, typename remove_cv<Derived>::type>::value>
{};

#endif

} // namespace traits
} // namespace vx
