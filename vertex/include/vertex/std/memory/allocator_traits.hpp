#pragma once

#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex/base/type_traits.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/os/heap.hpp"

namespace vx {
namespace mem {

//=========================================================================
// implementation details
//=========================================================================

namespace detail {

template <typename>
struct alloc_void
{
    using type = void;
};

template <typename>
struct alloc_no
{
    char x, y;
};

template <bool, typename T = void>
struct alloc_if
{};

template <typename T>
struct alloc_if<true, T>
{
    using type = T;
};

using alloc_false = traits::bool_constant<false>;

// value_type

template <typename A>
struct alloc_value_type
{
    using type = typename A::value_type;
};

// pointer

template <typename A, typename = void>
struct alloc_ptr
{
    using type = typename alloc_value_type<A>::type*;
};

template <typename A>
struct alloc_ptr<A, typename alloc_void<typename A::pointer>::type>
{
    using type = typename A::pointer;
};

// const_pointer

template <typename A, typename = void>
struct alloc_const_ptr
{
    using type = const typename alloc_value_type<A>::type*;
};

template <typename A>
struct alloc_const_ptr<A, typename alloc_void<typename A::const_pointer>::type>
{
    using type = typename A::const_pointer;
};

// void_pointer

template <typename A, typename = void>
struct alloc_void_ptr
{
    using type = void*;
};

template <typename A>
struct alloc_void_ptr<A, typename alloc_void<typename A::void_pointer>::type>
{
    using type = typename A::void_pointer;
};

// const_void_pointer

template <typename A, typename = void>
struct alloc_const_void_ptr
{
    using type = const void*;
};

template <typename A>
struct alloc_const_void_ptr<A, typename alloc_void<typename A::const_void_pointer>::type>
{
    using type = typename A::const_void_pointer;
};

// difference_type

template <typename A, typename = void>
struct alloc_diff_type
{
    using type = decltype(traits::declval<typename alloc_ptr<A>::type>() -
        traits::declval<typename alloc_ptr<A>::type>());
};

template <typename A>
struct alloc_diff_type<A, typename alloc_void<typename A::difference_type>::type>
{
    using type = typename A::difference_type;
};

// size_type

template <typename A, typename = void>
struct alloc_size_type
{
    using type = typename traits::make_unsigned<typename alloc_diff_type<A>::type>::type;
};

template <typename A>
struct alloc_size_type<A, typename alloc_void<typename A::size_type>::type>
{
    using type = typename A::size_type;
};

// rebind: A::rebind<T>::other, else A<U, Rest...> -> A<T, Rest...>

template <typename, typename>
struct alloc_to
{};

template <template <typename, typename...> class A, typename T, typename U, typename... V>
struct alloc_to<A<U, V...>, T>
{
    using type = A<T, V...>;
};

template <typename A, typename T, typename = void>
struct alloc_rebind
{
    using type = typename alloc_to<A, T>::type;
};

template <typename A, typename T>
struct alloc_rebind<A, T, typename alloc_void<typename A::template rebind<T>::other>::type>
{
    using type = typename A::template rebind<T>::other;
};

// propagate_on_container_copy_assignment

template <typename A, typename = void>
struct alloc_pocca
{
    using type = alloc_false;
};

template <typename A>
struct alloc_pocca<A, typename alloc_void<typename A::propagate_on_container_copy_assignment>::type>
{
    using type = typename A::propagate_on_container_copy_assignment;
};

// propagate_on_container_move_assignment

template <typename A, typename = void>
struct alloc_pocma
{
    using type = alloc_false;
};

template <typename A>
struct alloc_pocma<A, typename alloc_void<typename A::propagate_on_container_move_assignment>::type>
{
    using type = typename A::propagate_on_container_move_assignment;
};

// propagate_on_container_swap

template <typename A, typename = void>
struct alloc_pocs
{
    using type = alloc_false;
};

template <typename A>
struct alloc_pocs<A, typename alloc_void<typename A::propagate_on_container_swap>::type>
{
    using type = typename A::propagate_on_container_swap;
};

// is_always_equal

template <typename A, typename = void>
struct alloc_equal
{
    using type = traits::bool_constant<traits::is_empty<A>::value>;
};

template <typename A>
struct alloc_equal<A, typename alloc_void<typename A::is_always_equal>::type>
{
    using type = typename A::is_always_equal;
};

// equality comparison

template <typename A, bool = alloc_equal<A>::type::value>
struct alloc_equal_impl
{
    static constexpr bool apply(const A& a, const A& b) noexcept
    {
        return a == b;
    }
};

template <typename A>
struct alloc_equal_impl<A, true>
{
    static constexpr bool apply(const A&, const A&) noexcept
    {
        return true;
    }
};

// construct: A::construct(p, args...), else mem::construct_in_place

template <typename A, typename T, typename... Args>
class alloc_has_construct
{
    template <typename O>
    static auto check(int)
        -> alloc_no<decltype(traits::declval<O&>().construct(traits::declval<T*>(), traits::declval<Args&&>()...))>;

    template <typename>
    static char check(long);

public:

    static constexpr bool value = sizeof(check<A>(0)) > 1;
};

template <typename A, typename T, typename... Args>
inline typename alloc_if<alloc_has_construct<A, T, Args...>::value>::type
    alloc_construct(A& a, T* p, Args&&... args)
{
    a.construct(p, vx::forward<Args>(args)...);
}

template <typename A, typename T, typename... Args>
inline typename alloc_if<!alloc_has_construct<A, T, Args...>::value>::type
    alloc_construct(A&, T* p, Args&&... args)
{
    mem::construct_in_place(p, vx::forward<Args>(args)...);
}

// destroy: A::destroy(p), else mem::destroy_in_place

template <typename A, typename T>
class alloc_has_destroy
{
    template <typename O>
    static auto check(int) -> alloc_no<decltype(traits::declval<O&>().destroy(traits::declval<T*>()))>;

    template <typename>
    static char check(long);

public:

    static constexpr bool value = sizeof(check<A>(0)) > 1;
};

template <typename A, typename T>
inline typename alloc_if<alloc_has_destroy<A, T>::value>::type
    alloc_destroy(A& a, T* p) noexcept
{
    a.destroy(p);
}

template <typename A, typename T>
inline typename alloc_if<!alloc_has_destroy<A, T>::value>::type
    alloc_destroy(A&, T* p) noexcept
{
    mem::destroy_in_place(p);
}

// max_size: A::max_size(), else mem::max_array_size<value_type>() clamped to size_type

template <typename A>
class alloc_has_max_size
{
    template <typename O>
    static auto check(int) -> alloc_no<decltype(traits::declval<const O&>().max_size())>;

    template <typename>
    static char check(long);

public:

    static constexpr bool value = sizeof(check<A>(0)) > 1;
};

template <typename A>
inline typename alloc_if<alloc_has_max_size<A>::value, typename alloc_size_type<A>::type>::type
    alloc_max_size(const A& a) noexcept
{
    return a.max_size();
}

template <typename A>
inline typename alloc_if<!alloc_has_max_size<A>::value, typename alloc_size_type<A>::type>::type
    alloc_max_size(const A&) noexcept
{
    using size_type = typename alloc_size_type<A>::type;

    // max_array_size is in size_t; clamp in case size_type is narrower
    constexpr size_t limit = static_cast<size_t>(static_cast<size_type>(~static_cast<size_type>(0)));
    constexpr size_t array_max = mem::max_array_size<typename alloc_value_type<A>::type>();

    return static_cast<size_type>(array_max < limit ? array_max : limit);
}

// select_on_container_copy_construction: A's own, else a plain copy

template <typename A>
class alloc_has_soccc
{
    template <typename O>
    static auto check(int) -> alloc_no<decltype(traits::declval<const O&>().select_on_container_copy_construction())>;

    template <typename>
    static char check(long);

public:

    static constexpr bool value = sizeof(check<A>(0)) > 1;
};

template <typename A>
inline typename alloc_if<alloc_has_soccc<A>::value, A>::type
    alloc_select_copy(const A& a)
{
    return a.select_on_container_copy_construction();
}

template <typename A>
inline typename alloc_if<!alloc_has_soccc<A>::value, A>::type
    alloc_select_copy(const A& a)
{
    return a;
}

} // namespace detail

//=========================================================================
// reallocate support
//=========================================================================

// Specialize as true_type for an allocator that provides
//     pointer reallocate(pointer ptr, size_type old_count, size_type new_count) noexcept;
// Containers use it only for trivially copyable types. It is deliberately not
// detected, so that a derived allocator does not inherit it by accident.
template <typename A>
struct allocator_can_reallocate : traits::false_type
{};

//=========================================================================
// allocator_traits
//=========================================================================

template <typename A>
struct allocator_traits
{
    using allocator_type = A;
    using value_type = typename detail::alloc_value_type<A>::type;
    using pointer = typename detail::alloc_ptr<A>::type;
    using const_pointer = typename detail::alloc_const_ptr<A>::type;
    using void_pointer = typename detail::alloc_void_ptr<A>::type;
    using const_void_pointer = typename detail::alloc_const_void_ptr<A>::type;
    using difference_type = typename detail::alloc_diff_type<A>::type;
    using size_type = typename detail::alloc_size_type<A>::type;

    using propagate_on_container_copy_assignment = typename detail::alloc_pocca<A>::type;
    using propagate_on_container_move_assignment = typename detail::alloc_pocma<A>::type;
    using propagate_on_container_swap = typename detail::alloc_pocs<A>::type;
    using is_always_equal = typename detail::alloc_equal<A>::type;

    template <typename T>
    using rebind_alloc = typename detail::alloc_rebind<A, T>::type;

    template <typename T>
    using rebind_traits = allocator_traits<rebind_alloc<T>>;

    // Returns nullptr on failure. Never throws.
    VX_NO_DISCARD static pointer allocate(A& a, size_type n) noexcept
    {
        return a.allocate(n);
    }

    static void deallocate(A& a, pointer p, size_type n) noexcept
    {
        a.deallocate(p, n);
    }

    template <typename T, typename... Args>
    static void construct(A& a, T* p, Args&&... args)
    {
        detail::alloc_construct(a, p, vx::forward<Args>(args)...);
    }

    template <typename T>
    static void destroy(A& a, T* p) noexcept
    {
        detail::alloc_destroy(a, p);
    }

    static size_type max_size(const A& a) noexcept
    {
        return detail::alloc_max_size(a);
    }

    static A select_on_container_copy_construction(const A& a)
    {
        return detail::alloc_select_copy(a);
    }

    static constexpr bool equal(const A& a, const A& b) noexcept
    {
        return detail::alloc_equal_impl<A>::apply(a, b);
    }
};

} // namespace mem
} // namespace vx
