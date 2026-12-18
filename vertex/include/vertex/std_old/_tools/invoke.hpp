#pragma once

#include "vertex/config/cxx_features.hpp"

#if VX_HAVE_STD_INVOKE
    #include <functional>
#endif // VX_HAVE_STD_INVOKE

#include "vertex/config/type_traits.hpp"

namespace vx {
namespace fn {

//==============================================================================
// 10. invoke helpers
//==============================================================================

#if VX_HAVE_STD_IS_INVOKABLE

template <typename Fn, typename... Args>
using invoke_result = std::invoke_result<Fn, Args...>;

template <typename Fn, typename... Args>
using is_invocable = std::is_invocable<Fn, Args...>;

template <typename Fn, typename... Args>
using is_nothrow_invocable = std::is_nothrow_invocable<Fn, Args...>;

#else

namespace detail {

// https://github.com/gcc-mirror/gcc/blob/da8aaa7784810e23123639c06c22eb6d37ec945c/libstdc%2B%2B-v3/include/bits/invoke.h#L55

template <typename T>
struct success_type
{
    using type = T;
};

struct failure_type
{};

struct invoke_memfun_ref
{};
struct invoke_memfun_deref
{};
struct invoke_memobj_ref
{};
struct invoke_memobj_deref
{};
struct invoke_other
{};

// Associate a tag type with a specialization of success_type.
template <typename T, typename Tag>
struct result_of_success : success_type<T>
{
    using invoke_type = Tag;
};

//------------------------------------------------------------------------------
// result_of_memobj
//------------------------------------------------------------------------------

// https://github.com/gcc-mirror/gcc/blob/3014f8787196d7c0d15d24195c8f07167968ff55/libstdc%2B%2B-v3/include/std/traits#L2675

// [Fn.require] paragraph 1 bullet 3:
struct result_of_memobj_ref_impl
{
    template <typename FnPtr, typename T>
    static result_of_success<decltype(std::declval<T>().*std::declval<FnPtr>()), invoke_memobj_ref> test(int);

    template <typename, typename>
    static failure_type test(...);
};

template <typename MemPtr, typename Arg>
struct result_of_memobj_ref : private result_of_memobj_ref_impl
{
    using type = decltype(test<MemPtr, Arg>(0));
};

// [Fn.require] paragraph 1 bullet 4:
struct result_of_memobj_deref_impl
{
    template <typename FnPtr, typename T>
    static result_of_success<decltype((*std::declval<T>()).*std::declval<FnPtr>()), invoke_memobj_deref> test(int);

    template <typename, typename>
    static failure_type test(...);
};

template <typename MemPtr, typename Arg>
struct result_of_memobj_deref : private result_of_memobj_deref_impl
{
    using type = decltype(test<MemPtr, Arg>(0));
};

template <typename MemPtr, typename Arg>
struct result_of_memobj
{};

template <typename Res, typename T, typename Arg>
struct result_of_memobj<Res T::*, Arg>
{
    using Argval = remove_cvref_t<Arg>;
    using MemPtr = Res T::*;

    using type = typename std::conditional<
        disjunction<
            std::is_same<Argval, T>,
            std::is_base_of<T, Argval>>::value,
        result_of_memobj_ref<MemPtr, Arg>,
        result_of_memobj_deref<MemPtr, Arg>>::type;
};

//------------------------------------------------------------------------------
// result_of_memfun
//------------------------------------------------------------------------------

// [Fn.require] paragraph 1 bullet 1:
struct result_of_memfun_ref_impl
{
    template <typename FnPtr, typename T, typename... Args>
    static result_of_success<decltype((std::declval<T>().*std::declval<FnPtr>())(std::declval<Args>()...)), invoke_memfun_ref> test(int);

    template <typename...>
    static failure_type test(...);
};

template <typename MemPtr, typename Arg, typename... Args>
struct result_of_memfun_ref : private result_of_memfun_ref_impl
{
    using type = decltype(test<MemPtr, Arg, Args...>(0));
};

// [Fn.require] paragraph 1 bullet 2:
struct result_of_memfun_deref_impl
{
    template <typename FnPtr, typename T, typename... Args>
    static result_of_success<decltype(((*std::declval<T>()).*std::declval<FnPtr>())(std::declval<Args>()...)), invoke_memfun_deref> test(int);

    template <typename...>
    static failure_type test(...);
};

template <typename MemPtr, typename Arg, typename... Args>
struct result_of_memfun_deref : private result_of_memfun_deref_impl
{
    using type = decltype(test<MemPtr, Arg, Args...>(0));
};

template <typename MemPtr, typename Arg, typename... Args>
struct result_of_memfun;

template <typename Res, typename T, typename Arg, typename... Args>
struct result_of_memfun<Res T::*, Arg, Args...>
{
    using Argval = typename std::remove_reference<Arg>::type;
    using MemPtr = Res T::*;

    using type = typename std::conditional<
        std::is_base_of<T, Argval>::value,
        result_of_memfun_ref<MemPtr, Arg, Args...>,
        result_of_memfun_deref<MemPtr, Arg, Args...>>::type;
};

//------------------------------------------------------------------------------
// inv_unwrap
//------------------------------------------------------------------------------

// Used by result_of, invoke etc. to unwrap a reference_wrapper.
template <typename T, typename U = remove_cvref_t<T>>
struct inv_unwrap
{
    using type = T;
};

template <typename T, typename U>
struct inv_unwrap<T, std::reference_wrapper<U>>
{
    using type = U&;
};

//------------------------------------------------------------------------------
// result_of
//------------------------------------------------------------------------------

template <bool, bool, typename Fn, typename... Args>
struct result_of_impl
{};

template <typename MemPtr, typename Arg>
struct result_of_impl<true, false, MemPtr, Arg> : result_of_memobj<typename std::decay<MemPtr>::type, typename inv_unwrap<Arg>::type>
{};

template <typename MemPtr, typename Arg, typename... Args>
struct result_of_impl<false, true, MemPtr, Arg, Args...> : result_of_memfun<typename std::decay<MemPtr>::type, typename inv_unwrap<Arg>::type, Args...>
{};

// [Fn.require] paragraph 1 bullet 5:
struct result_of_other_impl
{
    template <typename Fn, typename... Args>
    static result_of_success<decltype(std::declval<Fn>()(std::declval<Args>()...)), invoke_other> test(int);

    template <typename...>
    static failure_type test(...);
};

template <typename Fn, typename... Args>
struct result_of_impl<false, false, Fn, Args...> : private result_of_other_impl
{
    using type = decltype(test<Fn, Args...>(0));
};

} // namespace detail

//------------------------------------------------------------------------------
// invoke_result
//------------------------------------------------------------------------------

// https://github.com/gcc-mirror/gcc/blob/c207dcf393b864adc8eb41bbbcd630a6cfdc145a/libstdc%2B%2B-v3/include/std/traits#L2796

template <typename Fn, typename... Args>
struct invoke_result : detail::result_of_impl<std::is_member_object_pointer<typename std::remove_reference<Fn>::type>::value, std::is_member_function_pointer<typename std::remove_reference<Fn>::type>::value, Fn, Args...>::type
{};

namespace detail {

//------------------------------------------------------------------------------
// is_invocable
//------------------------------------------------------------------------------

template <typename Res, typename Ret, bool = std::is_void<Ret>::value, typename = void>
struct is_invocable_impl : std::false_type
{
    using nothrow_conv = std::false_type; // For is_nothrow_invocable_r
};

// Used for valid INVOKE and INVOKE<void> expressions.
template <typename Res, typename Ret>
struct is_invocable_impl<Res, Ret, /* std::is_void<Ret> = */ true, void_t<typename Res::type>> : std::true_type
{
    using nothrow_conv = std::true_type; // For is_nothrow_invocable_r
};

// https://github.com/gcc-mirror/gcc/blob/c207dcf393b864adc8eb41bbbcd630a6cfdc145a/libstdc%2B%2B-v3/include/std/traits#L3171

VX_WARNING_PUSH()
VX_WARNING_DISABLE_GCC("-Wctor-dtor-privacy")

// Used for INVOKE<R> expressions to check the implicit conversion to R.
template <typename Res, typename Ret>
struct is_invocable_impl<Res, Ret, /* std::is_void<Ret> = */ false, void_t<typename Res::type>>
{
private:

    // The type of the INVOKE expression.
    using Res_t = typename Res::type;

    // Unlike declval, this doesn't add_rvalue_reference, so it respects
    // guaranteed copy elision.
    static Res_t get() noexcept;

    // Used to check if Res_t can implicitly convert to T.
    template <typename T>
    static void conv(typename type_identity<T>::type) noexcept;

    // This overload is viable if INVOKE(f, args...) can convert to T.
    template <typename T, bool nothrow = noexcept(conv<T>(get())), typename = decltype(conv<T>(get())),

    #if VX_HAS_BUILTIN(__reference_converts_from_temporary)
        bool dangle = __reference_converts_from_temporary(T, Res_t)
    #else
        bool dangle = false
    #endif
        >
    static bool_constant<nothrow && !dangle> test(int);

    template <typename T, bool = false>
    static std::false_type test(...);

public:

    // For is_invocable_r
    using type = decltype(test<Ret, /* Nothrow = */ true>(1));

    // For is_nothrow_invocable_r
    using nothrow_conv = decltype(test<Ret>(1));
};

VX_WARNING_POP()

} // namespace detail

template <typename Fn, typename... Args>
struct is_invocable : detail::is_invocable_impl<invoke_result<Fn, Args...>, void>::type
{};

namespace detail {

//------------------------------------------------------------------------------
// call_is_nothrow
//------------------------------------------------------------------------------

template <typename Fn, typename T, typename... Args>
constexpr bool call_is_nt(invoke_memfun_ref)
{
    using U = typename inv_unwrap<T>::type;
    return noexcept((std::declval<U>().*std::declval<Fn>())(std::declval<Args>()...));
}

template <typename Fn, typename T, typename... Args>
constexpr bool call_is_nt(invoke_memfun_deref)
{
    return noexcept(((*std::declval<T>()).*std::declval<Fn>())(std::declval<Args>()...));
}

template <typename Fn, typename T>
constexpr bool call_is_nt(invoke_memobj_ref)
{
    using U = typename inv_unwrap<T>::type;
    return noexcept(std::declval<U>().*std::declval<Fn>());
}

template <typename Fn, typename T>
constexpr bool call_is_nt(invoke_memobj_deref)
{
    return noexcept((*std::declval<T>()).*std::declval<Fn>());
}

template <typename Fn, typename... Args>
constexpr bool call_is_nt(invoke_other)
{
    return noexcept(std::declval<Fn>()(std::declval<Args>()...));
}

template <typename Res, typename Fn, typename... Args>
struct call_is_nothrow_impl : bool_constant<call_is_nt<Fn, Args...>(typename Res::invoke_type{})>
{};

template <typename Fn, typename... Args>
using call_is_nothrow = call_is_nothrow_impl<invoke_result<Fn, Args...>, Fn, Args...>;

} // namespace detail

template <typename Fn, typename... Args>
struct is_nothrow_invocable : conjunction<is_invocable<Fn, Args...>, detail::call_is_nothrow<Fn, Args...>>::type
{};

#endif // VX_HAVE_STD_IS_INVOKABLE

#if VX_HAVE_STD_INVOKE

template <typename Callable, typename... Args>
constexpr auto invoke(Callable&& fn, Args&&... args) noexcept(type_traits::is_nothrow_invocable<Callable, Args...>::value)
{
    return std::invoke(std::forward<Callable>(fn), std::forward<Args>(args)...);
}

#else

// https://github.com/gcc-mirror/gcc/blob/e8c2f3a427a96a8626f005d4b38492b5d0a96c03/libstdc%2B%2B-v3/include/bits/invoke.h#L92

//=============================================================================
// invoke
//=============================================================================

namespace _priv {

// Used by invoke_impl instead of std::forward<T> so that a
// reference_wrapper is converted to an lvalue-reference.
template <typename T, typename U = typename type_traits::_priv::inv_unwrap<T>::type>
constexpr U&& invfwd(typename std::remove_reference<T>::type& t) noexcept
{
    return static_cast<U&&>(t);
}

template <typename Res, typename Fn, typename... Args>
constexpr Res invoke_impl(type_traits::_priv::invoke_other, Fn&& fn, Args&&... args)
{
    return std::forward<Fn>(fn)(std::forward<Args>(args)...);
}

template <typename Res, typename MemFn, typename T, typename... Args>
constexpr Res invoke_impl(type_traits::_priv::invoke_memfun_ref, MemFn&& fn, T&& t, Args&&... args)
{
    return (invfwd<T>(t).*Fn)(std::forward<Args>(args)...);
}

template <typename Res, typename MemFn, typename T, typename... Args>
constexpr Res invoke_impl(type_traits::_priv::invoke_memfun_deref, MemFn&& fn, T&& t, Args&&... args)
{
    return ((*std::forward<T>(t)).*fn)(std::forward<Args>(args)...);
}

template <typename Res, typename MemPtr, typename T>
constexpr Res invoke_impl(type_traits::_priv::invoke_memobj_ref, MemPtr&& fn, T&& t)
{
    return invfwd<T>(t).*fn;
}

template <typename Res, typename MemPtr, typename T>
constexpr Res invoke_impl(type_traits::_priv::invoke_memobj_deref, MemPtr&& fn, T&& t)
{
    return (*std::forward<T>(t)).*fn;
}

} // namespace _priv

/// Invoke a callable object.
template <typename Callable, typename... Args>
constexpr typename type_traits::invoke_result<Callable, Args...>::type
    invoke(Callable&& fn, Args&&... args) noexcept(type_traits::is_nothrow_invocable<Callable, Args...>::value)
{
    using Res = type_traits::invoke_result<Callable, Args...>;
    using T = typename Res::type;
    using tag = typename Res::invoke_type;
    return type_traits::_priv::invoke_impl<T>(
        tag{},
        std::forward<Callable>(fn),
        std::forward<Args>(args)...);
}

#endif // VX_HAVE_STD_INVOKE

//==============================================================================
// function pass helper
//==============================================================================

namespace _priv {

// pass function object by value as a reference
template <typename Func>
struct ref_func
{

    template <typename... Args>
    constexpr decltype(auto) operator()(Args&&... args)
    {
        VX_IF_CONSTEXPR (std::is_member_pointer<Func>::value)
        {
            return invoke(func, std::forward<Args>(args)...);
        }
        else
        {
            return func(std::forward<Args>(args)...);
        }
    }

    Func& func;
};

} // namespace _priv

template <typename Func>
VX_NO_DISCARD constexpr auto pass_func(Func& func) noexcept
{
    constexpr bool pass_by_value = ((sizeof(Func) <= sizeof(void*)) &&
        std::is_trivially_copy_constructible<Func>::value &&
        std::is_trivially_destructible<Func>::value);

    VX_IF_CONSTEXPR (pass_by_value)
    {
        return func;
    }
    else
    {
        // pass functor by "reference"
        return _priv::ref_func<Func>{ func };
    }
}

} // namespace fn
} // namespace vx
