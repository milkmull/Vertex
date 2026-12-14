#pragma once

#include "vertex/config/types.hpp"

namespace vx {
namespace mem {
namespace detail {

struct mem_ops_generic
{
    //=========================================================================
    // Pointer helpers (shared by the backends, which derive from this struct)
    //=========================================================================

    static inline char* as_bytes(void* p) noexcept
    {
        return const_cast<char*>(reinterpret_cast<const volatile char*>(p));
    }

    static inline const char* as_cbytes(const void* p) noexcept
    {
        return const_cast<const char*>(reinterpret_cast<const volatile char*>(p));
    }

    //=========================================================================
    // copy / move / set / compare / find
    //=========================================================================

    // Regions must not overlap (same contract as memcpy).
    static inline void* copy(void* dst, const void* src, const size_t bytes) noexcept
    {
        char* d = as_bytes(dst);
        const char* s = as_cbytes(src);

        for (size_t i = 0; i != bytes; ++i)
        {
            d[i] = s[i];
        }

        return dst;
    }

    // Regions may overlap: copies forward when dst is below src, backward otherwise.
    static inline void* move(void* dst, const void* src, const size_t bytes) noexcept
    {
        char* d = as_bytes(dst);
        const char* s = as_cbytes(src);

        if (d == s || bytes == 0)
        {
            return dst;
        }

        if (reinterpret_cast<uintptr_t>(d) < reinterpret_cast<uintptr_t>(s))
        {
            for (size_t i = 0; i != bytes; ++i)
            {
                d[i] = s[i];
            }
        }
        else
        {
            for (size_t i = bytes; i != 0; --i)
            {
                d[i - 1] = s[i - 1];
            }
        }

        return dst;
    }

    // value is converted to unsigned char, as memset does
    static inline void* set(void* dst, const int value, const size_t bytes) noexcept
    {
        char* d = as_bytes(dst);
        const char v = static_cast<char>(static_cast<unsigned char>(value));

        for (size_t i = 0; i != bytes; ++i)
        {
            d[i] = v;
        }

        return dst;
    }

    // bytes are compared as unsigned char, as memcmp does
    static inline int compare(const void* a, const void* b, const size_t bytes) noexcept
    {
        const unsigned char* x = reinterpret_cast<const unsigned char*>(as_cbytes(a));
        const unsigned char* y = reinterpret_cast<const unsigned char*>(as_cbytes(b));

        for (size_t i = 0; i != bytes; ++i)
        {
            if (x[i] != y[i])
            {
                return (x[i] < y[i]) ? -1 : 1;
            }
        }

        return 0;
    }

    static inline const void* find(const void* src, const int value, const size_t bytes) noexcept
    {
        const unsigned char* s = reinterpret_cast<const unsigned char*>(as_cbytes(src));
        const unsigned char v = static_cast<unsigned char>(value);

        for (size_t i = 0; i != bytes; ++i)
        {
            if (s[i] == v)
            {
                return s + i;
            }
        }

        return nullptr;
    }
};

} // namespace detail
} // namespace mem
} // namespace vx
