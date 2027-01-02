#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include "vertex/core/memory/aligned_allocator.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

struct three_bytes
{
    char data[3];
};

VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4324) // padding added from explicit alignment

struct alignas(32) over32
{
    char data[40];
};

VX_WARNING_POP()

template <typename T, size_t A = alignof(T)>
using alloc = mem::aligned_allocator<T, A>;

constexpr size_t k_over = mem::max_align * 4; // always above max_align

bool is_aligned(const void* p, const size_t alignment)
{
    return reinterpret_cast<std::uintptr_t>(p) % alignment == 0;
}

// Allocates, checks alignment, writes every byte, verifies, frees.
template <typename T, size_t A>
bool roundtrip(const size_t count)
{
    T* const p = alloc<T, A>::allocate(count);
    if (!p)
    {
        return false;
    }

    bool ok = is_aligned(p, A);

    unsigned char* const bytes = reinterpret_cast<unsigned char*>(p);
    const size_t n = count * sizeof(T);
    for (size_t i = 0; i < n; ++i)
    {
        bytes[i] = static_cast<unsigned char>(i * 31 + 7);
    }
    for (size_t i = 0; i < n; ++i)
    {
        ok = ok && bytes[i] == static_cast<unsigned char>(i * 31 + 7);
    }

    alloc<T, A>::deallocate(p, count);
    return ok;
}

// detection: can two allocators be compared / converted?
template <typename A, typename B, typename = void>
struct can_compare : std::false_type
{};
template <typename A, typename B>
struct can_compare<A, B, decltype(void(std::declval<const A&>() == std::declval<const B&>()))> : std::true_type
{};

//=========================================================================
// compile-time checks
//=========================================================================

// member types
VX_STATIC_CHECK((std::is_same<alloc<int>::value_type, int>::value));
VX_STATIC_CHECK((std::is_same<alloc<int>::pointer, int*>::value));
VX_STATIC_CHECK((std::is_same<alloc<int>::size_type, size_t>::value));
VX_STATIC_CHECK((std::is_same<alloc<int>::difference_type, ptrdiff_t>::value));
VX_STATIC_CHECK(alloc<int>::is_always_equal::value);

// alignment constant: defaults to alignof(T), explicit value is kept
VX_STATIC_CHECK(alloc<int>::alignment == alignof(int));
VX_STATIC_CHECK(alloc<over32>::alignment == 32);
VX_STATIC_CHECK((alloc<char, 64>::alignment == 64));
VX_STATIC_CHECK((alloc<int, 4096>::alignment == 4096));
VX_STATIC_CHECK((std::is_same<alloc<int>, mem::aligned_allocator<int, alignof(int)>>::value));

// rebind keeps the alignment
VX_STATIC_CHECK((std::is_same<alloc<int, 64>::rebind<char>::other, alloc<char, 64>>::value));
VX_STATIC_CHECK((std::is_same<alloc<int, 64>::rebind<double>::other, alloc<double, 64>>::value));

// max_size
VX_STATIC_CHECK((alloc<int, 64>::max_size() == mem::max_array_size<int>()));
VX_STATIC_CHECK((alloc<three_bytes, 64>::max_size() == mem::max_array_size<three_bytes>()));
VX_STATIC_CHECK(noexcept(alloc<int, 64>::max_size()));

// stateless
VX_STATIC_CHECK((std::is_empty<alloc<int, 64>>::value));
VX_STATIC_CHECK((std::is_trivially_copyable<alloc<int, 64>>::value));
VX_STATIC_CHECK((std::is_nothrow_default_constructible<alloc<int, 64>>::value));
VX_STATIC_CHECK((std::is_nothrow_copy_constructible<alloc<int, 64>>::value));

// converting constructor: same alignment only
VX_STATIC_CHECK((std::is_convertible<alloc<char, 64>, alloc<int, 64>>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<alloc<int, 64>, const alloc<char, 64>&>::value));
VX_STATIC_CHECK((!std::is_constructible<alloc<int, 64>, const alloc<int, 128>&>::value));
VX_STATIC_CHECK((!std::is_constructible<alloc<int, 64>, const mem::default_allocator<int>&>::value));

// signatures
VX_STATIC_CHECK((std::is_same<decltype(alloc<int, 64>::allocate(1)), int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(alloc<int, 64>::deallocate(nullptr, 1)), void>::value));
VX_STATIC_CHECK(noexcept(alloc<int, 64>::allocate(1)));
VX_STATIC_CHECK(noexcept(alloc<int, 64>::deallocate(nullptr, 1)));

// equality: constexpr, noexcept, across value types with the same alignment
VX_STATIC_CHECK((alloc<int, 64>() == alloc<int, 64>()));
VX_STATIC_CHECK((!(alloc<int, 64>() != alloc<int, 64>())));
VX_STATIC_CHECK((alloc<int, 64>() == alloc<char, 64>()));
VX_STATIC_CHECK((!(alloc<int, 64>() != alloc<char, 64>())));
VX_STATIC_CHECK(noexcept(alloc<int, 64>() == alloc<char, 64>()));
VX_STATIC_CHECK(noexcept(alloc<int, 64>() != alloc<char, 64>()));

// different alignments are different allocators: not comparable
VX_STATIC_CHECK((can_compare<alloc<int, 64>, alloc<int, 64>>::value));
VX_STATIC_CHECK((!can_compare<alloc<int, 64>, alloc<int, 128>>::value));
VX_STATIC_CHECK((!can_compare<alloc<int, 64>, mem::default_allocator<int>>::value));

// selection: default_allocator up to max_align, aligned_allocator above it
VX_STATIC_CHECK((std::is_same<mem::allocator_with_alignment<int, alignof(int)>, mem::default_allocator<int>>::value));
VX_STATIC_CHECK((std::is_same<mem::allocator_with_alignment<int, mem::max_align>, mem::default_allocator<int>>::value));
VX_STATIC_CHECK((std::is_same<mem::allocator_with_alignment<char, 1>, mem::default_allocator<char>>::value));
VX_STATIC_CHECK(
    (std::is_same<mem::allocator_with_alignment<int, k_over>, mem::aligned_allocator<int, k_over>>::value));
VX_STATIC_CHECK(
    (std::is_same<mem::allocator_with_alignment<over32, 256>, mem::aligned_allocator<over32, 256>>::value));

// byte_allocator
VX_STATIC_CHECK((std::is_same<mem::byte_allocator<>, mem::default_allocator<unsigned char>>::value));
VX_STATIC_CHECK((std::is_same<mem::byte_allocator<1>, mem::default_allocator<unsigned char>>::value));
VX_STATIC_CHECK((std::is_same<mem::byte_allocator<mem::max_align>, mem::default_allocator<unsigned char>>::value));
VX_STATIC_CHECK(
    (std::is_same<mem::byte_allocator<k_over>, mem::aligned_allocator<unsigned char, k_over>>::value));

} // namespace

//=========================================================================
// allocate / deallocate
//=========================================================================

VX_TEST_CASE(aligned_allocator_allocate)
{
    VX_SECTION("every alignment, single element");
    {
        VX_CHECK((roundtrip<char, 1>(1)));
        VX_CHECK((roundtrip<char, 2>(1)));
        VX_CHECK((roundtrip<char, 8>(1)));
        VX_CHECK((roundtrip<char, 16>(1)));
        VX_CHECK((roundtrip<char, 32>(1)));
        VX_CHECK((roundtrip<char, 64>(1)));
        VX_CHECK((roundtrip<char, 128>(1)));
        VX_CHECK((roundtrip<char, 256>(1)));
        VX_CHECK((roundtrip<char, 1024>(1)));
        VX_CHECK((roundtrip<char, 4096>(1)));
    }

    VX_SECTION("alignment above and below max_align");
    {
        VX_CHECK((roundtrip<int, mem::max_align>(10)));
        VX_CHECK((roundtrip<int, k_over>(10)));
        VX_CHECK((roundtrip<int, k_over * 4>(10)));
    }

    VX_SECTION("many elements");
    {
        VX_CHECK((roundtrip<int, 64>(1000)));
        VX_CHECK((roundtrip<char, 256>(1000)));
        VX_CHECK((roundtrip<three_bytes, 64>(333)));
        VX_CHECK((roundtrip<int, 4096>(100000)));
    }

    VX_SECTION("type with its own alignment as the default");
    {
        VX_CHECK((roundtrip<over32, 32>(1)));
        VX_CHECK((roundtrip<over32, 32>(25)));
        VX_CHECK((roundtrip<over32, 128>(25))); // stricter than alignof(T)
    }

    VX_SECTION("size is count * sizeof(T), including non-power-of-two sizes");
    {
        constexpr size_t count = 50;
        three_bytes* const p = alloc<three_bytes, 64>::allocate(count);
        VX_CHECK(p != nullptr);

        unsigned char* const bytes = reinterpret_cast<unsigned char*>(p);
        bytes[count * sizeof(three_bytes) - 1] = 0x5A;
        VX_CHECK(bytes[count * sizeof(three_bytes) - 1] == 0x5A);

        alloc<three_bytes, 64>::deallocate(p, count);
    }

    VX_SECTION("distinct live allocations do not overlap");
    {
        constexpr size_t count = 64;
        int* const a = alloc<int, 64>::allocate(count);
        int* const b = alloc<int, 64>::allocate(count);
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(a != b);
        VX_CHECK(is_aligned(a, 64));
        VX_CHECK(is_aligned(b, 64));

        for (size_t i = 0; i < count; ++i)
        {
            a[i] = 1;
            b[i] = 2;
        }
        bool ok = true;
        for (size_t i = 0; i < count; ++i)
        {
            ok = ok && a[i] == 1 && b[i] == 2;
        }
        VX_CHECK(ok);

        alloc<int, 64>::deallocate(a, count);
        alloc<int, 64>::deallocate(b, count);
    }

    VX_SECTION("many live allocations stay aligned");
    {
        constexpr int n = 32;
        int* ptrs[n] = {};

        for (int i = 0; i < n; ++i)
        {
            ptrs[i] = alloc<int, 256>::allocate(static_cast<size_t>(i) + 1);
            VX_CHECK(ptrs[i] != nullptr);
            VX_CHECK(is_aligned(ptrs[i], 256));
        }
        for (int i = 0; i < n; ++i)
        {
            alloc<int, 256>::deallocate(ptrs[i], static_cast<size_t>(i) + 1);
        }
    }

    VX_SECTION("repeated allocate/deallocate cycles");
    {
        for (int i = 0; i < 100; ++i)
        {
            VX_CHECK((roundtrip<double, 64>(static_cast<size_t>(i) + 1)));
        }
    }

    VX_SECTION("callable through an instance, a rebound and a converted allocator");
    {
        const alloc<int, 64> a;
        int* const p = a.allocate(4);
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, 64));
        a.deallocate(p, 4);

        alloc<int, 64>::rebind<double>::other r;
        double* const d = r.allocate(4);
        VX_CHECK(d != nullptr);
        VX_CHECK(is_aligned(d, 64));
        r.deallocate(d, 4);

        const alloc<char, 64> c;
        const alloc<int, 64> converted(c);
        int* const q = converted.allocate(8);
        VX_CHECK(q != nullptr);
        VX_CHECK(is_aligned(q, 64));
        converted.deallocate(q, 8);
    }
}

//=========================================================================
// failure
//=========================================================================

VX_TEST_CASE(aligned_allocator_failure)
{
    // Only counts above max_size() are tested: those return nullptr before
    // reaching allocate_aligned. Running out of memory is in allocation_failure.cpp.

    VX_SECTION("count above max_size returns nullptr");
    {
        VX_CHECK((alloc<int, 64>::allocate(alloc<int, 64>::max_size() + 1) == nullptr));
        VX_CHECK((alloc<double, 64>::allocate(alloc<double, 64>::max_size() + 1) == nullptr));
        VX_CHECK((alloc<three_bytes, 64>::allocate(alloc<three_bytes, 64>::max_size() + 1) == nullptr));
    }

    VX_SECTION("a count whose byte size would overflow size_t returns nullptr");
    {
        const size_t wraps = (static_cast<size_t>(-1) / sizeof(int)) + 2;
        VX_CHECK((alloc<int, 64>::allocate(wraps) == nullptr));
        VX_CHECK((alloc<int, 4096>::allocate(static_cast<size_t>(-1)) == nullptr));
    }
}

//=========================================================================
// equality
//=========================================================================

VX_TEST_CASE(aligned_allocator_equality)
{
    VX_SECTION("same alignment compares equal across value types");
    {
        const alloc<int, 64> a;
        const alloc<int, 64> b;
        const alloc<double, 64> c;
        const alloc<three_bytes, 64> d;

        VX_CHECK(a == b);
        VX_CHECK(!(a != b));
        VX_CHECK(a == c);
        VX_CHECK(c == a);
        VX_CHECK(!(a != c));
        VX_CHECK(c == d);
    }

    VX_SECTION("memory from one allocator can be freed by an equal one");
    {
        alloc<int, 64> a;
        alloc<int, 64> b;
        VX_CHECK(a == b);

        int* const p = a.allocate(16);
        VX_CHECK(p != nullptr);
        b.deallocate(p, 16);
    }

    VX_SECTION("memory from a converted allocator can be freed by the original");
    {
        alloc<char, 64> bytes;
        alloc<int, 64> ints(bytes);
        VX_CHECK(bytes == ints);

        int* const p = ints.allocate(4);
        VX_CHECK(p != nullptr);
        alloc<int, 64>(bytes).deallocate(p, 4);
    }
}

//=========================================================================
// selection
//=========================================================================

VX_TEST_CASE(allocator_with_alignment)
{
    VX_SECTION("below the threshold: default_allocator, aligned for T");
    {
        mem::allocator_with_alignment<int, alignof(int)> a;
        int* const p = a.allocate(8);
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, alignof(int)));
        a.deallocate(p, 8);
    }

    VX_SECTION("at max_align: default_allocator, aligned to max_align");
    {
        mem::allocator_with_alignment<char, mem::max_align> a;
        char* const p = a.allocate(24);
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, mem::max_align));
        a.deallocate(p, 24);
    }

    VX_SECTION("above max_align: aligned_allocator, aligned as requested");
    {
        mem::allocator_with_alignment<char, k_over> a;
        char* const p = a.allocate(24);
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, k_over));
        a.deallocate(p, 24);
    }

    VX_SECTION("byte_allocator");
    {
        mem::byte_allocator<> plain;
        unsigned char* const a = plain.allocate(10);
        VX_CHECK(a != nullptr);
        plain.deallocate(a, 10);

        mem::byte_allocator<k_over * 2> strict;
        unsigned char* const b = strict.allocate(10);
        VX_CHECK(b != nullptr);
        VX_CHECK(is_aligned(b, k_over * 2));
        strict.deallocate(b, 10);
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
