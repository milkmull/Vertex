#include <limits>
#include <string>
#include <type_traits>
#include <utility>

#include "vertex/core/algorithm.hpp"
#include "vertex_test/test.hpp"

namespace {

//=============================================================================
// helpers
//=============================================================================

// Only defines operator<: min/max/clamp must not require anything else.
// `id` lets tests tell apart elements that compare equal.
struct keyed
{
    int key;
    int id;

    constexpr bool operator<(const keyed& o) const
    {
        return key < o.key;
    }
};

constexpr bool is_nan(double d)
{
    return d != d;
}

//=============================================================================
// SFINAE detection
//=============================================================================

template <typename...>
struct make_void
{
    using type = void;
};

template <typename Void, typename... Args>
struct can_max_impl : std::false_type
{};

template <typename... Args>
struct can_max_impl<typename make_void<decltype(vx::max(std::declval<Args>()...))>::type, Args...> : std::true_type
{};

template <typename... Args>
using can_max = can_max_impl<void, Args...>;

template <typename Void, typename... Args>
struct can_min_impl : std::false_type
{};

template <typename... Args>
struct can_min_impl<typename make_void<decltype(vx::min(std::declval<Args>()...))>::type, Args...> : std::true_type
{};

template <typename... Args>
using can_min = can_min_impl<void, Args...>;

template <typename Void, typename... Args>
struct can_clamp_impl : std::false_type
{};

template <typename... Args>
struct can_clamp_impl<typename make_void<decltype(vx::clamp(std::declval<Args>()...))>::type, Args...> : std::true_type
{};

template <typename... Args>
using can_clamp = can_clamp_impl<void, Args...>;

} // namespace

//=============================================================================
// max
//=============================================================================

VX_TEST_CASE(test_max_single_argument)
{
    VX_CHECK(vx::max(5) == 5);
    VX_CHECK(vx::max(-5) == -5);
    VX_CHECK(vx::max(2.5) == 2.5);
    VX_CHECK(vx::max('a') == 'a');
    VX_CHECK(vx::max(std::string("abc")) == "abc");
}

VX_TEST_CASE(test_max_two_arguments)
{
    VX_SECTION("ints");
    {
        VX_CHECK(vx::max(1, 2) == 2);
        VX_CHECK(vx::max(2, 1) == 2);
        VX_CHECK(vx::max(3, 3) == 3);
        VX_CHECK(vx::max(-1, -2) == -1);
        VX_CHECK(vx::max(-1, 1) == 1);
        VX_CHECK(vx::max(0, 0) == 0);
    }

    VX_SECTION("floating point");
    {
        VX_CHECK(vx::max(1.5, 2.5) == 2.5);
        VX_CHECK(vx::max(2.5f, 1.5f) == 2.5f);
        VX_CHECK(vx::max(-0.5, -1.5) == -0.5);
    }

    VX_SECTION("unsigned and wide types");
    {
        VX_CHECK(vx::max(1u, 4000000000u) == 4000000000u);
        VX_CHECK(vx::max(1ll << 40, 1ll << 41) == (1ll << 41));
    }

    VX_SECTION("char");
    VX_CHECK(vx::max('a', 'z') == 'z');

    VX_SECTION("strings");
    {
        const std::string a = "apple";
        const std::string b = "banana";
        VX_CHECK(vx::max(a, b) == "banana");
        VX_CHECK(vx::max(b, a) == "banana");
    }

    VX_SECTION("pointers into one array");
    {
        int arr[3] = { 0, 0, 0 };
        VX_CHECK(vx::max(&arr[0], &arr[2]) == &arr[2]);
        VX_CHECK(vx::max(&arr[2], &arr[1]) == &arr[2]);
    }
}

VX_TEST_CASE(test_max_many_arguments)
{
    VX_CHECK(vx::max(1, 2, 3) == 3);
    VX_CHECK(vx::max(3, 2, 1) == 3);
    VX_CHECK(vx::max(2, 3, 1) == 3);
    VX_CHECK(vx::max(1, 2, 3, 4, 5) == 5);
    VX_CHECK(vx::max(5, 4, 3, 2, 1) == 5);
    VX_CHECK(vx::max(1, 2, 9, 4, 5) == 9);
    VX_CHECK(vx::max(7, 7, 7, 7) == 7);
    VX_CHECK(vx::max(-3, -9, -1, -7) == -1);
    VX_CHECK(vx::max(3, 9, 1, 7, 5, 8, 2, 6, 4, 0) == 9);
    VX_CHECK(vx::max(0.1, 0.5, 0.3) == 0.5);
}

VX_TEST_CASE(test_max_returns_first_of_equals)
{
    const keyed a{ 5, 1 };
    const keyed b{ 5, 2 };
    const keyed c{ 5, 3 };
    const keyed lo{ 1, 9 };
    const keyed hi{ 9, 9 };

    VX_SECTION("two");
    {
        VX_CHECK(vx::max(a, b).id == 1);
        VX_CHECK(vx::max(b, a).id == 2);
    }

    VX_SECTION("many");
    {
        VX_CHECK(vx::max(a, b, c).id == 1);
        VX_CHECK(vx::max(lo, b, c, a).id == 2);
        VX_CHECK(vx::max(c, lo, a, b).id == 3);
    }

    VX_SECTION("strictly greater element wins regardless of position");
    {
        VX_CHECK(vx::max(a, b, hi).id == 9);
        VX_CHECK(vx::max(hi, a, b).id == 9);
        VX_CHECK(vx::max(a, hi, b).id == 9);
    }
}

VX_TEST_CASE(test_max_only_needs_less_than)
{
    // keyed only has operator<
    VX_CHECK(vx::max(keyed{ 1, 0 }, keyed{ 2, 0 }).key == 2);
    VX_CHECK(vx::max(keyed{ 1, 0 }, keyed{ 3, 0 }, keyed{ 2, 0 }).key == 3);
}

VX_TEST_CASE(test_max_nan_behavior)
{
    // Comparisons with NaN are false, so the first argument of each step is kept.
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();

    VX_CHECK(is_nan(vx::max(nan, 1.0)));
    VX_CHECK(vx::max(1.0, nan) == 1.0);
}

VX_TEST_CASE(test_max_return_type)
{
    int a = 1;
    int b = 2;
    const int c = 3;

    // returned by value, regardless of how the arguments are passed
    VX_STATIC_CHECK((std::is_same<decltype(vx::max(a)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::max(a, b)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::max(a, c)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::max(1, 2, 3)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::max(1.0, 2.0)), double>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::max(std::declval<const std::string&>(), std::declval<const std::string&>())),
        std::string>::value));

    // the result is a copy: its address differs from both arguments
    const int& m = vx::max(a, b); // lifetime-extends the temporary
    VX_CHECK(&m != &a);
    VX_CHECK(&m != &b);
    VX_CHECK(m == 2);
}

VX_TEST_CASE(test_max_explicit_type_and_tail_conversion)
{
    VX_SECTION("explicit T converts the arguments");
    {
        VX_CHECK(vx::max<double>(1, 2.5) == 2.5);
        VX_CHECK(vx::max<double>(3, 2.5) == 3.0);
        VX_CHECK(vx::max<long>(1, 2) == 2L);
        VX_STATIC_CHECK((std::is_same<decltype(vx::max<double>(1, 2.5)), double>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::max<long>(1)), long>::value));
    }

    VX_SECTION("tail arguments convert to T");
    {
        VX_CHECK(vx::max(1L, 2L, 3) == 3L);
        VX_CHECK(vx::max(1L, 2L, 3, 4) == 4L);
        VX_CHECK(vx::max(1.0, 2.0, 3) == 3.0);
        VX_STATIC_CHECK((std::is_same<decltype(vx::max(1L, 2L, 3, 4)), long>::value));
    }
}

VX_TEST_CASE(test_max_constexpr)
{
    VX_STATIC_CHECK(vx::max(5) == 5);
    VX_STATIC_CHECK(vx::max(1, 2) == 2);
    VX_STATIC_CHECK(vx::max(1, 9, 3, 4) == 9);
    VX_STATIC_CHECK(vx::max(1.5, 0.5) == 1.5);
    VX_STATIC_CHECK(vx::max(keyed{ 5, 1 }, keyed{ 5, 2 }).id == 1);

    constexpr int m = vx::max(3, 8, 5);
    VX_CHECK(m == 8);
}

VX_TEST_CASE(test_max_sfinae)
{
    VX_STATIC_CHECK((can_max<int>::value));
    VX_STATIC_CHECK((can_max<int, int>::value));
    VX_STATIC_CHECK((can_max<int, int, int, int>::value));
    VX_STATIC_CHECK((can_max<int, int, long>::value)); // tail converts to T

    // no arguments
    VX_STATIC_CHECK((!can_max<>::value));

    // T cannot be deduced consistently from the first two arguments
    VX_STATIC_CHECK((!can_max<int, double>::value));
    VX_STATIC_CHECK((!can_max<int, long>::value));
    VX_STATIC_CHECK((!can_max<int, double, int>::value));
}

//=============================================================================
// min
//=============================================================================

VX_TEST_CASE(test_min_single_argument)
{
    VX_CHECK(vx::min(5) == 5);
    VX_CHECK(vx::min(-5) == -5);
    VX_CHECK(vx::min(2.5) == 2.5);
    VX_CHECK(vx::min('a') == 'a');
    VX_CHECK(vx::min(std::string("abc")) == "abc");
}

VX_TEST_CASE(test_min_two_arguments)
{
    VX_SECTION("ints");
    {
        VX_CHECK(vx::min(1, 2) == 1);
        VX_CHECK(vx::min(2, 1) == 1);
        VX_CHECK(vx::min(3, 3) == 3);
        VX_CHECK(vx::min(-1, -2) == -2);
        VX_CHECK(vx::min(-1, 1) == -1);
        VX_CHECK(vx::min(0, 0) == 0);
    }

    VX_SECTION("floating point");
    {
        VX_CHECK(vx::min(1.5, 2.5) == 1.5);
        VX_CHECK(vx::min(2.5f, 1.5f) == 1.5f);
        VX_CHECK(vx::min(-0.5, -1.5) == -1.5);
    }

    VX_SECTION("unsigned and wide types");
    {
        VX_CHECK(vx::min(1u, 4000000000u) == 1u);
        VX_CHECK(vx::min(1ll << 40, 1ll << 41) == (1ll << 40));
    }

    VX_SECTION("char");
    VX_CHECK(vx::min('a', 'z') == 'a');

    VX_SECTION("strings");
    {
        const std::string a = "apple";
        const std::string b = "banana";
        VX_CHECK(vx::min(a, b) == "apple");
        VX_CHECK(vx::min(b, a) == "apple");
    }

    VX_SECTION("pointers into one array");
    {
        int arr[3] = { 0, 0, 0 };
        VX_CHECK(vx::min(&arr[0], &arr[2]) == &arr[0]);
        VX_CHECK(vx::min(&arr[2], &arr[1]) == &arr[1]);
    }
}

VX_TEST_CASE(test_min_many_arguments)
{
    VX_CHECK(vx::min(1, 2, 3) == 1);
    VX_CHECK(vx::min(3, 2, 1) == 1);
    VX_CHECK(vx::min(2, 1, 3) == 1);
    VX_CHECK(vx::min(5, 4, 3, 2, 1) == 1);
    VX_CHECK(vx::min(1, 2, 3, 4, 5) == 1);
    VX_CHECK(vx::min(5, 4, 0, 2, 1) == 0);
    VX_CHECK(vx::min(7, 7, 7, 7) == 7);
    VX_CHECK(vx::min(-3, -9, -1, -7) == -9);
    VX_CHECK(vx::min(3, 9, 1, 7, 5, 8, 2, 6, 4, 0) == 0);
    VX_CHECK(vx::min(0.5, 0.1, 0.3) == 0.1);
}

VX_TEST_CASE(test_min_returns_first_of_equals)
{
    const keyed a{ 5, 1 };
    const keyed b{ 5, 2 };
    const keyed c{ 5, 3 };
    const keyed lo{ 1, 9 };
    const keyed hi{ 9, 9 };

    VX_SECTION("two");
    {
        VX_CHECK(vx::min(a, b).id == 1);
        VX_CHECK(vx::min(b, a).id == 2);
    }

    VX_SECTION("many");
    {
        VX_CHECK(vx::min(a, b, c).id == 1);
        VX_CHECK(vx::min(hi, b, c, a).id == 2);
        VX_CHECK(vx::min(c, hi, a, b).id == 3);
    }

    VX_SECTION("strictly smaller element wins regardless of position");
    {
        VX_CHECK(vx::min(a, b, lo).id == 9);
        VX_CHECK(vx::min(lo, a, b).id == 9);
        VX_CHECK(vx::min(a, lo, b).id == 9);
    }
}

VX_TEST_CASE(test_min_only_needs_less_than)
{
    VX_CHECK(vx::min(keyed{ 2, 0 }, keyed{ 1, 0 }).key == 1);
    VX_CHECK(vx::min(keyed{ 3, 0 }, keyed{ 1, 0 }, keyed{ 2, 0 }).key == 1);
}

VX_TEST_CASE(test_min_nan_behavior)
{
    // Comparisons with NaN are false, so the first argument of each step is kept.
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();

    VX_CHECK(is_nan(vx::min(nan, 1.0)));
    VX_CHECK(vx::min(1.0, nan) == 1.0);
}

VX_TEST_CASE(test_min_return_type)
{
    int a = 1;
    int b = 2;
    const int c = 3;

    VX_STATIC_CHECK((std::is_same<decltype(vx::min(a)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::min(a, b)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::min(a, c)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::min(1, 2, 3)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::min(1.0, 2.0)), double>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::min(std::declval<const std::string&>(), std::declval<const std::string&>())),
        std::string>::value));

    // the result is a copy: its address differs from both arguments
    const int& m = vx::min(a, b); // lifetime-extends the temporary
    VX_CHECK(&m != &a);
    VX_CHECK(&m != &b);
    VX_CHECK(m == 1);
}

VX_TEST_CASE(test_min_explicit_type_and_tail_conversion)
{
    VX_SECTION("explicit T converts the arguments");
    {
        VX_CHECK(vx::min<double>(1, 2.5) == 1.0);
        VX_CHECK(vx::min<double>(3, 2.5) == 2.5);
        VX_CHECK(vx::min<long>(1, 2) == 1L);
        VX_STATIC_CHECK((std::is_same<decltype(vx::min<double>(1, 2.5)), double>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::min<long>(1)), long>::value));
    }

    VX_SECTION("tail arguments convert to T");
    {
        VX_CHECK(vx::min(5L, 4L, 3) == 3L);
        VX_CHECK(vx::min(5L, 4L, 3, 2) == 2L);
        VX_CHECK(vx::min(5.0, 4.0, 3) == 3.0);
        VX_STATIC_CHECK((std::is_same<decltype(vx::min(5L, 4L, 3, 2)), long>::value));
    }
}

VX_TEST_CASE(test_min_constexpr)
{
    VX_STATIC_CHECK(vx::min(5) == 5);
    VX_STATIC_CHECK(vx::min(1, 2) == 1);
    VX_STATIC_CHECK(vx::min(5, 9, 3, 4) == 3);
    VX_STATIC_CHECK(vx::min(1.5, 0.5) == 0.5);
    VX_STATIC_CHECK(vx::min(keyed{ 5, 1 }, keyed{ 5, 2 }).id == 1);

    constexpr int m = vx::min(3, 8, 5);
    VX_CHECK(m == 3);
}

VX_TEST_CASE(test_min_sfinae)
{
    VX_STATIC_CHECK((can_min<int>::value));
    VX_STATIC_CHECK((can_min<int, int>::value));
    VX_STATIC_CHECK((can_min<int, int, int, int>::value));
    VX_STATIC_CHECK((can_min<int, int, long>::value));

    VX_STATIC_CHECK((!can_min<>::value));

    VX_STATIC_CHECK((!can_min<int, double>::value));
    VX_STATIC_CHECK((!can_min<int, long>::value));
    VX_STATIC_CHECK((!can_min<int, double, int>::value));
}

VX_TEST_CASE(test_min_max_consistency)
{
    const int values[] = { 4, -2, 9, 0, 7 };

    VX_CHECK(vx::min(values[0], values[1], values[2], values[3], values[4]) == -2);
    VX_CHECK(vx::max(values[0], values[1], values[2], values[3], values[4]) == 9);

    for (int a : values)
    {
        for (int b : values)
        {
            VX_SOFT_CHECK(vx::min(a, b) <= vx::max(a, b));
            VX_SOFT_CHECK(vx::min(a, b) + vx::max(a, b) == a + b);
        }
    }
}

//=============================================================================
// clamp
//=============================================================================

VX_TEST_CASE(test_clamp_ints)
{
    VX_SECTION("below");
    VX_CHECK(vx::clamp(-5, 0, 10) == 0);

    VX_SECTION("above");
    VX_CHECK(vx::clamp(15, 0, 10) == 10);

    VX_SECTION("inside");
    {
        VX_CHECK(vx::clamp(5, 0, 10) == 5);
        VX_CHECK(vx::clamp(1, 0, 10) == 1);
        VX_CHECK(vx::clamp(9, 0, 10) == 9);
    }

    VX_SECTION("on the bounds");
    {
        VX_CHECK(vx::clamp(0, 0, 10) == 0);
        VX_CHECK(vx::clamp(10, 0, 10) == 10);
    }

    VX_SECTION("degenerate range lo == hi");
    {
        VX_CHECK(vx::clamp(-1, 3, 3) == 3);
        VX_CHECK(vx::clamp(3, 3, 3) == 3);
        VX_CHECK(vx::clamp(8, 3, 3) == 3);
    }

    VX_SECTION("negative range");
    {
        VX_CHECK(vx::clamp(-20, -10, -5) == -10);
        VX_CHECK(vx::clamp(-7, -10, -5) == -7);
        VX_CHECK(vx::clamp(0, -10, -5) == -5);
    }

    VX_SECTION("extreme values");
    {
        VX_CHECK(vx::clamp(1ll << 62, 0ll, 100ll) == 100ll);
        VX_CHECK(vx::clamp(-(1ll << 62), 0ll, 100ll) == 0ll);
    }
}

VX_TEST_CASE(test_clamp_other_types)
{
    VX_SECTION("double");
    {
        VX_CHECK(vx::clamp(-0.5, 0.0, 1.0) == 0.0);
        VX_CHECK(vx::clamp(1.5, 0.0, 1.0) == 1.0);
        VX_CHECK(vx::clamp(0.25, 0.0, 1.0) == 0.25);
    }

    VX_SECTION("float");
    VX_CHECK(vx::clamp(2.0f, 0.0f, 1.0f) == 1.0f);

    VX_SECTION("unsigned");
    {
        VX_CHECK(vx::clamp(0u, 5u, 10u) == 5u);
        VX_CHECK(vx::clamp(50u, 5u, 10u) == 10u);
        VX_CHECK(vx::clamp(7u, 5u, 10u) == 7u);
    }

    VX_SECTION("char");
    {
        VX_CHECK(vx::clamp('z', 'a', 'f') == 'f');
        VX_CHECK(vx::clamp('0', 'a', 'f') == 'a');
        VX_CHECK(vx::clamp('c', 'a', 'f') == 'c');
    }

    VX_SECTION("string");
    {
        const std::string lo = "b";
        const std::string hi = "d";
        VX_CHECK(vx::clamp(std::string("a"), lo, hi) == "b");
        VX_CHECK(vx::clamp(std::string("c"), lo, hi) == "c");
        VX_CHECK(vx::clamp(std::string("e"), lo, hi) == "d");
    }

    VX_SECTION("pointers");
    {
        int arr[5] = { 0, 0, 0, 0, 0 };
        VX_CHECK(vx::clamp(&arr[4], &arr[1], &arr[3]) == &arr[3]);
        VX_CHECK(vx::clamp(&arr[0], &arr[1], &arr[3]) == &arr[1]);
        VX_CHECK(vx::clamp(&arr[2], &arr[1], &arr[3]) == &arr[2]);
    }
}

VX_TEST_CASE(test_clamp_returns_value_when_equal_to_bounds)
{
    const keyed lo{ 1, 100 };
    const keyed hi{ 9, 200 };

    VX_SECTION("equal to lo keeps value");
    VX_CHECK(vx::clamp(keyed{ 1, 7 }, lo, hi).id == 7);

    VX_SECTION("equal to hi keeps value");
    VX_CHECK(vx::clamp(keyed{ 9, 7 }, lo, hi).id == 7);

    VX_SECTION("strictly outside returns the bound itself");
    {
        VX_CHECK(vx::clamp(keyed{ 0, 7 }, lo, hi).id == 100);
        VX_CHECK(vx::clamp(keyed{ 10, 7 }, lo, hi).id == 200);
    }

    VX_SECTION("strictly inside keeps value");
    VX_CHECK(vx::clamp(keyed{ 5, 7 }, lo, hi).id == 7);
}

VX_TEST_CASE(test_clamp_nan_behavior)
{
    // Every comparison with NaN is false, so a NaN value passes through unchanged.
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    VX_CHECK(is_nan(vx::clamp(nan, 0.0, 1.0)));
}

VX_TEST_CASE(test_clamp_return_type)
{
    int v = 5;
    const int lo = 0;
    const int hi = 10;

    VX_STATIC_CHECK((std::is_same<decltype(vx::clamp(v, lo, hi)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::clamp(1.0, 0.0, 2.0)), double>::value));

    int& r = v;
    const int& c = vx::clamp(r, lo, hi); // lifetime-extends a by-value temporary
    VX_CHECK(&c != &v);
    VX_CHECK(&c != &lo);
    VX_CHECK(&c != &hi);
    VX_CHECK(v == 5);
}

VX_TEST_CASE(test_clamp_explicit_type)
{
    VX_CHECK(vx::clamp<double>(5, 0, 2.5) == 2.5);
    VX_CHECK(vx::clamp<double>(-1, 0.5, 2) == 0.5);
    VX_STATIC_CHECK((std::is_same<decltype(vx::clamp<double>(1, 0, 2)), double>::value));
}

VX_TEST_CASE(test_clamp_constexpr)
{
    VX_STATIC_CHECK(vx::clamp(-5, 0, 10) == 0);
    VX_STATIC_CHECK(vx::clamp(15, 0, 10) == 10);
    VX_STATIC_CHECK(vx::clamp(5, 0, 10) == 5);
    VX_STATIC_CHECK(vx::clamp(0.5, 0.0, 1.0) == 0.5);
    VX_STATIC_CHECK(vx::clamp(keyed{ 1, 7 }, keyed{ 1, 0 }, keyed{ 9, 0 }).id == 7);

    constexpr int c = vx::clamp(42, 1, 10);
    VX_CHECK(c == 10);
}

VX_TEST_CASE(test_clamp_idempotent_and_in_range)
{
    for (int v = -20; v <= 20; ++v)
    {
        const int c = vx::clamp(v, -5, 5);
        VX_SOFT_CHECK(c >= -5);
        VX_SOFT_CHECK(c <= 5);
        VX_SOFT_CHECK(vx::clamp(c, -5, 5) == c);

        if (v >= -5 && v <= 5)
        {
            VX_SOFT_CHECK(c == v);
        }
    }
}

VX_TEST_CASE(test_clamp_sfinae)
{
    VX_STATIC_CHECK((can_clamp<int, int, int>::value));
    VX_STATIC_CHECK((can_clamp<const int&, const int&, const int&>::value));

    // T must be deduced consistently from all three arguments
    VX_STATIC_CHECK((!can_clamp<int, int, double>::value));
    VX_STATIC_CHECK((!can_clamp<int, double, int>::value));
    VX_STATIC_CHECK((!can_clamp<double, int, int>::value));
    VX_STATIC_CHECK((!can_clamp<int, long, int>::value));

    // arity
    VX_STATIC_CHECK((!can_clamp<int>::value));
    VX_STATIC_CHECK((!can_clamp<int, int>::value));
    VX_STATIC_CHECK((!can_clamp<int, int, int, int>::value));
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
