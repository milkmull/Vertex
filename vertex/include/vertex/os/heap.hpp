#pragma once

#include <cstdlib>

#include "vertex/base/memory.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"

// The source of all heap memory. Everything else should use vertex/core/memory.hpp.
//
// core/memory.hpp includes this file, so it may only include config and base.

// Optional user header that declares the functions and defines the macros
#if defined(VX_MEM_USER_CONFIG)
    #include VX_MEM_USER_CONFIG
#endif

#if defined(VX_MEM_ALLOCATE) != defined(VX_MEM_DEALLOCATE)
    #error "Define both VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE, or neither"
#endif

#if defined(VX_MEM_DEALLOCATE_SIZED) && !defined(VX_MEM_DEALLOCATE)
    #error "VX_MEM_DEALLOCATE_SIZED requires VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE"
#endif

#if defined(VX_MEM_REALLOCATE) && !defined(VX_MEM_ALLOCATE)
    #error "VX_MEM_REALLOCATE requires VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE"
#endif

#if !defined(VX_MEM_ALLOCATE)
    #define VX_MEM_ALLOCATE(bytes)        std::malloc(bytes)
    #define VX_MEM_DEALLOCATE(ptr)        std::free(ptr)
    #define VX_MEM_REALLOCATE(ptr, bytes) std::realloc(ptr, bytes)
#endif

#if !defined(VX_MEM_DEALLOCATE_SIZED)
    #define VX_MEM_DEALLOCATE_SIZED(ptr, bytes) (VX_UNUSED(bytes), VX_MEM_DEALLOCATE(ptr))
#endif

namespace vx {
namespace os {
namespace heap {

VX_NO_DISCARD VX_ALLOCATOR inline void* allocate(const size_t bytes) noexcept
{
    return VX_MEM_ALLOCATE(bytes);
}

// bytes must equal the size passed to allocate
inline void deallocate(void* ptr, const size_t bytes) noexcept
{
    VX_MEM_DEALLOCATE_SIZED(ptr, bytes);
}

// Resizes a block from allocate(). new_bytes must not be zero. Contents are moved
// bytewise. On failure returns nullptr and the old block is left untouched.
VX_NO_DISCARD inline void* reallocate(void* ptr, const size_t old_bytes, const size_t new_bytes) noexcept
{
#if defined(VX_MEM_REALLOCATE)
    VX_UNUSED(old_bytes);
    return VX_MEM_REALLOCATE(ptr, new_bytes);
#else
    // custom allocator without a reallocate hook
    void* const new_ptr = VX_MEM_ALLOCATE(new_bytes);

    if (new_ptr && ptr)
    {
        const size_t bytes = old_bytes < new_bytes ? old_bytes : new_bytes;

        if (bytes != 0)
        {
            mem::copy(new_ptr, ptr, bytes);
        }

        VX_MEM_DEALLOCATE_SIZED(ptr, old_bytes);
    }

    return new_ptr;
#endif
}

// for when the size is unknown
inline void deallocate_raw(void* ptr) noexcept
{
    VX_MEM_DEALLOCATE(ptr);
}

} // namespace heap
} // namespace os
} // namespace vx
