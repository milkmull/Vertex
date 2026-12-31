#pragma once

#include <cstdlib>
#include <initializer_list>
#include <new>

#include "vertex_test/test.hpp"

namespace vx {
namespace test {

// Counts live objects and notices use of a destroyed or never constructed one.
struct tracked
{
    static inline int live = 0;
    static inline int bad = 0;
    static constexpr int alive_tag = 0x5afe;

    int value = 0;
    int tag = alive_tag;

    tracked() noexcept
    {
        ++live;
    }
    tracked(int v) noexcept
        : value(v)
    {
        ++live;
    }
    tracked(const tracked& o) noexcept
        : value(o.value)
    {
        o.check();
        ++live;
    }
    tracked(tracked&& o) noexcept
        : value(o.value)
    {
        o.check();
        o.value = -1;
        ++live;
    }

    tracked& operator=(const tracked& o) noexcept
    {
        check();
        o.check();
        value = o.value;
        return *this;
    }

    tracked& operator=(tracked&& o) noexcept
    {
        check();
        o.check();
        value = o.value;
        if (this != &o)
        {
            o.value = -1;
        }
        return *this;
    }

    ~tracked()
    {
        check();
        tag = 0;
        --live;
    }

    void check() const noexcept
    {
        bad += (tag != alive_tag);
    }

    bool operator==(const tracked& o) const noexcept
    {
        return value == o.value;
    }
    bool operator<(const tracked& o) const noexcept
    {
        return value < o.value;
    }
};

// nodes currently allocated, and allocations still allowed (negative means no limit)
inline int g_live_nodes = 0;
inline int g_allocations_left = -1;

template <typename T>
struct test_allocator
{
    using value_type = T;

    template <typename U>
    struct rebind
    {
        using other = test_allocator<U>;
    };

    test_allocator() noexcept = default;

    template <typename U>
    test_allocator(const test_allocator<U>&) noexcept
    {}

    T* allocate(size_t n)
    {
        if (g_allocations_left == 0)
        {
            return nullptr;
        }
        if (g_allocations_left > 0)
        {
            --g_allocations_left;
        }
        ++g_live_nodes;
        return static_cast<T*>(std::malloc(n * sizeof(T)));
    }

    void deallocate(T* p, size_t) noexcept
    {
        --g_live_nodes;
        std::free(p);
    }

    bool operator==(const test_allocator&) const noexcept
    {
        return true;
    }
    bool operator!=(const test_allocator&) const noexcept
    {
        return false;
    }
};

// a key to order by and an id to tell equal keys apart
struct item
{
    int key;
    int id;
};

inline bool key_less(const item& a, const item& b)
{
    return a.key < b.key;
}

template <typename List>
bool has_items(const List& list, std::initializer_list<int> ids)
{
    auto it = list.begin();
    for (const int id : ids)
    {
        if (it == list.end() || it->id != id)
        {
            return false;
        }
        ++it;
    }
    return it == list.end();
}

} // namespace test
} // namespace vx
