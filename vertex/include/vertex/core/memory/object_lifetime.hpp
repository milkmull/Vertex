#pragma once

#include <new>

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/traits/is_trivially_default_constructible.hpp"
#include "vertex/core/traits/is_trivially_destructible.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace mem {

namespace detail {

template <typename T>
inline void* voidify(T* ptr) noexcept
{
    return const_cast<void*>(static_cast<const volatile void*>(ptr));
}

//=========================================================================
// default construction: trivial types are default-initialized (no zeroing)
//=========================================================================

template <typename T, bool Trivial = traits::is_trivially_default_constructible<T>::value>
struct default_constructor
{
    static void apply(T* ptr)
    {
        ::new (voidify(ptr)) T();
    }
};

template <typename T>
struct default_constructor<T, true>
{
    // default-initialization: no zeroing for trivial types
    static void apply(T* ptr)
    {
        ::new (voidify(ptr)) T;
    }
};

//=========================================================================
// construction by arity: general case vs. no arguments
//=========================================================================

template <typename T, typename... Args>
struct constructor
{
    static void apply(T* ptr, Args&&... args)
    {
        ::new (voidify(ptr)) T(vx::forward<Args>(args)...);
    }
};

template <typename T>
struct constructor<T>
{
    static void apply(T* ptr)
    {
        default_constructor<T>::apply(ptr);
    }
};

//=========================================================================
// destruction
//=========================================================================

template <typename T, bool Trivial = traits::is_trivially_destructible<T>::value>
struct destructor
{
    static void apply(T* ptr)
    {
        ptr->~T();
    }
};

template <typename T>
struct destructor<T, true>
{
    static void apply(T*) noexcept
    {}
};

//=========================================================================
// allocation: normal vs over-aligned
//=========================================================================

template <typename T, bool Normal = (alignof(T) <= max_align)>
struct storage_allocator
{
    static void* allocate()
    {
        return mem::allocate(sizeof(T));
    }

    static void deallocate(T* ptr)
    {
        mem::deallocate(voidify(ptr), sizeof(T));
    }
};

template <typename T>
struct storage_allocator<T, false>
{
    static void* allocate()
    {
        return mem::allocate_aligned<alignof(T)>(sizeof(T));
    }

    static void deallocate(T* ptr)
    {
        mem::deallocate_aligned<alignof(T)>(voidify(ptr), sizeof(T));
    }
};

} // namespace detail

//=========================================================================
// construct
//=========================================================================

template <typename T, typename... Args>
void construct_in_place(T* ptr, Args&&... args)
{
    detail::constructor<T, Args...>::apply(ptr, vx::forward<Args>(args)...);
}

template <typename T, typename... Args>
VX_NO_DISCARD VX_ALLOCATOR T* construct(Args&&... args)
{
    void* raw_ptr = detail::storage_allocator<T>::allocate();

    if VX_UNLIKELY (!raw_ptr)
    {
        return nullptr;
    }

    T* ptr = static_cast<T*>(raw_ptr);
    construct_in_place(ptr, vx::forward<Args>(args)...);
    return ptr;
}

//=========================================================================
// destroy
//=========================================================================

template <typename T>
void destroy_in_place(T* ptr)
{
    detail::destructor<T>::apply(ptr);
}

template <typename T>
void destroy(T* ptr)
{
    VX_ASSERT(ptr != nullptr);
    destroy_in_place(ptr);
    detail::storage_allocator<T>::deallocate(ptr);
}

template <typename T>
void destroy_safe(T*& ptr)
{
    if (ptr)
    {
        destroy(ptr);
        ptr = nullptr;
    }
}

} // namespace mem
} // namespace vx
