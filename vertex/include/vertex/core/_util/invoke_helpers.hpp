#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/conditional.hpp"
#include "vertex/core/_traits/decay.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/is_base_of.hpp"
#include "vertex/core/_traits/is_complete.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/is_same.hpp"
#include "vertex/core/_traits/is_void.hpp"
#include "vertex/core/_traits/remove_cv_ref.hpp"

namespace vx {
namespace detail {
namespace invoke_detail {

//------------------------------------------------------------------------------
// Precondition helpers
//------------------------------------------------------------------------------

// Standard precondition for invoke_result and the is_*invocable* traits: every
// type must be complete, cv void, or an array of unknown bound. Function types
// are accepted too, since they are not object types but are valid callables.
template <typename T>
struct invoke_unbounded_array : traits::false_type
{};

template <typename T>
struct invoke_unbounded_array<T[]> : traits::true_type
{};

template <typename T>
struct invoke_arg_ok : traits::bool_constant<traits::is_complete<T>::value || traits::is_void<T>::value || traits::is_function<T>::value || invoke_unbounded_array<T>::value>
{};

template <typename... Ts>
struct invoke_args_ok : traits::true_type
{};

template <typename T, typename... Ts>
struct invoke_args_ok<T, Ts...> : traits::bool_constant<invoke_arg_ok<T>::value && invoke_args_ok<Ts...>::value>
{};

//------------------------------------------------------------------------------
// Result carriers (no ::type on failure is what makes invoke_result SFINAE-friendly)
//------------------------------------------------------------------------------

template <typename T>
struct success_type
{
    using type = T;
};

struct failure_type
{};

//------------------------------------------------------------------------------
// is_reference_wrapper
//------------------------------------------------------------------------------

// Structural detection of std::reference_wrapper without including
// <functional>: a nested `type` and a const get() returning type&. Anything
// with that shape is unwrapped, a deliberate trade-off against naming the std
// type.
struct is_reference_wrapper_probe
{
    template <typename T>
    static traits::bool_constant<traits::is_same<decltype(traits::declval<const T&>().get()), typename T::type&>::value> test(int);

    template <typename>
    static traits::false_type test(...);
};

template <typename T>
struct is_reference_wrapper_object
{
    using type = decltype(is_reference_wrapper_probe::test<T>(0));
};

template <typename T>
struct is_reference_wrapper : is_reference_wrapper_object<T>::type
{};

//------------------------------------------------------------------------------
// INVOKE classification
//------------------------------------------------------------------------------

// How the object argument of a member pointer is reached.
struct invoke_ref_kind
{}; // obj.*f          (object is the class or derived from it)
struct invoke_refwrap_kind
{}; // obj.get().*f    (object is a reference_wrapper)
struct invoke_deref_kind
{}; // (*obj).*f       (anything else, assumed pointer-like)

template <typename Kind>
struct invoke_memfun_tag
{};

template <typename Kind>
struct invoke_memobj_tag
{};

struct invoke_other_tag
{};

template <typename Class, typename Obj>
struct invoke_member_kind
{
    using type = typename traits::conditional<traits::is_base_of<Class, typename traits::remove_cv_ref<Obj>::type>::value,
        invoke_ref_kind,
        typename traits::conditional<is_reference_wrapper<typename traits::remove_cv_ref<Obj>::type>::value, invoke_refwrap_kind, invoke_deref_kind>::type>::type;
};

// Primary: a plain call f(args...). A member pointer with no object argument
// also lands here and fails the call, which is what we want.
template <typename Fn, typename... Args>
struct invoke_tag
{
    using type = invoke_other_tag;
};

template <typename M, typename Class, typename Obj, typename... Args>
struct invoke_tag<M Class::*, Obj, Args...>
{
    using kind = typename invoke_member_kind<Class, Obj>::type;
    using type = typename traits::conditional<traits::is_function<M>::value, invoke_memfun_tag<kind>, invoke_memobj_tag<kind>>::type;
};

// Fn is decayed: the member pointer may arrive as an lvalue or const reference.
template <typename Fn, typename... Args>
using invoke_tag_t = typename invoke_tag<typename traits::decay<Fn>::type, Args...>::type;

//------------------------------------------------------------------------------
// invoke_impl: the one definition of INVOKE
//------------------------------------------------------------------------------

// The return type is the type of the INVOKE expression (invoke_result), the
// noexcept specification mirrors it (is_nothrow_invocable) and the body is the
// call itself (invoke). An ill-formed expression is a substitution failure.
// Exactly one tag is selected per call, so a class derived from the member's
// class that also has operator* is never ambiguous.

template <typename Fn, typename... Args>
constexpr auto invoke_impl(invoke_other_tag, Fn&& f, Args&&... args) noexcept(noexcept(static_cast<Fn&&>(f)(static_cast<Args&&>(args)...)))
    -> decltype(static_cast<Fn&&>(f)(static_cast<Args&&>(args)...))
{
    return static_cast<Fn&&>(f)(static_cast<Args&&>(args)...);
}

// [func.require] bullet 1: (t1.*f)(t2...)
template <typename Fn, typename Obj, typename... Args>
constexpr auto invoke_impl(invoke_memfun_tag<invoke_ref_kind>, Fn&& f, Obj&& obj, Args&&... args) noexcept(noexcept((static_cast<Obj&&>(obj).*f)(static_cast<Args&&>(args)...)))
    -> decltype((static_cast<Obj&&>(obj).*f)(static_cast<Args&&>(args)...))
{
    return (static_cast<Obj&&>(obj).*f)(static_cast<Args&&>(args)...);
}

// bullet 1 with a reference_wrapper: (t1.get().*f)(t2...)
template <typename Fn, typename Obj, typename... Args>
constexpr auto invoke_impl(invoke_memfun_tag<invoke_refwrap_kind>, Fn&& f, Obj&& obj, Args&&... args) noexcept(noexcept((static_cast<Obj&&>(obj).get().*f)(static_cast<Args&&>(args)...)))
    -> decltype((static_cast<Obj&&>(obj).get().*f)(static_cast<Args&&>(args)...))
{
    return (static_cast<Obj&&>(obj).get().*f)(static_cast<Args&&>(args)...);
}

// bullet 2: ((*t1).*f)(t2...)
template <typename Fn, typename Obj, typename... Args>
constexpr auto invoke_impl(invoke_memfun_tag<invoke_deref_kind>, Fn&& f, Obj&& obj, Args&&... args) noexcept(noexcept(((*static_cast<Obj&&>(obj)).*f)(static_cast<Args&&>(args)...)))
    -> decltype(((*static_cast<Obj&&>(obj)).*f)(static_cast<Args&&>(args)...))
{
    return ((*static_cast<Obj&&>(obj)).*f)(static_cast<Args&&>(args)...);
}

// Member data pointers take exactly one object argument.

// bullet 3: t1.*f
template <typename Fn, typename Obj>
constexpr auto invoke_impl(invoke_memobj_tag<invoke_ref_kind>, Fn&& f, Obj&& obj) noexcept(noexcept(static_cast<Obj&&>(obj).*f))
    -> decltype(static_cast<Obj&&>(obj).*f)
{
    return static_cast<Obj&&>(obj).*f;
}

// bullet 3 with a reference_wrapper: t1.get().*f
template <typename Fn, typename Obj>
constexpr auto invoke_impl(invoke_memobj_tag<invoke_refwrap_kind>, Fn&& f, Obj&& obj) noexcept(noexcept(static_cast<Obj&&>(obj).get().*f))
    -> decltype(static_cast<Obj&&>(obj).get().*f)
{
    return static_cast<Obj&&>(obj).get().*f;
}

// bullet 4: (*t1).*f
template <typename Fn, typename Obj>
constexpr auto invoke_impl(invoke_memobj_tag<invoke_deref_kind>, Fn&& f, Obj&& obj) noexcept(noexcept((*static_cast<Obj&&>(obj)).*f))
    -> decltype((*static_cast<Obj&&>(obj)).*f)
{
    return (*static_cast<Obj&&>(obj)).*f;
}

//------------------------------------------------------------------------------
// invoke_r_impl
//------------------------------------------------------------------------------

// invoke_r: a cv void R discards the result, anything else converts implicitly
// (so C++17 guaranteed elision applies to the return).
template <typename Ret, typename Fn, typename... Args>
constexpr Ret invoke_r_impl(traits::false_type, Fn&& f, Args&&... args)
{
    return invoke_impl(invoke_tag_t<Fn, Args...>(), static_cast<Fn&&>(f), static_cast<Args&&>(args)...);
}

// Not constexpr: a void constexpr function is ill-formed in C++11.
template <typename Ret, typename Fn, typename... Args>
void invoke_r_impl(traits::true_type, Fn&& f, Args&&... args)
{
    static_cast<void>(invoke_impl(invoke_tag_t<Fn, Args...>(), static_cast<Fn&&>(f), static_cast<Args&&>(args)...));
}

} // namespace invoke_detail
} // namespace detail
} // namespace vx
