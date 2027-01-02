#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/os/heap.hpp"

// Constructs and destroys single objects on the heap.

namespace vx {
namespace mem {

namespace detail {

//=========================================================================
// allocation: normal vs over-aligned
//=========================================================================

template <typename T, bool Normal = (alignof(T) <= max_align)>
struct storage_allocator
{
    static void* allocate()
    {
        return os::heap::allocate(sizeof(T));
    }

    static void deallocate(T* ptr)
    {
        os::heap::deallocate(voidify(ptr), sizeof(T));
    }
};

template <typename T>
struct storage_allocator<T, false>
{
    static void* allocate()
    {
        return os::heap::allocate_aligned<alignof(T)>(sizeof(T));
    }

    static void deallocate(T* ptr)
    {
        os::heap::deallocate_aligned<alignof(T)>(voidify(ptr), sizeof(T));
    }
};

} // namespace detail

//=========================================================================
// construct
//=========================================================================

// Returns nullptr if the allocation fails.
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

// ptr must have the type it was constructed with. A pointer to a base is not enough, even
// with a virtual destructor: the size and the address of the block come from T.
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
