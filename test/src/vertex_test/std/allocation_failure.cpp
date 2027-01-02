// Runs code that has to cope with running out of memory, using a heap that fails on
// purpose. The hooks must be defined before any vertex header.

#include <cstddef>
#include <cstdlib>

namespace {

struct test_heap
{
    std::size_t max_bytes = static_cast<std::size_t>(-1); // larger requests fail
    int live = 0;
    int failed = 0;

    void* allocate(std::size_t bytes)
    {
        if (bytes > max_bytes)
        {
            ++failed;
            return nullptr;
        }
        void* p = std::malloc(bytes);
        live += (p != nullptr);
        return p;
    }

    void deallocate(void* p)
    {
        live -= (p != nullptr);
        std::free(p);
    }
};

inline test_heap& failing_heap()
{
    static test_heap h;
    return h;
}

} // namespace

#define VX_MEM_ALLOCATE(bytes) failing_heap().allocate(bytes)
#define VX_MEM_DEALLOCATE(ptr) failing_heap().deallocate(ptr)

#include "vertex_test/test.hpp"

#include "vertex/std/algorithm/merge.hpp"
#include "vertex/std/algorithm/partition.hpp"
#include "vertex/std/algorithm/sort.hpp"
#include "vertex/std/memory/aligned_allocator.hpp"
#include "vertex/std/memory/object_lifetime.hpp"
#include "vertex/std/string/string_view.hpp"
#include "vertex/std/string/temporary_string.hpp"

#include <cstdint>
#include <vector>

using namespace vx;

namespace {

// limits the heap for one scope, and checks that nothing leaked
struct heap_limit
{
    int live = failing_heap().live;

    explicit heap_limit(std::size_t max_bytes)
    {
        failing_heap().max_bytes = max_bytes;
        failing_heap().failed = 0;
    }

    ~heap_limit()
    {
        failing_heap().max_bytes = static_cast<std::size_t>(-1);
        VX_CHECK(failing_heap().live == live);
    }
};

constexpr std::size_t no_limit = static_cast<std::size_t>(-1);

// Padding controls how many objects fit in the stack part of the temporary buffer.
template <std::size_t Padding>
struct item
{
    int key;
    int index; // original position, to check stability
    unsigned char padding[Padding];
};

struct key_less
{
    template <typename T>
    bool operator()(const T& a, const T& b) const
    { return a.key < b.key; }
};

struct key_is_even
{
    template <typename T>
    bool operator()(const T& a) const
    { return a.key % 2 == 0; }
};

template <typename T>
std::vector<T> make_items(int n)
{
    std::vector<T> v(static_cast<std::size_t>(n));
    std::uint32_t x = 12345;
    for (int i = 0; i < n; ++i)
    {
        x = x * 1664525u + 1013904223u;
        v[static_cast<std::size_t>(i)].key = static_cast<int>((x >> 16) % 50);
        v[static_cast<std::size_t>(i)].index = i;
    }
    return v;
}

// sorted by key, and by original position where the keys are equal
template <typename T>
bool is_stable_sorted(const T* p, std::size_t n)
{
    for (std::size_t i = 1; i < n; ++i)
    {
        if (p[i].key < p[i - 1].key || (p[i].key == p[i - 1].key && p[i].index < p[i - 1].index))
        {
            return false;
        }
    }
    return true;
}

template <typename T>
void check_stable_algorithms(std::size_t max_bytes, bool expect_failure)
{
    constexpr int n = 5000;
    const std::size_t count = n;

    {
        auto v = make_items<T>(n);
        {
            heap_limit limit(max_bytes);
            range::stable_sort(v.data(), v.data() + count, key_less{});
            VX_CHECK((failing_heap().failed != 0) == expect_failure);
        }
        VX_CHECK(is_stable_sorted(v.data(), count));
    }

    {
        auto v = make_items<T>(n);
        const std::size_t half = count / 2;
        range::stable_sort(v.data(), v.data() + half, key_less{});
        range::stable_sort(v.data() + half, v.data() + count, key_less{});
        {
            heap_limit limit(max_bytes);
            range::inplace_merge(v.data(), v.data() + half, v.data() + count, key_less{});
            VX_CHECK((failing_heap().failed != 0) == expect_failure);
        }
        VX_CHECK(is_stable_sorted(v.data(), count));
    }

    {
        auto v = make_items<T>(n);
        T* mid;
        {
            heap_limit limit(max_bytes);
            mid = range::stable_partition(v.data(), v.data() + count, key_is_even{});
            VX_CHECK((failing_heap().failed != 0) == expect_failure);
        }

        bool ok = true;
        for (const T* p = v.data(); p != v.data() + count; ++p)
        {
            ok = (key_is_even{}(*p) == (p < mid)) && ok;
            if (p != v.data() && p != mid)
            {
                ok = ((p - 1)->index < p->index) && ok;
            }
        }
        VX_CHECK(ok);
    }
}

struct alignas(64) over_aligned
{
    int x;
};

} // namespace

VX_TEST_CASE(aligned_allocation_failure)
{
    heap_limit limit(0);

    VX_CHECK(os::heap::allocate(16) == nullptr);
    VX_CHECK(os::heap::allocate_aligned(16, 64) == nullptr);
    VX_CHECK(os::heap::allocate_aligned<64>(16) == nullptr);
    VX_CHECK((mem::aligned_allocator<int, 64>::allocate(4) == nullptr));
    VX_CHECK(mem::construct<over_aligned>() == nullptr);
    VX_CHECK(failing_heap().failed == 5);

    // freeing nothing is fine
    os::heap::deallocate_aligned(nullptr, 16, 64);
}

VX_TEST_CASE(aligned_allocation_overflow)
{
    heap_limit limit(no_limit);

    // The header and padding do not fit in a size_t. Must fail before reaching the heap.
    volatile std::size_t huge = static_cast<std::size_t>(-1);
    VX_CHECK(os::heap::allocate_aligned(huge, 64) == nullptr);
    VX_CHECK(os::heap::allocate_aligned(huge - 8, 64) == nullptr);
    VX_CHECK(failing_heap().live == limit.live);
}

VX_TEST_CASE(stable_algorithms_out_of_memory)
{
    VX_SECTION("enough memory");
    check_stable_algorithms<item<4>>(no_limit, false);

    VX_SECTION("smaller buffer than requested");
    check_stable_algorithms<item<4>>(10000, true);

    VX_SECTION("stack buffer only");
    check_stable_algorithms<item<4>>(0, true);

    VX_SECTION("one object fits on the stack");
    check_stable_algorithms<item<3000>>(0, true);

    VX_SECTION("no buffer at all");
    check_stable_algorithms<item<5000>>(0, true);
}

static void check_temporary(const char* text, size_t size, err::code expected)
{
    const str::temporary_cstring<char, string_view> copy(string_view(text, size));
    VX_SOFT_CHECK(copy.get_error() == expected && (copy.c_str() != nullptr) == (expected == err::none));
    // a view only needs memory to convert
    const str::temporary_view<char, string_view> view(string_view(text, size));
    VX_SOFT_CHECK(view && view.data() == text && view.size() == size);
    const str::temporary_cstring<char16_t, string_view> converted(string_view(text, size));
    VX_SOFT_CHECK(converted.get_error() == expected && (converted.c_str() != nullptr) == (expected == err::none));
}

VX_TEST_CASE(test_temporary_string)
{
    const std::vector<char> text(1000, 'x');
    {
        heap_limit limit(0);
        check_temporary(text.data(), 263, err::none); // on the stack
        VX_CHECK(failing_heap().failed == 0);
        check_temporary(text.data(), 264, err::out_of_memory);
        VX_CHECK(failing_heap().failed == 2);
    }
    {
        heap_limit limit(10000);
        check_temporary(text.data(), 1000, err::none); // the limit checks for leaks
    }
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
