#pragma once

#include "vertex/core/_mem/_backends/msvc/caps.hpp"
#include "vertex/core/_mem/_backends/msvc/intrinsics.hpp"

namespace vx {
namespace mem {
namespace detail {

template <typename Base>
struct mem_ops_msvc : public Base
{
#if defined(VX_DETAIL_MEM_MSVC_MEMCPY)

    static inline void* copy(void* dst, const void* src, const size_t bytes) noexcept
    {
        return VX_DETAIL_MEM_MSVC_MEMCPY(Base::as_bytes(dst), Base::as_cbytes(src), bytes);
    }

#endif

#if defined(VX_DETAIL_MEM_MSVC_MEMMOVE)

    static inline void* move(void* dst, const void* src, const size_t bytes) noexcept
    {
        return VX_DETAIL_MEM_MSVC_MEMMOVE(Base::as_bytes(dst), Base::as_cbytes(src), bytes);
    }

#endif

#if defined(VX_DETAIL_MEM_MSVC_MEMSET)

    static inline void* set(void* dst, const int value, const size_t bytes) noexcept
    {
        const auto v = static_cast<char>(value);
        return VX_DETAIL_MEM_MSVC_MEMSET(Base::as_bytes(dst), static_cast<int>(v), bytes);
    }

#endif

#if defined(VX_DETAIL_MEM_MSVC_MEMCMP)

    static inline int compare(const void* a, const void* b, const size_t bytes) noexcept
    {
        return VX_DETAIL_MEM_MSVC_MEMCMP(static_cast<const char*>(a), static_cast<const char*>(b), bytes);
    }

#endif

#if defined(VX_DETAIL_MEM_MSVC_MEMCHR)

    static inline const void* find(const void* src, const int value, const size_t bytes) noexcept
    {
        const auto v = static_cast<char>(value);
        return VX_DETAIL_MEM_MSVC_MEMCHR(static_cast<const char*>(src), static_cast<int>(v), bytes);
    }

#endif
};

template <typename Base>
struct mem_compiler_ops : mem_ops_msvc<Base>
{};

} // namespace detail
} // namespace mem
} // namespace vx
