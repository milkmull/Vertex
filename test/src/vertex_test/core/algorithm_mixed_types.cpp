// Ranges whose element types differ, or whose source is const. Kept in its own
// file because a mistake here is usually a compile error, not a failed check.

#include "vertex/config/warnings.hpp"

// Signed and unsigned values are compared on purpose. The warnings are in the headers.
VX_WARNING_DISABLE("-Wsign-compare", 4018 4389)

#include "vertex_test/core/mem_call_counter.hpp"

#include <list>

#include "vertex/core/algorithm.hpp"

namespace rng = vx::range;

VX_TEST_CASE(test_copy_int_to_unsigned)
{
    int a[3] = { -1, 2, 3 };
    unsigned u[3] = {};
    const auto matches = [&a, &u]()
    {
        bool same = true;
        for (int i = 0; i < 3; ++i)
        {
            same = same && u[i] == static_cast<unsigned>(a[i]);
            u[i] = 77;
        }
        return same;
    };

    VX_CHECK_FAST(move, rng::copy(u, a, 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::copy(u, a, a + 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::copy_n(u, a, 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::move(u, a, 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::move(u, a, a + 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::move_n(u, a, 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::copy_backward(u + 3, a, 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::copy_backward(u + 3, a, a + 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::move_backward(u + 3, a, a + 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(copy, rng::copy_uninitialized(u, a, 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(copy, rng::copy_uninitialized(u, a, a + 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(copy, rng::copy_uninitialized_n(u, a, 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::move_uninitialized(u, a, a + 3));
    VX_CHECK(matches());
    VX_CHECK_FAST(move, rng::relocate(u, a, a + 3));
    VX_CHECK(matches());
}

VX_TEST_CASE(test_copy_different_sizes_takes_loops)
{
    const int a[2] = { -1, 2 };
    long long wide[2] = {};
    VX_CHECK_LOOP(rng::copy(wide, a, 2));
    VX_CHECK(wide[0] == -1 && wide[1] == 2);
    VX_CHECK_LOOP(rng::copy_backward(wide + 2, a, 2));
    VX_CHECK_LOOP(rng::copy_uninitialized(wide, a, 2));
    VX_CHECK_LOOP(rng::copy_n(wide, a, 2));

    float f[2] = {};
    VX_CHECK_LOOP(rng::copy(f, a, 2)); // same size, but int to float is a conversion
    VX_CHECK(f[0] == -1.0f && f[1] == 2.0f);
}

VX_TEST_CASE(test_move_from_const)
{
    const int a[2] = { 1, 2 };
    int b[2] = {};
    VX_CHECK_FAST(move, rng::move(b, a, 2));
    VX_CHECK_FAST(move, rng::move_n(b, a, 2));
    VX_CHECK_FAST(move, rng::move_backward(b + 2, a, a + 2));
    VX_CHECK_FAST(move, rng::move_uninitialized(b, a, a + 2));
    VX_CHECK_FAST(move, rng::copy_or_move(b, a, 2));
    VX_CHECK_FAST(move, rng::copy_or_move_backward(b + 2, a, 2));
    VX_CHECK_FAST(move, rng::copy_or_move_uninitialized(b, a, 2));
    VX_CHECK_FAST(move, rng::relocate(b, a, a + 2));
    VX_CHECK(b[0] == 1 && b[1] == 2);
}

VX_TEST_CASE(test_equal_int_and_unsigned)
{
    const int a[4] = { 1, 2, 3, 4 };
    const unsigned u[4] = { 1, 2, 3, 5 };
    VX_CHECK_FAST(compare, rng::equal(a, u, 3));
    VX_CHECK_FAST(compare, rng::equal(a, a + 3, u));
    VX_CHECK_FAST(compare, rng::search(a, a + 4, u + 1, u + 3));
    VX_CHECK_FAST(compare, rng::find_end(a, a + 4, u + 1, u + 3));
    VX_CHECK(rng::equal(a, u, 3) && !rng::equal(a, u, 4));
    VX_CHECK(rng::mismatch(a, a + 4, u).first == a + 3);
    VX_CHECK(rng::search(a, a + 4, u + 1, u + 3) == a + 1);
    VX_CHECK(rng::find_end(a, a + 4, u + 1, u + 3) == a + 1);
}

VX_TEST_CASE(test_compare_different_types)
{
    const bool a[2] = { false, true };
    const unsigned char b[2] = { 0, 7 };
    VX_CHECK_FAST(compare, rng::compare(a, a + 2, b, b + 2));
    VX_CHECK(rng::compare(a, a + 2, b, b + 2) == -1);
    VX_CHECK(rng::compare(b, b + 2, a, a + 2) == 1);
}

VX_TEST_CASE(test_fill_bool_from_pointer)
{
    int x = 0;
    int* p = &x;
    bool b[2] = {};
    VX_CHECK_FAST(set, rng::fill(b, 2, p));
    VX_CHECK(b[0] && b[1]);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
