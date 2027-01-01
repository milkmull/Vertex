#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "vertex/core/memory.hpp"
#include "vertex/core/memory/reorder.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// compile-time checks
//=========================================================================

constexpr int k_array[7] = {};

VX_STATIC_CHECK(mem::max_align % alignof(max_align_t) == 0);
VX_STATIC_CHECK(mem::is_valid_alignment(mem::max_align));

VX_STATIC_CHECK(mem::is_valid_alignment(1));
VX_STATIC_CHECK(mem::is_valid_alignment(2));
VX_STATIC_CHECK(mem::is_valid_alignment(64));
VX_STATIC_CHECK(mem::is_valid_alignment(4096u));
VX_STATIC_CHECK(mem::is_valid_alignment(static_cast<size_t>(1) << 20));
VX_STATIC_CHECK(!mem::is_valid_alignment(0));
VX_STATIC_CHECK(!mem::is_valid_alignment(3));
VX_STATIC_CHECK(!mem::is_valid_alignment(6));
VX_STATIC_CHECK(!mem::is_valid_alignment(100));
VX_STATIC_CHECK(!mem::is_valid_alignment(-4)); // signed negatives are rejected

VX_STATIC_CHECK(mem::array_size(k_array) == 7);
VX_STATIC_CHECK(mem::literal_size("hello") == 5);
VX_STATIC_CHECK(mem::literal_size("") == 0);

VX_STATIC_CHECK(mem::max_array_size<char>() == static_cast<size_t>(-1));
VX_STATIC_CHECK(mem::max_array_size<int>() == static_cast<size_t>(-1) / sizeof(int));
VX_STATIC_CHECK(mem::max_array_size<std::uint64_t>() == static_cast<size_t>(-1) / 8);

VX_STATIC_CHECK(noexcept(mem::allocate(1)));
VX_STATIC_CHECK(noexcept(mem::deallocate(nullptr, 0)));
VX_STATIC_CHECK(noexcept(mem::deallocate_raw(nullptr)));
VX_STATIC_CHECK(noexcept(mem::allocate_aligned(1, 16)));
VX_STATIC_CHECK(noexcept(mem::allocate_aligned<16>(1)));
VX_STATIC_CHECK(noexcept(mem::deallocate_aligned(nullptr, 0, 16)));
VX_STATIC_CHECK(noexcept(mem::deallocate_aligned<16>(nullptr, 0)));
VX_STATIC_CHECK(noexcept(mem::copy(nullptr, nullptr, 0)));
VX_STATIC_CHECK(noexcept(mem::move(nullptr, nullptr, 0)));
VX_STATIC_CHECK(noexcept(mem::set(nullptr, 0, 0)));
VX_STATIC_CHECK(noexcept(mem::compare(nullptr, nullptr, 0)));
VX_STATIC_CHECK(noexcept(mem::find(nullptr, 0, 0)));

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
    void* const p = mem::allocate_aligned(bytes, alignment);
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

    mem::deallocate_aligned(p, bytes, alignment);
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
        unsigned char* const p = static_cast<unsigned char*>(mem::allocate(n));
        VX_CHECK(p != nullptr);

        mem::set(p, 0x3C, n);
        VX_CHECK(all_equal(p, n, 0x3C));

        mem::deallocate(p, n);
    }

    VX_SECTION("deallocate_raw");
    {
        void* const p = mem::allocate(64);
        VX_CHECK(p != nullptr);
        mem::deallocate_raw(p);
    }

    VX_SECTION("null is a no-op");
    {
        mem::deallocate(nullptr, 0);
        mem::deallocate_raw(nullptr);
    }

    VX_SECTION("distinct live allocations do not overlap");
    {
        constexpr size_t n = 128;
        unsigned char* const a = static_cast<unsigned char*>(mem::allocate(n));
        unsigned char* const b = static_cast<unsigned char*>(mem::allocate(n));
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(a != b);

        mem::set(a, 0x11, n);
        mem::set(b, 0x22, n);
        VX_SOFT_CHECK(all_equal(a, n, 0x11));
        VX_SOFT_CHECK(all_equal(b, n, 0x22));

        mem::deallocate(a, n);
        mem::deallocate(b, n);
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
        unsigned char* const p = static_cast<unsigned char*>(mem::allocate_aligned<64>(n));
        VX_CHECK(p != nullptr);
        VX_CHECK(reinterpret_cast<std::uintptr_t>(p) % 64 == 0);

        mem::set(p, 0x7E, n);
        VX_CHECK(all_equal(p, n, 0x7E));

        mem::deallocate_aligned<64>(p, n);
    }

    VX_SECTION("max_align");
    {
        void* const p = mem::allocate_aligned(48, mem::max_align);
        VX_CHECK(p != nullptr);
        VX_CHECK(reinterpret_cast<std::uintptr_t>(p) % mem::max_align == 0);
        mem::deallocate_aligned(p, 48, mem::max_align);
    }

    VX_SECTION("live allocations do not overlap");
    {
        constexpr size_t n = 200;
        unsigned char* const a = static_cast<unsigned char*>(mem::allocate_aligned(n, 64));
        unsigned char* const b = static_cast<unsigned char*>(mem::allocate_aligned(n, 64));
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(a != b);

        mem::set(a, 0x01, n);
        mem::set(b, 0x02, n);
        VX_SOFT_CHECK(all_equal(a, n, 0x01));
        VX_SOFT_CHECK(all_equal(b, n, 0x02));

        mem::deallocate_aligned(a, n, 64);
        mem::deallocate_aligned(b, n, 64);
    }

    VX_SECTION("null deallocate is a no-op");
    {
        mem::deallocate_aligned(nullptr, 0, 16);
        mem::deallocate_aligned<16>(nullptr, 0);
    }
}

//=========================================================================
// copy
//=========================================================================

VX_TEST_CASE(mem_copy)
{
    VX_SECTION("copies bytes and returns dst");
    {
        unsigned char src[16];
        unsigned char dst[16];
        for (int i = 0; i < 16; ++i)
        {
            src[i] = static_cast<unsigned char>(i + 1);
        }
        mem::set(dst, 0, sizeof(dst));

        void* const ret = mem::copy(dst, src, sizeof(src));
        VX_CHECK(ret == dst);
        VX_CHECK(std::memcmp(dst, src, sizeof(src)) == 0);
    }

    VX_SECTION("does not write past n bytes");
    {
        unsigned char src[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
        unsigned char dst[8];
        mem::set(dst, 0xEE, sizeof(dst));

        mem::copy(dst, src, 4);
        VX_CHECK(std::memcmp(dst, src, 4) == 0);
        VX_CHECK(all_equal(dst + 4, 4, 0xEE));
    }

    VX_SECTION("zero bytes is a no-op");
    {
        unsigned char src[4] = { 1, 2, 3, 4 };
        unsigned char dst[4];
        mem::set(dst, 0x55, sizeof(dst));

        mem::copy(dst, src, 0);
        VX_CHECK(all_equal(dst, 4, 0x55));
    }
}

//=========================================================================
// move
//=========================================================================

VX_TEST_CASE(mem_move)
{
    VX_SECTION("non-overlapping, returns dst");
    {
        unsigned char src[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
        unsigned char dst[8] = {};

        void* const ret = mem::move(dst, src, sizeof(src));
        VX_CHECK(ret == dst);
        VX_CHECK(std::memcmp(dst, src, sizeof(src)) == 0);
    }

    VX_SECTION("overlapping, dst after src");
    {
        unsigned char buf[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 0, 0 };
        const unsigned char expected[10] = { 1, 2, 1, 2, 3, 4, 5, 6, 7, 8 };

        mem::move(buf + 2, buf, 8);
        VX_CHECK(std::memcmp(buf, expected, sizeof(buf)) == 0);
    }

    VX_SECTION("overlapping, dst before src");
    {
        unsigned char buf[10] = { 0, 0, 1, 2, 3, 4, 5, 6, 7, 8 };
        const unsigned char expected[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 7, 8 };

        mem::move(buf, buf + 2, 8);
        VX_CHECK(std::memcmp(buf, expected, sizeof(buf)) == 0);
    }

    VX_SECTION("same pointer");
    {
        unsigned char buf[4] = { 9, 8, 7, 6 };
        mem::move(buf, buf, sizeof(buf));
        VX_CHECK(buf[0] == 9 && buf[1] == 8 && buf[2] == 7 && buf[3] == 6);
    }
}

//=========================================================================
// set
//=========================================================================

VX_TEST_CASE(mem_set)
{
    VX_SECTION("fills n bytes and returns dst");
    {
        unsigned char buf[16];
        mem::set(buf, 0x00, sizeof(buf));

        void* const ret = mem::set(buf, 0xAB, 8);
        VX_CHECK(ret == buf);
        VX_CHECK(all_equal(buf, 8, 0xAB));
        VX_CHECK(all_equal(buf + 8, 8, 0x00)); // untouched
    }

    VX_SECTION("zero fill");
    {
        unsigned char buf[8];
        std::memset(buf, 0xFF, sizeof(buf));

        mem::set(buf, 0, sizeof(buf));
        VX_CHECK(all_equal(buf, sizeof(buf), 0));
    }

    VX_SECTION("zero bytes is a no-op");
    {
        unsigned char buf[4];
        std::memset(buf, 0x77, sizeof(buf));

        mem::set(buf, 0x11, 0);
        VX_CHECK(all_equal(buf, sizeof(buf), 0x77));
    }

    VX_SECTION("large buffer");
    {
        constexpr size_t n = 100000;
        unsigned char* const p = static_cast<unsigned char*>(mem::allocate(n));
        VX_CHECK(p != nullptr);

        mem::set(p, 0x5A, n);
        VX_SOFT_CHECK(all_equal(p, n, 0x5A));

        mem::deallocate(p, n);
    }
}

//=========================================================================
// compare
//=========================================================================

VX_TEST_CASE(mem_compare)
{
    const unsigned char a[4] = { 1, 2, 3, 4 };
    const unsigned char same[4] = { 1, 2, 3, 4 };
    const unsigned char less[4] = { 1, 2, 2, 9 };
    const unsigned char greater[4] = { 1, 2, 4, 0 };

    VX_SECTION("equal");
    VX_CHECK(mem::compare(a, same, 4) == 0);

    VX_SECTION("sign of result");
    VX_CHECK(mem::compare(a, less, 4) > 0);
    VX_CHECK(mem::compare(less, a, 4) < 0);
    VX_CHECK(mem::compare(a, greater, 4) < 0);
    VX_CHECK(mem::compare(greater, a, 4) > 0);

    VX_SECTION("only the first n bytes matter");
    VX_CHECK(mem::compare(a, less, 2) == 0);

    VX_SECTION("zero bytes");
    VX_CHECK(mem::compare(a, greater, 0) == 0);

    VX_SECTION("bytes compare as unsigned");
    {
        const unsigned char lo[1] = { 0x01 };
        const unsigned char hi[1] = { 0xFF };
        VX_CHECK(mem::compare(lo, hi, 1) < 0);
        VX_CHECK(mem::compare(hi, lo, 1) > 0);
    }
}

//=========================================================================
// find
//=========================================================================

VX_TEST_CASE(mem_find)
{
    const unsigned char buf[8] = { 10, 20, 30, 20, 40, 0, 50, 60 };

    VX_SECTION("finds first occurrence");
    VX_CHECK(mem::find(buf, 20, sizeof(buf)) == buf + 1);

    VX_SECTION("first and last element");
    VX_CHECK(mem::find(buf, 10, sizeof(buf)) == buf);
    VX_CHECK(mem::find(buf, 60, sizeof(buf)) == buf + 7);

    VX_SECTION("zero byte");
    VX_CHECK(mem::find(buf, 0, sizeof(buf)) == buf + 5);

    VX_SECTION("not found");
    VX_CHECK(mem::find(buf, 99, sizeof(buf)) == nullptr);

    VX_SECTION("search range is limited to n");
    VX_CHECK(mem::find(buf, 40, 4) == nullptr); // 40 is at index 4
    VX_CHECK(mem::find(buf, 40, 5) == buf + 4);

    VX_SECTION("zero bytes");
    VX_CHECK(mem::find(buf, 10, 0) == nullptr);

    VX_SECTION("high byte values");
    {
        const unsigned char high[3] = { 0x01, 0xFE, 0xFF };
        VX_CHECK(mem::find(high, 0xFF, sizeof(high)) == high + 2);
    }
}

//=========================================================================
// swap / reverse_bytes / rotate
//=========================================================================

namespace {

// 1, 2, 3, ... in a buffer with a guard byte before and after the used part
struct guarded
{
    explicit guarded(size_t n, unsigned char first = 1)
        : bytes(n + 2)
    {
        for (size_t i = 0; i < n; ++i)
        {
            bytes[i + 1] = static_cast<unsigned char>(first + i * 7);
        }

        bytes.front() = 0xEE;
        bytes.back() = 0xEE;
    }

    unsigned char* data()
    {
        return bytes.data() + 1;
    }

    std::vector<unsigned char> bytes;
};

template <size_t Size>
bool check_swap(size_t n)
{
    guarded a(n, 1);
    guarded b(n, 100);
    const auto old_a = a.bytes;
    const auto old_b = b.bytes;
    mem::swap<Size>(a.data(), b.data(), n);
    return a.bytes == old_b && b.bytes == old_a;
}

} // namespace

VX_TEST_CASE(mem_swap)
{
    VX_SECTION("all small sizes, with every size of element");
    for (size_t n = 0; n <= 200; ++n)
    {
        VX_CHECK(check_swap<1>(n));
        VX_CHECK(check_swap<2>(n * 2));
        VX_CHECK(check_swap<3>(n * 3));
        VX_CHECK(check_swap<4>(n * 4));
        VX_CHECK(check_swap<8>(n * 8));
        VX_CHECK(check_swap<12>(n * 12));
        VX_CHECK(check_swap<24>(n * 24));
    }

    VX_SECTION("regions next to each other");
    {
        unsigned char v[6] = { 1, 2, 3, 4, 5, 6 };
        const unsigned char expected[6] = { 4, 5, 6, 1, 2, 3 };
        mem::swap(v, v + 3, 3);
        VX_CHECK(std::memcmp(v, expected, sizeof(v)) == 0);
    }

    VX_SECTION("null with zero bytes");
    mem::swap(nullptr, nullptr, 0);
}

VX_TEST_CASE(mem_reverse_bytes)
{
    VX_SECTION("all small sizes");
    for (size_t n = 0; n <= 200; ++n)
    {
        guarded a(n);
        auto expected = a.bytes;
        std::reverse(expected.begin() + 1, expected.end() - 1);
        mem::reverse_bytes(a.data(), n);
        VX_CHECK(a.bytes == expected);
    }

    VX_SECTION("null with zero bytes");
    mem::reverse_bytes(nullptr, 0);
}

VX_TEST_CASE(mem_rotate)
{
    // around the size of the internal buffer (512) too
    const size_t sizes[] = { 0, 1, 2, 3, 16, 17, 100, 511, 512, 513, 1024, 1025, 1026, 1500, 2048, 3000, 5001 };

    VX_SECTION("result, return value and guards");
    for (const size_t n : sizes)
    {
        for (size_t middle = 0; middle <= n; middle += (n > 200 && middle > 3 && middle + 70 < n) ? 61 : 1)
        {
            guarded a(n);
            auto expected = a.bytes;
            std::rotate(expected.begin() + 1, expected.begin() + 1 + static_cast<std::ptrdiff_t>(middle), expected.end() - 1);
            void* const r = mem::rotate(a.data(), n, middle);
            VX_CHECK(r == a.data() + (n - middle));
            VX_CHECK(a.bytes == expected);
        }
    }

    VX_SECTION("equal halves that do not fit the buffer");
    {
        guarded a(4096);
        auto expected = a.bytes;
        std::rotate(expected.begin() + 1, expected.begin() + 1 + 2048, expected.end() - 1);
        mem::rotate(a.data(), 4096, 2048);
        VX_CHECK(a.bytes == expected);
    }

    VX_SECTION("null with zero bytes");
    VX_CHECK(mem::rotate(nullptr, 0, 0) == nullptr);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
