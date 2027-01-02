#pragma once

#include "vertex/config/language.hpp"

#if VX_CPP_STANDARD >= 20
    #include <memory> // std::to_address
#endif

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/decay.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/is_function.hpp"

namespace vx {
namespace mem {

namespace detail {

template <typename...>
struct address_void
{
    using type = void;
};

template <typename P, typename = void>
struct has_ptr : traits::false_type
{};

template <typename P>
struct has_ptr<P, typename address_void<decltype(traits::declval<const P&>().ptr())>::type> : traits::true_type
{};

template <typename P, typename = void>
struct has_arrow : traits::false_type
{};

template <typename P>
struct has_arrow<P, typename address_void<decltype(traits::declval<const P&>().operator->())>::type> : traits::true_type
{};

// No members by default, so to_address drops out of overload resolution
template <typename P, bool = has_ptr<P>::value, bool = has_arrow<P>::value>
struct address_traits
{};

// Raw pointer: end of the recursion
template <typename T>
struct address_traits<T*, false, false>
{
    static_assert(!traits::is_function<T>::value, "to_address: function pointers are not supported");

    using type = T*;

    static constexpr type get(T* p) noexcept
    {
        return p;
    }
};

// .ptr() is preferred over operator->
template <typename P, bool HasArrow>
struct address_traits<P, true, HasArrow>
{
    using next = address_traits<typename traits::decay<decltype(traits::declval<const P&>().ptr())>::type>;
    using type = typename next::type;

    static constexpr type get(const P& p) noexcept
    {
        return next::get(p.ptr());
    }
};

template <typename P>
struct address_traits<P, false, true>
{
    using next = address_traits<typename traits::decay<decltype(traits::declval<const P&>().operator->())>::type>;
    using type = typename next::type;

    static constexpr type get(const P& p) noexcept
    {
#if defined(__cpp_lib_to_address)
        // Checked iterators of the standard library assert in operator-> when they are
        // one past the end. std::to_address knows how to get around that.
        return std::to_address(p);
#else
        return next::get(p.operator->());
#endif
    }
};

} // namespace detail

template <typename T>
constexpr T* to_address(T* p) noexcept
{
    static_assert(!traits::is_function<T>::value, "to_address: function pointers are not supported");
    return p;
}

// Fancy pointers and iterators. Never calls operator*.
template <typename P, typename R = typename detail::address_traits<P>::type>
constexpr R to_address(const P& p) noexcept
{
    return detail::address_traits<P>::get(p);
}

} // namespace mem
} // namespace vx
