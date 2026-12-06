#pragma once

#include <cstddef>
#include <cstdlib>
#include <version> // defines __cpp_lib_char8_t; must precede the #if checks below

#include "vertex/config/warnings.hpp"

namespace vx {
namespace test {

//=============================================================================
// string literal helpers
//=============================================================================

template <typename char_t>
constexpr const char_t* get_string_literal(
    const char*,
    const wchar_t*,
#if defined(__cpp_lib_char8_t)
    const char8_t*,
#endif
    const char16_t*,
    const char32_t*);

template <>
constexpr const char* get_string_literal<char>(
    const char* c,
    const wchar_t*,
#if defined(__cpp_lib_char8_t)
    const char8_t*,
#endif
    const char16_t*,
    const char32_t*)
{
    return c;
}

template <>
constexpr const wchar_t* get_string_literal<wchar_t>(
    const char*,
    const wchar_t* w,
#if defined(__cpp_lib_char8_t)
    const char8_t*,
#endif
    const char16_t*,
    const char32_t*)
{
    return w;
}

#if defined(__cpp_lib_char8_t)

template <>
constexpr const char8_t* get_string_literal<char8_t>(
    const char*,
    const wchar_t*,
    const char8_t* c8,
    const char16_t*,
    const char32_t*)
{
    return c8;
}

#endif

template <>
constexpr const char16_t* get_string_literal<char16_t>(
    const char*,
    const wchar_t*,
#if defined(__cpp_lib_char8_t)
    const char8_t*,
#endif
    const char16_t* c16,
    const char32_t*)
{
    return c16;
}

template <>
constexpr const char32_t* get_string_literal<char32_t>(
    const char*,
    const wchar_t*,
#if defined(__cpp_lib_char8_t)
    const char8_t*,
#endif
    const char16_t*,
    const char32_t* c32)
{
    return c32;
}

#if defined(__cpp_lib_char8_t)
    #define VX_LIT(T, s) ::vx::test::get_string_literal<T>(s, L##s, u8##s, u##s, U##s)
#else
    #define VX_LIT(T, s) ::vx::test::get_string_literal<T>(s, L##s, u##s, U##s)
#endif

//=============================================================================
// custom allocator
//=============================================================================

struct allocator_stats
{
    std::size_t allocate_calls = 0;
    std::size_t deallocate_calls = 0;
    std::size_t reallocate_calls = 0;
    std::size_t live_allocations = 0; // allocate() calls not yet matched by deallocate()
};

template <typename T>
class tracking_allocator
{
public:

    using value_type = T;

    // default constructible (id -1 / no stats) so vector's default ctor works;
    // in tests you should almost always use the (id, stats) constructor instead.
    tracking_allocator() noexcept = default;

    tracking_allocator(int id, allocator_stats* stats) noexcept
        : m_id(id), m_stats(stats)
    {}

    template <typename U>
    tracking_allocator(const tracking_allocator<U>& other) noexcept
        : m_id(other.id()), m_stats(other.stats())
    {}

    tracking_allocator(const tracking_allocator&) noexcept = default;
    tracking_allocator(tracking_allocator&&) noexcept = default;
    tracking_allocator& operator=(const tracking_allocator&) noexcept = default;
    tracking_allocator& operator=(tracking_allocator&&) noexcept = default;

    int id() const noexcept
    {
        return m_id;
    }
    allocator_stats* stats() const noexcept
    {
        return m_stats;
    }

    T* allocate(std::size_t n)
    {
        T* p = static_cast<T*>(std::malloc(n * sizeof(T)));

        if (p && m_stats)
        {
            ++m_stats->allocate_calls;
            ++m_stats->live_allocations;
        }

        return p;
    }

    void deallocate(T* p, std::size_t /*n*/) noexcept
    {
        if (m_stats)
        {
            ++m_stats->deallocate_calls;
            --m_stats->live_allocations;
        }

        std::free(p);
    }

    // Only exercised on the try_reallocate path in vector::reallocate (large,
    // trivially-copyable/destructible buffers). realloc() preserves bytes,
    // which is required there since no move-construct/destroy happens on
    // that path.
    T* reallocate(T* p, std::size_t n)
    {
        if (m_stats)
        {
            ++m_stats->reallocate_calls;
        }

        return static_cast<T*>(std::realloc(p, n * sizeof(T)));
    }

    friend bool operator==(const tracking_allocator& a, const tracking_allocator& b) noexcept
    {
        return a.m_id == b.m_id;
    }

    friend bool operator!=(const tracking_allocator& a, const tracking_allocator& b) noexcept
    {
        return !(a == b);
    }

private:

    int m_id = -1;
    allocator_stats* m_stats = nullptr;
};

//=============================================================================
// specialized int types
//=============================================================================

class trivial_int
{
public:

    int val;

    operator int() const
    {
        return val;
    }

    bool operator==(const trivial_int& x) const
    {
        return val == x.val;
    }

    bool operator!=(const trivial_int& x) const
    {
        return val != x.val;
    }

    bool operator<(const trivial_int& x) const
    {
        return val < x.val;
    }
};

class copyable_int
{
public:

    int val;

    copyable_int(int v = 0)
        : val(v)
    {}

    copyable_int(const copyable_int& x)
        : val(x.val)
    {}

    copyable_int& operator=(const copyable_int& x)
    {
        val = x.val;
        return *this;
    }

    copyable_int(copyable_int&& x) noexcept
        : val(x.val)
    {
        x.val = -1;
    }

    copyable_int& operator=(copyable_int&& x) noexcept
    {
        val = x.val;
        x.val = -1;
        return *this;
    }

    operator int() const
    {
        return val;
    }

    bool operator==(const copyable_int& x) const
    {
        return val == x.val;
    }

    bool operator!=(const copyable_int& x) const
    {
        return val != x.val;
    }

    bool operator<(const copyable_int& x) const
    {
        return val < x.val;
    }
};

class movable_int
{
public:

    int val;

    movable_int(int v = 0)
        : val(v)
    {}

    movable_int(int v1, int v2)
        : val(v2 + (v1 << 4))
    {}

    movable_int(int v1, int v2, int v3)
        : val(v3 + (v2 << 4) + (v1 << 8))
    {}

    movable_int(int v1, int v2, int v3, int v4)
        : val(v4 + (v3 << 4) + (v2 << 8) + (v1 << 12))
    {}

    movable_int(int v1, int v2, int v3, int v4, int v5)
        : val(v5 + (v4 << 4) + (v3 << 8) + (v2 << 12) + (v1 << 16))
    {}

    movable_int(movable_int&& right) noexcept
        : val(right.val)
    {
        right.val = -1;
    }

    movable_int& operator=(movable_int&& right) noexcept
    {
        if (this != &right)
        {
            val = right.val;
            right.val = -1;
        }
        return *this;
    }

    movable_int(const movable_int&) = delete;
    movable_int& operator=(const movable_int&) = delete;

    operator int() const
    {
        return val;
    }

    bool operator==(const movable_int& x) const
    {
        return val == x.val;
    }

    bool operator!=(const movable_int& x) const
    {
        return val != x.val;
    }

    bool operator<(const movable_int& x) const
    {
        return val < x.val;
    }
};

//=============================================================================
// over-aligned type
//=============================================================================

VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4324) // padding added from explicit alignment

// not trivially default constructible (NSDMI), so zero-arg construction is value-initialized
struct alignas(64) over_aligned
{
    int x = 3;
};

VX_WARNING_POP()

} // namespace test
} // namespace vx
