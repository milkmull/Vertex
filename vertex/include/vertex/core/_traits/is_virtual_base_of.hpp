#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/intrinsics.hpp"
#include "vertex/core/_traits/is_class.hpp"
#include "vertex/core/_traits/is_complete.hpp"
#include "vertex/core/_traits/is_same.hpp"
#include "vertex/core/_traits/remove_cv.hpp"

#if !defined(VX_DETAIL_TRAITS_IS_VIRTUAL_BASE_OF)
    #include "vertex/core/_traits/is_base_of.hpp"
    #include "vertex/core/_traits/is_convertible.hpp"
    #include "vertex/core/_traits/is_final.hpp"
#endif

namespace vx {
namespace traits {
namespace detail {

// Standard precondition: if Base and Derived are non-union class types and not
// the same type (ignoring cv), Derived must be complete. Checked here so the
// diagnostic is clear. Listed as the first base of is_virtual_base_of so it is
// instantiated before the computation of the value.
template <typename Base, typename Derived, bool = is_class<Base>::value && is_class<Derived>::value && !is_same<Base, Derived>::value>
struct is_virtual_base_of_check
{};

template <typename Base, typename Derived>
struct is_virtual_base_of_check<Base, Derived, true>
{
    static_assert(is_complete<Derived>::value,
        "is_virtual_base_of requires Derived to be a complete type");
};

#if !defined(VX_DETAIL_TRAITS_IS_VIRTUAL_BASE_OF)

// Probe: derive from Derived and virtually from Base.
//  - Base is a virtual base of Derived     -> one shared Base subobject, probe* converts to Base*
//  - Base is a non-virtual base of Derived -> two Base subobjects, conversion is ambiguous
// Access is irrelevant: ambiguity is resolved before access checking.
template <typename Base, typename Derived>
struct is_virtual_base_of_probe : Derived, virtual Base
{};

template <typename Base, typename Derived>
struct is_virtual_base_of_object
{
    // A final Derived cannot be derived from, so the probe cannot be built.
    // (Base cannot be final here, since it is a base of Derived.)
    static_assert(!is_final<Derived>::value,
        "is_virtual_base_of fallback cannot handle final classes on this compiler");

    using type = bool_constant<is_convertible<is_virtual_base_of_probe<Base, Derived>*, Base*>::value>;
};

// Not applicable: non-class types, references, pointers, identical types,
// or Base is not a base of Derived at all.
template <typename Base, typename Derived, bool = is_class<Base>::value && is_class<Derived>::value && !is_same<Base, Derived>::value && is_base_of<Base, Derived>::value>
struct is_virtual_base_of_impl : false_type
{};

template <typename Base, typename Derived>
struct is_virtual_base_of_impl<Base, Derived, true> : is_virtual_base_of_object<Base, Derived>::type
{};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_VIRTUAL_BASE_OF)

// Compiler intrinsic. Handles references, pointers and non-class types
// itself (all false).
template <typename Base, typename Derived>
struct is_virtual_base_of : private detail::is_virtual_base_of_check<typename remove_cv<Base>::type, typename remove_cv<Derived>::type>, public bool_constant<VX_DETAIL_TRAITS_IS_VIRTUAL_BASE_OF(Base, Derived)>
{};

#else

// Fallback built from existing traits. The probe cannot derive from cv-qualified
// types, so strip cv first.
template <typename Base, typename Derived>
struct is_virtual_base_of : private detail::is_virtual_base_of_check<typename remove_cv<Base>::type, typename remove_cv<Derived>::type>, public bool_constant<detail::is_virtual_base_of_impl<typename remove_cv<Base>::type, typename remove_cv<Derived>::type>::value>
{};

#endif

} // namespace traits
} // namespace vx
