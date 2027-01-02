#include <cstddef>
#include <cstdint>

#include "vertex/base/memory.hpp"
#include "vertex/os/heap.hpp"
#include "vertex_test/test.hpp"

// Allocation. The functions that work on raw bytes are tested in base/memory.cpp, and running
// out of memory in allocation_failure.cpp.

namespace {

using namespace vx;

//=========================================================================
// compile-time checks
//=========================================================================

VX_STATIC_CHECK(noexcept(os::heap::allocate(1)));
VX_STATIC_CHECK(noexcept(os::heap::deallocate(nullptr, 0)));
VX_STATIC_CHECK(noexcept(os::heap::deallocate_raw(nullptr)));
VX_STATIC_CHECK(noexcept(os::heap::allocate_aligned(1, 16)));
VX_STATIC_CHECK(noexcept(os::heap::allocate_aligned<16>(1)));
VX_STATIC_CHECK(noexcept(os::heap::deallocate_aligned(nullptr, 0, 16)));
VX_STATIC_CHECK(noexcept(os::heap::deallocate_aligned<16>(nullptr, 0)));

//=========================================================================
// helpers
//=========================================================================

bool all_equal(const unsigned char* p, const size_t n, const unsigned char v)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (p[i] != v)
        {
            return false;
        }
    }
    return true;
}

// Allocates, checks alignment, writes the whole block, verifies it, frees.
bool check_aligned_roundtrip(const size_t alignment, const size_t bytes)
{
    void* const p = os::heap::allocate_aligned(bytes, alignment);
    if (!p)
    {
        return false;
    }

    bool ok = reinterpret_cast<std::uintptr_t>(p) % alignment == 0;

    if (bytes > 0)
    {
        unsigned char* const b = static_cast<unsigned char*>(p);
        mem::set(b, 0xA5, bytes);
        ok = ok && all_equal(b, bytes, 0xA5);
    }

    os::heap::deallocate_aligned(p, bytes, alignment);
    return ok;
}

} // namespace

//=========================================================================
// allocate / deallocate
//=========================================================================

VX_TEST_CASE(mem_allocate)
{
    VX_SECTION("allocate and deallocate");
    {
        constexpr size_t n = 256;
        unsigned char* const p = static_cast<unsigned char*>(os::heap::allocate(n));
        VX_CHECK(p != nullptr);

        mem::set(p, 0x3C, n);
        VX_CHECK(all_equal(p, n, 0x3C));

        os::heap::deallocate(p, n);
    }

    VX_SECTION("deallocate_raw");
    {
        void* const p = os::heap::allocate(64);
        VX_CHECK(p != nullptr);
        os::heap::deallocate_raw(p);
    }

    VX_SECTION("null is a no-op");
    {
        os::heap::deallocate(nullptr, 0);
        os::heap::deallocate_raw(nullptr);
    }

    VX_SECTION("distinct live allocations do not overlap");
    {
        constexpr size_t n = 128;
        unsigned char* const a = static_cast<unsigned char*>(os::heap::allocate(n));
        unsigned char* const b = static_cast<unsigned char*>(os::heap::allocate(n));
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(a != b);

        mem::set(a, 0x11, n);
        mem::set(b, 0x22, n);
        VX_SOFT_CHECK(all_equal(a, n, 0x11));
        VX_SOFT_CHECK(all_equal(b, n, 0x22));

        os::heap::deallocate(a, n);
        os::heap::deallocate(b, n);
    }
}

//=========================================================================
// aligned allocation
//=========================================================================

VX_TEST_CASE(mem_allocate_aligned)
{
    const size_t alignments[] = { 1, 2, 4, 8, 16, 32, 64, 128, 256, 1024, 4096 };
    const size_t sizes[] = { 0, 1, 7, 16, 100, 1000, 65536 };

    VX_SECTION("alignment and contents across sizes");
    for (const size_t a : alignments)
    {
        for (const size_t s : sizes)
        {
            const bool ok = check_aligned_roundtrip(a, s);
            if (!ok)
            {
                VX_MESSAGE("  failing case: alignment=%zu bytes=%zu", a, s);
            }
            VX_CHECK(ok);
        }
    }

    VX_SECTION("template overload");
    {
        constexpr size_t n = 100;
        unsigned char* const p = static_cast<unsigned char*>(os::heap::allocate_aligned<64>(n));
        VX_CHECK(p != nullptr);
        VX_CHECK(reinterpret_cast<std::uintptr_t>(p) % 64 == 0);

        mem::set(p, 0x7E, n);
        VX_CHECK(all_equal(p, n, 0x7E));

        os::heap::deallocate_aligned<64>(p, n);
    }

    VX_SECTION("max_align");
    {
        void* const p = os::heap::allocate_aligned(48, mem::max_align);
        VX_CHECK(p != nullptr);
        VX_CHECK(reinterpret_cast<std::uintptr_t>(p) % mem::max_align == 0);
        os::heap::deallocate_aligned(p, 48, mem::max_align);
    }

    VX_SECTION("live allocations do not overlap");
    {
        constexpr size_t n = 200;
        unsigned char* const a = static_cast<unsigned char*>(os::heap::allocate_aligned(n, 64));
        unsigned char* const b = static_cast<unsigned char*>(os::heap::allocate_aligned(n, 64));
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(a != b);

        mem::set(a, 0x01, n);
        mem::set(b, 0x02, n);
        VX_SOFT_CHECK(all_equal(a, n, 0x01));
        VX_SOFT_CHECK(all_equal(b, n, 0x02));

        os::heap::deallocate_aligned(a, n, 64);
        os::heap::deallocate_aligned(b, n, 64);
    }

    VX_SECTION("null deallocate is a no-op");
    {
        os::heap::deallocate_aligned(nullptr, 0, 16);
        os::heap::deallocate_aligned<16>(nullptr, 0);
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
