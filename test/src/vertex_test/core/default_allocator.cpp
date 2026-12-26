#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include "vertex/core/memory/default_allocator.hpp"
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

struct wide_aligned
{
    long double a;
    double b;
};

struct alignas(mem::max_align) at_max
{
    char data[mem::max_align];
};

template <typename T>
using alloc = mem::default_allocator<T>;

bool is_aligned(const void* p, const size_t alignment)
{
    return reinterpret_cast<std::uintptr_t>(p) % alignment == 0;
}

// Allocates `count` elements, checks alignment, writes every byte, verifies, frees.
template <typename T>
bool roundtrip(const size_t count)
{
    T* const p = alloc<T>::allocate(count);
    if (!p)
    {
        return false;
    }

    bool ok = is_aligned(p, alignof(T));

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

    alloc<T>::deallocate(p, count);
    return ok;
}

//=========================================================================
// compile-time checks
//=========================================================================

// member types
VX_STATIC_CHECK((std::is_same<alloc<int>::value_type, int>::value));
VX_STATIC_CHECK((std::is_same<alloc<int>::pointer, int*>::value));
VX_STATIC_CHECK((std::is_same<alloc<int>::size_type, size_t>::value));
VX_STATIC_CHECK((std::is_same<alloc<int>::difference_type, ptrdiff_t>::value));
VX_STATIC_CHECK((std::is_same<alloc<const int>::pointer, const int*>::value));
VX_STATIC_CHECK(alloc<int>::is_always_equal::value);

// alignment constant
VX_STATIC_CHECK(alloc<char>::alignment == alignof(char));
VX_STATIC_CHECK(alloc<double>::alignment == alignof(double));
VX_STATIC_CHECK(alloc<wide_aligned>::alignment == alignof(wide_aligned));
VX_STATIC_CHECK(alloc<at_max>::alignment == mem::max_align);

// rebind
VX_STATIC_CHECK((std::is_same<alloc<int>::rebind<double>::other, alloc<double>>::value));
VX_STATIC_CHECK((std::is_same<alloc<int>::rebind<int>::other, alloc<int>>::value));

// max_size is a constant expression and matches max_array_size
VX_STATIC_CHECK(alloc<char>::max_size() == mem::max_array_size<char>());
VX_STATIC_CHECK(alloc<int>::max_size() == mem::max_array_size<int>());
VX_STATIC_CHECK(alloc<three_bytes>::max_size() == mem::max_array_size<three_bytes>());
VX_STATIC_CHECK(alloc<int>::max_size() == static_cast<size_t>(-1) / sizeof(int));
VX_STATIC_CHECK(noexcept(alloc<int>::max_size()));

// the allocator is an empty, trivially copyable, stateless type
VX_STATIC_CHECK(std::is_empty<alloc<int>>::value);
VX_STATIC_CHECK(std::is_trivially_default_constructible<alloc<int>>::value);
VX_STATIC_CHECK(std::is_trivially_copyable<alloc<int>>::value);
VX_STATIC_CHECK(std::is_nothrow_default_constructible<alloc<int>>::value);
VX_STATIC_CHECK(std::is_nothrow_copy_constructible<alloc<int>>::value);
VX_STATIC_CHECK(std::is_nothrow_copy_assignable<alloc<int>>::value);

// converting constructor between value types is implicit and nothrow
VX_STATIC_CHECK((std::is_convertible<alloc<char>, alloc<int>>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<alloc<int>, const alloc<char>&>::value));

// signatures
VX_STATIC_CHECK((std::is_same<decltype(alloc<int>::allocate(1)), int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(alloc<int>::deallocate(nullptr, 1)), void>::value));
VX_STATIC_CHECK(noexcept(alloc<int>::allocate(1)));
VX_STATIC_CHECK(noexcept(alloc<int>::deallocate(nullptr, 1)));

// equality: constexpr, noexcept, across value types
VX_STATIC_CHECK(alloc<int>() == alloc<int>());
VX_STATIC_CHECK(!(alloc<int>() != alloc<int>()));
VX_STATIC_CHECK(alloc<int>() == alloc<double>());
VX_STATIC_CHECK(!(alloc<int>() != alloc<double>()));
VX_STATIC_CHECK(noexcept(alloc<int>() == alloc<char>()));
VX_STATIC_CHECK(noexcept(alloc<int>() != alloc<char>()));

} // namespace

//=========================================================================
// allocate / deallocate
//=========================================================================

VX_TEST_CASE(default_allocator_allocate)
{
    VX_SECTION("single element, several types");
    {
        VX_CHECK(roundtrip<char>(1));
        VX_CHECK(roundtrip<short>(1));
        VX_CHECK(roundtrip<int>(1));
        VX_CHECK(roundtrip<double>(1));
        VX_CHECK(roundtrip<three_bytes>(1));
        VX_CHECK(roundtrip<wide_aligned>(1));
        VX_CHECK(roundtrip<at_max>(1));
    }

    VX_SECTION("many elements");
    {
        VX_CHECK(roundtrip<char>(1000));
        VX_CHECK(roundtrip<int>(1000));
        VX_CHECK(roundtrip<three_bytes>(333));
        VX_CHECK(roundtrip<wide_aligned>(64));
        VX_CHECK(roundtrip<at_max>(17));
        VX_CHECK(roundtrip<int>(100000));
    }

    VX_SECTION("size is count * sizeof(T), including non-power-of-two sizes");
    {
        constexpr size_t count = 50;
        three_bytes* const p = alloc<three_bytes>::allocate(count);
        VX_CHECK(p != nullptr);

        // the last byte of the last element must be writable
        unsigned char* const bytes = reinterpret_cast<unsigned char*>(p);
        bytes[count * sizeof(three_bytes) - 1] = 0x5A;
        VX_CHECK(bytes[count * sizeof(three_bytes) - 1] == 0x5A);

        alloc<three_bytes>::deallocate(p, count);
    }

    VX_SECTION("distinct live allocations do not overlap");
    {
        constexpr size_t count = 64;
        int* const a = alloc<int>::allocate(count);
        int* const b = alloc<int>::allocate(count);
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(a != b);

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

        alloc<int>::deallocate(a, count);
        alloc<int>::deallocate(b, count);
    }

    VX_SECTION("repeated allocate/deallocate cycles");
    {
        for (int i = 0; i < 100; ++i)
        {
            VX_CHECK(roundtrip<double>(static_cast<size_t>(i) + 1));
        }
    }

    VX_SECTION("callable through an instance and through a rebound allocator");
    {
        const alloc<int> a;
        int* const p = a.allocate(4);
        VX_CHECK(p != nullptr);
        a.deallocate(p, 4);

        alloc<int>::rebind<double>::other r;
        double* const d = r.allocate(4);
        VX_CHECK(d != nullptr);
        VX_CHECK(is_aligned(d, alignof(double)));
        r.deallocate(d, 4);
    }

    VX_SECTION("allocation through a converted allocator");
    {
        const alloc<char> c;
        const alloc<int> i(c);
        int* const p = i.allocate(8);
        VX_CHECK(p != nullptr);
        i.deallocate(p, 8);
    }
}

//=========================================================================
// failure
//=========================================================================

VX_TEST_CASE(default_allocator_failure)
{
    VX_SECTION("count above max_size returns nullptr");
    {
        // sizeof > 1, so max_size() + 1 does not wrap
        VX_CHECK(alloc<int>::max_size() + 1 > alloc<int>::max_size());
        VX_CHECK(alloc<int>::allocate(alloc<int>::max_size() + 1) == nullptr);
        VX_CHECK(alloc<double>::allocate(alloc<double>::max_size() + 1) == nullptr);
        VX_CHECK(alloc<three_bytes>::allocate(alloc<three_bytes>::max_size() + 1) == nullptr);
    }

    VX_SECTION("a count whose byte size would overflow size_t returns nullptr");
    {
        // count * sizeof(T) would wrap to a small number if it were not rejected
        const size_t wraps = (static_cast<size_t>(-1) / sizeof(int)) + 2;
        VX_CHECK(alloc<int>::allocate(wraps) == nullptr);
    }

    VX_SECTION("largest possible count");
    {
        VX_CHECK(alloc<int>::allocate(static_cast<size_t>(-1)) == nullptr);
    }
}

//=========================================================================
// equality
//=========================================================================

VX_TEST_CASE(default_allocator_equality)
{
    VX_SECTION("all allocators compare equal");
    {
        const alloc<int> a;
        const alloc<int> b;
        const alloc<double> c;
        const alloc<three_bytes> d;

        VX_CHECK(a == b);
        VX_CHECK(!(a != b));
        VX_CHECK(a == c);
        VX_CHECK(c == a);
        VX_CHECK(!(a != c));
        VX_CHECK(c == d);
    }

    VX_SECTION("memory from one allocator can be freed by an equal one");
    {
        alloc<int> a;
        alloc<int> b;
        VX_CHECK(a == b);

        int* const p = a.allocate(16);
        VX_CHECK(p != nullptr);
        b.deallocate(p, 16);
    }

    VX_SECTION("memory from a rebound allocator can be freed by the original type's equal");
    {
        alloc<char> bytes;
        alloc<int> ints(bytes);
        VX_CHECK(bytes == ints);

        int* const p = ints.allocate(4);
        VX_CHECK(p != nullptr);
        alloc<int>(bytes).deallocate(p, 4);
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
