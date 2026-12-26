#include <algorithm>
#include <numeric>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <limits>

#include "vertex/core/functional/functional.hpp"
#include "vertex_test/test.hpp"

namespace {

//=============================================================================
// helpers
//=============================================================================

// Literal type with every operator the functors use. NOEXCEPT_SPEC lets us build one
// type whose operators are all noexcept (nx) and one whose operators may throw (tx).
#define VX_TEST_DEFINE_OPS_TYPE(NAME, NOEXCEPT_SPEC) \
    struct NAME \
    { \
        int v; \
\
        constexpr NAME operator+(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v + o.v }; } \
        constexpr NAME operator-(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v - o.v }; } \
        constexpr NAME operator*(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v * o.v }; } \
        constexpr NAME operator/(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v / o.v }; } \
        constexpr NAME operator%(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v % o.v }; } \
        constexpr NAME operator-() const NOEXCEPT_SPEC \
        { return NAME{ -v }; } \
\
        constexpr bool operator==(const NAME& o) const NOEXCEPT_SPEC \
        { return v == o.v; } \
        constexpr bool operator!=(const NAME& o) const NOEXCEPT_SPEC \
        { return v != o.v; } \
        constexpr bool operator<(const NAME& o) const NOEXCEPT_SPEC \
        { return v < o.v; } \
        constexpr bool operator>(const NAME& o) const NOEXCEPT_SPEC \
        { return v > o.v; } \
        constexpr bool operator<=(const NAME& o) const NOEXCEPT_SPEC \
        { return v <= o.v; } \
        constexpr bool operator>=(const NAME& o) const NOEXCEPT_SPEC \
        { return v >= o.v; } \
\
        constexpr bool operator&&(const NAME& o) const NOEXCEPT_SPEC \
        { return v != 0 && o.v != 0; } \
        constexpr bool operator||(const NAME& o) const NOEXCEPT_SPEC \
        { return v != 0 || o.v != 0; } \
        constexpr bool operator!() const NOEXCEPT_SPEC \
        { return v == 0; } \
\
        constexpr NAME operator&(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v & o.v }; } \
        constexpr NAME operator|(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v | o.v }; } \
        constexpr NAME operator^(const NAME& o) const NOEXCEPT_SPEC \
        { return NAME{ v ^ o.v }; } \
        constexpr NAME operator~() const NOEXCEPT_SPEC \
        { return NAME{ ~v }; } \
    };

VX_TEST_DEFINE_OPS_TYPE(nx, noexcept)
VX_TEST_DEFINE_OPS_TYPE(tx, )

// No operators at all.
struct nothing
{};

// Cannot be copied: functors must take their operands by reference.
struct noncopyable
{
    int v;

    explicit noncopyable(int x) : v(x)
    {}

    noncopyable(const noncopyable&) = delete;
    noncopyable& operator=(const noncopyable&) = delete;
};

bool operator==(const noncopyable& a, const noncopyable& b)
{
    return a.v == b.v;
}

bool operator<(const noncopyable& a, const noncopyable& b)
{
    return a.v < b.v;
}

// Operators that report which overload (value category) was selected.
struct cat
{
    int v;
};

int operator+(cat&, cat&)
{
    return 1;
}

int operator+(const cat&, const cat&)
{
    return 2;
}

int operator+(cat&&, cat&&)
{
    return 3;
}

int operator+(cat&&, const cat&)
{
    return 4;
}

int operator-(cat&)
{
    return 1;
}

int operator-(const cat&)
{
    return 2;
}

int operator-(cat&&)
{
    return 3;
}

//=============================================================================
// detection helpers
//=============================================================================

template <typename...>
struct make_void
{
    using type = void;
};

template <typename T, typename = void>
struct has_is_transparent : std::false_type
{};

template <typename T>
struct has_is_transparent<T, typename make_void<typename T::is_transparent>::type> : std::true_type
{};

template <typename Void, typename F, typename... Args>
struct can_call_impl : std::false_type
{};

template <typename F, typename... Args>
struct can_call_impl<typename make_void<decltype(std::declval<F>()(std::declval<Args>()...))>::type, F, Args...> : std::true_type
{};

template <typename F, typename... Args>
using can_call = can_call_impl<void, F, Args...>;

} // namespace

//=============================================================================
// shared property checks
//=============================================================================

#define VX_TEST_CHECK_TRAITS(F) \
    do \
    { \
        VX_STATIC_CHECK((std::is_same<vx::F<>, vx::F<void>>::value)); \
        VX_STATIC_CHECK((!has_is_transparent<vx::F<int>>::value)); \
        VX_STATIC_CHECK((has_is_transparent<vx::F<>>::value)); \
        VX_STATIC_CHECK((std::is_same<vx::F<>::is_transparent, void>::value)); \
        VX_STATIC_CHECK((std::is_empty<vx::F<int>>::value)); \
        VX_STATIC_CHECK((std::is_empty<vx::F<>>::value)); \
        VX_STATIC_CHECK((std::is_default_constructible<vx::F<int>>::value)); \
        VX_STATIC_CHECK((std::is_default_constructible<vx::F<>>::value)); \
    } while (0)

#define VX_TEST_CHECK_BINARY_NOEXCEPT(F) \
    do \
    { \
        VX_STATIC_CHECK(noexcept(vx::F<nx>()(std::declval<const nx&>(), std::declval<const nx&>()))); \
        VX_STATIC_CHECK(!noexcept(vx::F<tx>()(std::declval<const tx&>(), std::declval<const tx&>()))); \
        VX_STATIC_CHECK(noexcept(vx::F<>()(std::declval<const nx&>(), std::declval<const nx&>()))); \
        VX_STATIC_CHECK(!noexcept(vx::F<>()(std::declval<const tx&>(), std::declval<const tx&>()))); \
        VX_STATIC_CHECK(noexcept(vx::F<int>()(1, 1))); \
        VX_STATIC_CHECK(noexcept(vx::F<>()(1, 1))); \
    } while (0)

#define VX_TEST_CHECK_UNARY_NOEXCEPT(F) \
    do \
    { \
        VX_STATIC_CHECK(noexcept(vx::F<nx>()(std::declval<const nx&>()))); \
        VX_STATIC_CHECK(!noexcept(vx::F<tx>()(std::declval<const tx&>()))); \
        VX_STATIC_CHECK(noexcept(vx::F<>()(std::declval<const nx&>()))); \
        VX_STATIC_CHECK(!noexcept(vx::F<>()(std::declval<const tx&>()))); \
        VX_STATIC_CHECK(noexcept(vx::F<int>()(1))); \
        VX_STATIC_CHECK(noexcept(vx::F<>()(1))); \
    } while (0)

VX_TEST_CASE(test_functional_traits)
{
    VX_TEST_CHECK_TRAITS(plus);
    VX_TEST_CHECK_TRAITS(minus);
    VX_TEST_CHECK_TRAITS(multiplies);
    VX_TEST_CHECK_TRAITS(divides);
    VX_TEST_CHECK_TRAITS(modulus);
    VX_TEST_CHECK_TRAITS(negate);
    VX_TEST_CHECK_TRAITS(equal_to);
    VX_TEST_CHECK_TRAITS(not_equal_to);
    VX_TEST_CHECK_TRAITS(greater);
    VX_TEST_CHECK_TRAITS(greater_equal);
    VX_TEST_CHECK_TRAITS(less);
    VX_TEST_CHECK_TRAITS(less_equal);
    VX_TEST_CHECK_TRAITS(logical_and);
    VX_TEST_CHECK_TRAITS(logical_or);
    VX_TEST_CHECK_TRAITS(logical_not);
    VX_TEST_CHECK_TRAITS(bit_and);
    VX_TEST_CHECK_TRAITS(bit_or);
    VX_TEST_CHECK_TRAITS(bit_xor);
    VX_TEST_CHECK_TRAITS(bit_not);
}

VX_TEST_CASE(test_functional_noexcept)
{
    VX_TEST_CHECK_BINARY_NOEXCEPT(plus);
    VX_TEST_CHECK_BINARY_NOEXCEPT(minus);
    VX_TEST_CHECK_BINARY_NOEXCEPT(multiplies);
    VX_TEST_CHECK_BINARY_NOEXCEPT(divides);
    VX_TEST_CHECK_BINARY_NOEXCEPT(modulus);
    VX_TEST_CHECK_BINARY_NOEXCEPT(equal_to);
    VX_TEST_CHECK_BINARY_NOEXCEPT(not_equal_to);
    VX_TEST_CHECK_BINARY_NOEXCEPT(greater);
    VX_TEST_CHECK_BINARY_NOEXCEPT(greater_equal);
    VX_TEST_CHECK_BINARY_NOEXCEPT(less);
    VX_TEST_CHECK_BINARY_NOEXCEPT(less_equal);
    VX_TEST_CHECK_BINARY_NOEXCEPT(logical_and);
    VX_TEST_CHECK_BINARY_NOEXCEPT(logical_or);
    VX_TEST_CHECK_BINARY_NOEXCEPT(bit_and);
    VX_TEST_CHECK_BINARY_NOEXCEPT(bit_or);
    VX_TEST_CHECK_BINARY_NOEXCEPT(bit_xor);

    VX_TEST_CHECK_UNARY_NOEXCEPT(negate);
    VX_TEST_CHECK_UNARY_NOEXCEPT(logical_not);
    VX_TEST_CHECK_UNARY_NOEXCEPT(bit_not);
}

//=============================================================================
// arithmetic
//=============================================================================

VX_TEST_CASE(test_plus)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::plus<int>()(2, 3) == 5);
        VX_CHECK(vx::plus<int>()(-2, 3) == 1);
        VX_CHECK(vx::plus<double>()(1.5, 2.25) == 3.75);
        VX_CHECK(vx::plus<unsigned>()(1u, 2u) == 3u);
        VX_CHECK(vx::plus<std::string>()(std::string("ab"), std::string("cd")) == "abcd");
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<int>()(1, 2)), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<double>()(1.0, 2.0)), double>::value));
    }

    VX_SECTION("typed converts arguments to T");
    {
        VX_CHECK(vx::plus<double>()(1, 2) == 3.0);
        VX_CHECK(vx::plus<std::string>()("a", "b") == "ab");
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::plus<>()(2, 3) == 5);
        VX_CHECK(vx::plus<>()(1.5, 2.25) == 3.75);
        VX_CHECK(vx::plus<>()(std::string("ab"), "cd") == "abcd");
    }

    VX_SECTION("transparent deduces the common result type");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<>()(1, 2)), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<>()(1, 2L)), long>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<>()(1, 2.0)), double>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<>()(static_cast<short>(1), static_cast<short>(2))), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<>()(std::string("a"), "b")), std::string>::value));
        VX_CHECK(vx::plus<>()(1, 2.5) == 3.5);
    }
}

VX_TEST_CASE(test_minus)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::minus<int>()(5, 3) == 2);
        VX_CHECK(vx::minus<int>()(3, 5) == -2);
        VX_CHECK(vx::minus<double>()(2.5, 1.0) == 1.5);
        VX_STATIC_CHECK((std::is_same<decltype(vx::minus<int>()(1, 2)), int>::value));
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::minus<>()(5, 3) == 2);
        VX_CHECK(vx::minus<>()(5, 0.5) == 4.5);
        VX_STATIC_CHECK((std::is_same<decltype(vx::minus<>()(1, 2L)), long>::value));
    }
}

VX_TEST_CASE(test_multiplies)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::multiplies<int>()(4, 3) == 12);
        VX_CHECK(vx::multiplies<int>()(-4, 3) == -12);
        VX_CHECK(vx::multiplies<double>()(1.5, 2.0) == 3.0);
        VX_STATIC_CHECK((std::is_same<decltype(vx::multiplies<int>()(1, 2)), int>::value));
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::multiplies<>()(4, 3) == 12);
        VX_CHECK(vx::multiplies<>()(3, 0.5) == 1.5);
        VX_STATIC_CHECK((std::is_same<decltype(vx::multiplies<>()(1, 2.0f)), float>::value));
    }
}

VX_TEST_CASE(test_divides)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::divides<int>()(7, 2) == 3); // integer division
        VX_CHECK(vx::divides<int>()(-7, 2) == -3);
        VX_CHECK(vx::divides<double>()(7.0, 2.0) == 3.5);
        VX_CHECK(vx::divides<double>()(7, 2) == 3.5); // arguments converted to T first
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::divides<>()(7, 2) == 3);
        VX_CHECK(vx::divides<>()(7.0, 2) == 3.5);
        VX_CHECK(vx::divides<>()(7, 2.0) == 3.5);
        VX_STATIC_CHECK((std::is_same<decltype(vx::divides<>()(7, 2)), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::divides<>()(7, 2.0)), double>::value));
    }
}

VX_TEST_CASE(test_modulus)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::modulus<int>()(7, 3) == 1);
        VX_CHECK(vx::modulus<int>()(-7, 3) == -1);
        VX_CHECK(vx::modulus<int>()(7, -3) == 1);
        VX_CHECK(vx::modulus<unsigned>()(7u, 4u) == 3u);
        VX_CHECK(vx::modulus<int>()(6, 3) == 0);
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::modulus<>()(7, 3) == 1);
        VX_CHECK(vx::modulus<>()(7L, 4) == 3L);
        VX_STATIC_CHECK((std::is_same<decltype(vx::modulus<>()(7L, 4)), long>::value));
    }
}

VX_TEST_CASE(test_negate)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::negate<int>()(5) == -5);
        VX_CHECK(vx::negate<int>()(-5) == 5);
        VX_CHECK(vx::negate<int>()(0) == 0);
        VX_CHECK(vx::negate<double>()(2.5) == -2.5);
        VX_STATIC_CHECK((std::is_same<decltype(vx::negate<int>()(1)), int>::value));
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::negate<>()(5) == -5);
        VX_CHECK(vx::negate<>()(2.5) == -2.5);
        VX_STATIC_CHECK((std::is_same<decltype(vx::negate<>()(1)), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::negate<>()(1.0f)), float>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::negate<>()(static_cast<short>(1))), int>::value)); // promotion
    }
}

//=============================================================================
// comparison
//=============================================================================

VX_TEST_CASE(test_comparisons_typed)
{
    VX_SECTION("equal_to / not_equal_to");
    {
        VX_CHECK(vx::equal_to<int>()(3, 3));
        VX_CHECK(!vx::equal_to<int>()(3, 4));
        VX_CHECK(!vx::not_equal_to<int>()(3, 3));
        VX_CHECK(vx::not_equal_to<int>()(3, 4));
        VX_CHECK(vx::equal_to<std::string>()(std::string("a"), std::string("a")));
        VX_CHECK(vx::equal_to<std::string>()("a", "a")); // converted to std::string
    }

    VX_SECTION("less / less_equal");
    {
        VX_CHECK(vx::less<int>()(1, 2));
        VX_CHECK(!vx::less<int>()(2, 2));
        VX_CHECK(!vx::less<int>()(3, 2));
        VX_CHECK(vx::less_equal<int>()(1, 2));
        VX_CHECK(vx::less_equal<int>()(2, 2));
        VX_CHECK(!vx::less_equal<int>()(3, 2));
    }

    VX_SECTION("greater / greater_equal");
    {
        VX_CHECK(vx::greater<int>()(3, 2));
        VX_CHECK(!vx::greater<int>()(2, 2));
        VX_CHECK(!vx::greater<int>()(1, 2));
        VX_CHECK(vx::greater_equal<int>()(3, 2));
        VX_CHECK(vx::greater_equal<int>()(2, 2));
        VX_CHECK(!vx::greater_equal<int>()(1, 2));
    }

    VX_SECTION("strings order lexicographically");
    {
        VX_CHECK(vx::less<std::string>()(std::string("apple"), std::string("banana")));
        VX_CHECK(vx::greater<std::string>()(std::string("banana"), std::string("apple")));
    }

    VX_SECTION("return type is bool");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::equal_to<int>()(1, 2)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::not_equal_to<int>()(1, 2)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::less<int>()(1, 2)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::less_equal<int>()(1, 2)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::greater<int>()(1, 2)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::greater_equal<int>()(1, 2)), bool>::value));
    }
}

VX_TEST_CASE(test_comparisons_transparent)
{
    VX_SECTION("heterogeneous arithmetic types");
    {
        VX_CHECK(vx::equal_to<>()(1, 1.0));
        VX_CHECK(vx::not_equal_to<>()(1, 1.5));
        VX_CHECK(vx::less<>()(1, 1.5));
        VX_CHECK(vx::less<>()(1, 2L));
        VX_CHECK(vx::less_equal<>()(1, 1.0));
        VX_CHECK(vx::greater<>()(2.5, 2));
        VX_CHECK(vx::greater_equal<>()(2, 2.0));
        VX_CHECK(!vx::less<>()(2, 1.5));
    }

    VX_SECTION("string vs const char*");
    {
        VX_CHECK(vx::equal_to<>()(std::string("a"), "a"));
        VX_CHECK(vx::not_equal_to<>()(std::string("a"), "b"));
        VX_CHECK(vx::less<>()(std::string("a"), "b"));
        VX_CHECK(vx::greater<>()("b", std::string("a")));
    }

    VX_SECTION("pointers");
    {
        int arr[3] = { 0, 0, 0 };
        VX_CHECK(vx::less<>()(&arr[0], &arr[2]));
        VX_CHECK(vx::greater<>()(&arr[2], &arr[0]));
        VX_CHECK(vx::equal_to<>()(&arr[1], &arr[1]));
        VX_CHECK(vx::equal_to<>()(static_cast<int*>(nullptr), nullptr));
    }

    VX_SECTION("return type is bool");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::equal_to<>()(1, 2.0)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::less<>()(1, 2L)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::greater_equal<>()(std::string(), "")), bool>::value));
    }
}

VX_TEST_CASE(test_comparisons_nan)
{
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();

    VX_CHECK(!vx::equal_to<double>()(nan, nan));
    VX_CHECK(vx::not_equal_to<double>()(nan, nan));
    VX_CHECK(!vx::less<double>()(nan, 1.0));
    VX_CHECK(!vx::less_equal<double>()(nan, 1.0));
    VX_CHECK(!vx::greater<double>()(nan, 1.0));
    VX_CHECK(!vx::greater_equal<double>()(nan, 1.0));

    VX_CHECK(!vx::equal_to<>()(nan, nan));
    VX_CHECK(vx::not_equal_to<>()(nan, nan));
    VX_CHECK(!vx::less<>()(1.0, nan));
}

//=============================================================================
// logical
//=============================================================================

VX_TEST_CASE(test_logical_and_or)
{
    VX_SECTION("typed bool");
    {
        VX_CHECK(vx::logical_and<bool>()(true, true));
        VX_CHECK(!vx::logical_and<bool>()(true, false));
        VX_CHECK(!vx::logical_and<bool>()(false, true));
        VX_CHECK(!vx::logical_and<bool>()(false, false));

        VX_CHECK(vx::logical_or<bool>()(true, true));
        VX_CHECK(vx::logical_or<bool>()(true, false));
        VX_CHECK(vx::logical_or<bool>()(false, true));
        VX_CHECK(!vx::logical_or<bool>()(false, false));
    }

    VX_SECTION("typed non-bool operands are contextually converted");
    {
        VX_CHECK(vx::logical_and<int>()(2, 3));
        VX_CHECK(!vx::logical_and<int>()(2, 0));
        VX_CHECK(vx::logical_or<int>()(0, 5));
        VX_CHECK(!vx::logical_or<int>()(0, 0));
        VX_STATIC_CHECK((std::is_same<decltype(vx::logical_and<int>()(1, 1)), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::logical_or<int>()(1, 1)), bool>::value));
    }

    VX_SECTION("transparent");
    {
        int x = 0;
        int* p = &x;
        int* null = nullptr;

        VX_CHECK(vx::logical_and<>()(true, true));
        VX_CHECK(!vx::logical_and<>()(true, false));
        VX_CHECK(vx::logical_and<>()(p, 1));
        VX_CHECK(!vx::logical_and<>()(null, 1));
        VX_CHECK(vx::logical_or<>()(null, 1));
        VX_CHECK(vx::logical_or<>()(null, p));
        VX_CHECK(!vx::logical_or<>()(null, 0));
        VX_STATIC_CHECK((std::is_same<decltype(vx::logical_and<>()(1, 1.0)), bool>::value));
    }
}

VX_TEST_CASE(test_logical_not)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::logical_not<bool>()(false));
        VX_CHECK(!vx::logical_not<bool>()(true));
        VX_CHECK(vx::logical_not<int>()(0));
        VX_CHECK(!vx::logical_not<int>()(7));
        VX_STATIC_CHECK((std::is_same<decltype(vx::logical_not<int>()(1)), bool>::value));
    }

    VX_SECTION("transparent");
    {
        int x = 0;
        VX_CHECK(vx::logical_not<>()(false));
        VX_CHECK(vx::logical_not<>()(0));
        VX_CHECK(!vx::logical_not<>()(1.5));
        VX_CHECK(vx::logical_not<>()(static_cast<int*>(nullptr)));
        VX_CHECK(!vx::logical_not<>()(&x));
        VX_STATIC_CHECK((std::is_same<decltype(vx::logical_not<>()(1)), bool>::value));
    }
}

//=============================================================================
// bitwise
//=============================================================================

VX_TEST_CASE(test_bit_and_or_xor)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::bit_and<unsigned>()(0xF0u, 0x3Cu) == 0x30u);
        VX_CHECK(vx::bit_or<unsigned>()(0xF0u, 0x0Fu) == 0xFFu);
        VX_CHECK(vx::bit_xor<unsigned>()(0xFFu, 0x0Fu) == 0xF0u);

        VX_CHECK(vx::bit_and<int>()(6, 3) == 2);
        VX_CHECK(vx::bit_or<int>()(6, 3) == 7);
        VX_CHECK(vx::bit_xor<int>()(6, 3) == 5);

        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_and<int>()(1, 2)), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_or<unsigned>()(1u, 2u)), unsigned>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_xor<long>()(1L, 2L)), long>::value));
    }

    VX_SECTION("identities");
    {
        VX_CHECK(vx::bit_and<unsigned>()(0x1234u, 0u) == 0u);
        VX_CHECK(vx::bit_and<unsigned>()(0x1234u, ~0u) == 0x1234u);
        VX_CHECK(vx::bit_or<unsigned>()(0x1234u, 0u) == 0x1234u);
        VX_CHECK(vx::bit_xor<unsigned>()(0x1234u, 0x1234u) == 0u);
        VX_CHECK(vx::bit_xor<unsigned>()(0x1234u, 0u) == 0x1234u);
    }

    VX_SECTION("bool operands");
    {
        VX_CHECK(vx::bit_and<bool>()(true, true));
        VX_CHECK(!vx::bit_and<bool>()(true, false));
        VX_CHECK(vx::bit_or<bool>()(true, false));
        VX_CHECK(vx::bit_xor<bool>()(true, false));
        VX_CHECK(!vx::bit_xor<bool>()(true, true));
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::bit_and<>()(6, 3) == 2);
        VX_CHECK(vx::bit_or<>()(6, 3) == 7);
        VX_CHECK(vx::bit_xor<>()(6, 3) == 5);
        VX_CHECK(vx::bit_and<>()(6, 3L) == 2L);
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_and<>()(6, 3L)), long>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_or<>()(1u, 2)), unsigned>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_xor<>()(1, 2)), int>::value));
    }
}

VX_TEST_CASE(test_bit_not)
{
    VX_SECTION("typed");
    {
        VX_CHECK(vx::bit_not<int>()(0) == -1);
        VX_CHECK(vx::bit_not<int>()(-1) == 0);
        VX_CHECK(vx::bit_not<unsigned>()(0u) == ~0u);
        VX_CHECK(vx::bit_not<unsigned>()(0xF0F0F0F0u) == 0x0F0F0F0Fu);
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_not<int>()(1)), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_not<unsigned>()(1u)), unsigned>::value));
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::bit_not<>()(0) == -1);
        VX_CHECK(vx::bit_not<>()(0u) == ~0u);
        VX_CHECK(vx::bit_not<>()(0L) == -1L);
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_not<>()(0L)), long>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::bit_not<>()(static_cast<unsigned char>(0))), int>::value)); // promotion
    }

    VX_SECTION("double negation");
    {
        VX_CHECK(vx::bit_not<unsigned>()(vx::bit_not<unsigned>()(0x1234u)) == 0x1234u);
    }
}

//=============================================================================
// forwarding / reference handling
//=============================================================================

VX_TEST_CASE(test_transparent_forwards_value_category)
{
    cat a{ 1 };
    cat b{ 2 };
    const cat ca{ 1 };
    const cat cb{ 2 };

    VX_SECTION("binary");
    {
        VX_CHECK(vx::plus<>()(a, b) == 1);
        VX_CHECK(vx::plus<>()(ca, cb) == 2);
        VX_CHECK(vx::plus<>()(cat{ 1 }, cat{ 2 }) == 3);
        VX_CHECK(vx::plus<>()(std::move(a), std::move(b)) == 3);
        VX_CHECK(vx::plus<>()(cat{ 1 }, cb) == 4);
    }

    VX_SECTION("unary");
    {
        cat c{ 1 };
        const cat cc{ 1 };
        VX_CHECK(vx::negate<>()(c) == 1);
        VX_CHECK(vx::negate<>()(cc) == 2);
        VX_CHECK(vx::negate<>()(cat{ 1 }) == 3);
        VX_CHECK(vx::negate<>()(std::move(c)) == 3);
    }

    VX_SECTION("result type comes from the operator, not from the operands");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::plus<>()(std::declval<cat&>(), std::declval<cat&>())), int>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::negate<>()(std::declval<cat>())), int>::value));
    }
}

VX_TEST_CASE(test_functors_take_operands_by_reference)
{
    noncopyable a(1);
    noncopyable b(1);
    noncopyable c(2);

    VX_SECTION("typed");
    {
        VX_CHECK(vx::equal_to<noncopyable>()(a, b));
        VX_CHECK(!vx::equal_to<noncopyable>()(a, c));
        VX_CHECK(vx::less<noncopyable>()(a, c));
        VX_CHECK(!vx::less<noncopyable>()(c, a));
    }

    VX_SECTION("transparent");
    {
        VX_CHECK(vx::equal_to<>()(a, b));
        VX_CHECK(!vx::equal_to<>()(a, c));
        VX_CHECK(vx::less<>()(a, c));
    }
}

VX_TEST_CASE(test_functors_with_custom_types)
{
    VX_CHECK(vx::plus<nx>()(nx{ 1 }, nx{ 2 }).v == 3);
    VX_CHECK(vx::minus<nx>()(nx{ 5 }, nx{ 2 }).v == 3);
    VX_CHECK(vx::multiplies<nx>()(nx{ 4 }, nx{ 2 }).v == 8);
    VX_CHECK(vx::divides<nx>()(nx{ 9 }, nx{ 2 }).v == 4);
    VX_CHECK(vx::modulus<nx>()(nx{ 9 }, nx{ 2 }).v == 1);
    VX_CHECK(vx::negate<nx>()(nx{ 3 }).v == -3);
    VX_CHECK(vx::bit_and<nx>()(nx{ 6 }, nx{ 3 }).v == 2);
    VX_CHECK(vx::bit_or<nx>()(nx{ 6 }, nx{ 3 }).v == 7);
    VX_CHECK(vx::bit_xor<nx>()(nx{ 6 }, nx{ 3 }).v == 5);
    VX_CHECK(vx::bit_not<nx>()(nx{ 0 }).v == -1);

    VX_CHECK(vx::equal_to<nx>()(nx{ 1 }, nx{ 1 }));
    VX_CHECK(vx::not_equal_to<nx>()(nx{ 1 }, nx{ 2 }));
    VX_CHECK(vx::less<nx>()(nx{ 1 }, nx{ 2 }));
    VX_CHECK(vx::less_equal<nx>()(nx{ 2 }, nx{ 2 }));
    VX_CHECK(vx::greater<nx>()(nx{ 3 }, nx{ 2 }));
    VX_CHECK(vx::greater_equal<nx>()(nx{ 2 }, nx{ 2 }));

    VX_CHECK(vx::logical_and<nx>()(nx{ 1 }, nx{ 1 }));
    VX_CHECK(!vx::logical_and<nx>()(nx{ 1 }, nx{ 0 }));
    VX_CHECK(vx::logical_or<nx>()(nx{ 0 }, nx{ 1 }));
    VX_CHECK(vx::logical_not<nx>()(nx{ 0 }));

    // same through the transparent versions
    VX_CHECK(vx::plus<>()(nx{ 1 }, nx{ 2 }).v == 3);
    VX_CHECK(vx::negate<>()(nx{ 3 }).v == -3);
    VX_CHECK(vx::less<>()(nx{ 1 }, nx{ 2 }));
    VX_CHECK(vx::logical_not<>()(nx{ 0 }));
    VX_CHECK(vx::bit_not<>()(nx{ 0 }).v == -1);

    // arithmetic / bitwise functors return the custom type
    VX_STATIC_CHECK((std::is_same<decltype(vx::plus<nx>()(nx{}, nx{})), nx>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::plus<>()(nx{}, nx{})), nx>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::equal_to<nx>()(nx{}, nx{})), bool>::value));
}

//=============================================================================
// consistency with the built-in operators
//=============================================================================

VX_TEST_CASE(test_functors_match_builtin_operators)
{
    for (int a = -4; a <= 4; ++a)
    {
        for (int b = -4; b <= 4; ++b)
        {
            VX_SOFT_CHECK(vx::plus<int>()(a, b) == a + b);
            VX_SOFT_CHECK(vx::minus<int>()(a, b) == a - b);
            VX_SOFT_CHECK(vx::multiplies<int>()(a, b) == a * b);
            VX_SOFT_CHECK(vx::plus<>()(a, b) == a + b);
            VX_SOFT_CHECK(vx::minus<>()(a, b) == a - b);
            VX_SOFT_CHECK(vx::multiplies<>()(a, b) == a * b);

            if (b != 0)
            {
                VX_SOFT_CHECK(vx::divides<int>()(a, b) == a / b);
                VX_SOFT_CHECK(vx::modulus<int>()(a, b) == a % b);
                VX_SOFT_CHECK(vx::divides<>()(a, b) == a / b);
                VX_SOFT_CHECK(vx::modulus<>()(a, b) == a % b);
            }

            VX_SOFT_CHECK(vx::equal_to<int>()(a, b) == (a == b));
            VX_SOFT_CHECK(vx::not_equal_to<int>()(a, b) == (a != b));
            VX_SOFT_CHECK(vx::less<int>()(a, b) == (a < b));
            VX_SOFT_CHECK(vx::less_equal<int>()(a, b) == (a <= b));
            VX_SOFT_CHECK(vx::greater<int>()(a, b) == (a > b));
            VX_SOFT_CHECK(vx::greater_equal<int>()(a, b) == (a >= b));
            VX_SOFT_CHECK(vx::equal_to<>()(a, b) == (a == b));
            VX_SOFT_CHECK(vx::less<>()(a, b) == (a < b));
            VX_SOFT_CHECK(vx::greater<>()(a, b) == (a > b));

            VX_SOFT_CHECK(vx::logical_and<int>()(a, b) == (a && b));
            VX_SOFT_CHECK(vx::logical_or<int>()(a, b) == (a || b));
            VX_SOFT_CHECK(vx::logical_and<>()(a, b) == (a && b));
            VX_SOFT_CHECK(vx::logical_or<>()(a, b) == (a || b));

            VX_SOFT_CHECK(vx::bit_and<int>()(a, b) == (a & b));
            VX_SOFT_CHECK(vx::bit_or<int>()(a, b) == (a | b));
            VX_SOFT_CHECK(vx::bit_xor<int>()(a, b) == (a ^ b));
            VX_SOFT_CHECK(vx::bit_and<>()(a, b) == (a & b));
            VX_SOFT_CHECK(vx::bit_or<>()(a, b) == (a | b));
            VX_SOFT_CHECK(vx::bit_xor<>()(a, b) == (a ^ b));
        }

        VX_SOFT_CHECK(vx::negate<int>()(a) == -a);
        VX_SOFT_CHECK(vx::negate<>()(a) == -a);
        VX_SOFT_CHECK(vx::logical_not<int>()(a) == !a);
        VX_SOFT_CHECK(vx::logical_not<>()(a) == !a);
        VX_SOFT_CHECK(vx::bit_not<int>()(a) == ~a);
        VX_SOFT_CHECK(vx::bit_not<>()(a) == ~a);
    }
}

//=============================================================================
// use with standard algorithms
//=============================================================================

VX_TEST_CASE(test_functors_with_algorithms)
{
    VX_SECTION("sort ascending / descending");
    {
        std::vector<int> v = { 3, 1, 4, 1, 5, 9, 2, 6 };
        std::sort(v.begin(), v.end(), vx::less<>());
        VX_CHECK(std::is_sorted(v.begin(), v.end()));
        VX_CHECK(v.front() == 1);
        VX_CHECK(v.back() == 9);

        std::sort(v.begin(), v.end(), vx::greater<int>());
        VX_CHECK(v.front() == 9);
        VX_CHECK(v.back() == 1);
    }

    VX_SECTION("accumulate");
    {
        const std::vector<int> v = { 1, 2, 3, 4 };
        VX_CHECK(std::accumulate(v.begin(), v.end(), 0, vx::plus<>()) == 10);
        VX_CHECK(std::accumulate(v.begin(), v.end(), 1, vx::multiplies<int>()) == 24);
        VX_CHECK(std::accumulate(v.begin(), v.end(), 100, vx::minus<>()) == 90);
    }

    VX_SECTION("transform");
    {
        const std::vector<int> v = { 1, -2, 3 };
        std::vector<int> out(v.size());
        std::transform(v.begin(), v.end(), out.begin(), vx::negate<>());
        VX_CHECK(out[0] == -1);
        VX_CHECK(out[1] == 2);
        VX_CHECK(out[2] == -3);
    }

    VX_SECTION("equal / mismatch");
    {
        const std::vector<int> a = { 1, 2, 3 };
        const std::vector<int> b = { 1, 2, 3 };
        const std::vector<int> c = { 1, 2, 4 };
        VX_CHECK(std::equal(a.begin(), a.end(), b.begin(), vx::equal_to<>()));
        VX_CHECK(!std::equal(a.begin(), a.end(), c.begin(), vx::equal_to<int>()));
    }

    VX_SECTION("heterogeneous comparison of different element types");
    {
        const std::vector<int> a = { 1, 2, 3 };
        const std::vector<double> b = { 1.0, 2.0, 3.0 };
        VX_CHECK(std::equal(a.begin(), a.end(), b.begin(), vx::equal_to<>()));
    }

    VX_SECTION("count_if with logical_not");
    {
        const std::vector<int> v = { 0, 1, 0, 2, 0 };
        VX_CHECK(std::count_if(v.begin(), v.end(), vx::logical_not<>()) == 3);
    }
}

//=============================================================================
// constexpr
//=============================================================================

VX_TEST_CASE(test_functors_constexpr)
{
    VX_SECTION("typed arithmetic / bitwise");
    {
        VX_STATIC_CHECK(vx::plus<int>()(2, 3) == 5);
        VX_STATIC_CHECK(vx::minus<int>()(5, 3) == 2);
        VX_STATIC_CHECK(vx::multiplies<int>()(4, 3) == 12);
        VX_STATIC_CHECK(vx::divides<int>()(7, 2) == 3);
        VX_STATIC_CHECK(vx::modulus<int>()(7, 3) == 1);
        VX_STATIC_CHECK(vx::negate<int>()(5) == -5);
        VX_STATIC_CHECK(vx::bit_and<unsigned>()(6u, 3u) == 2u);
        VX_STATIC_CHECK(vx::bit_or<unsigned>()(6u, 3u) == 7u);
        VX_STATIC_CHECK(vx::bit_xor<unsigned>()(6u, 3u) == 5u);
        VX_STATIC_CHECK(vx::bit_not<unsigned>()(0u) == ~0u);
    }

    VX_SECTION("typed comparison / logical");
    {
        VX_STATIC_CHECK(vx::equal_to<int>()(1, 1));
        VX_STATIC_CHECK(vx::not_equal_to<int>()(1, 2));
        VX_STATIC_CHECK(vx::less<int>()(1, 2));
        VX_STATIC_CHECK(vx::less_equal<int>()(2, 2));
        VX_STATIC_CHECK(vx::greater<int>()(3, 2));
        VX_STATIC_CHECK(vx::greater_equal<int>()(2, 2));
        VX_STATIC_CHECK(vx::logical_and<int>()(1, 2));
        VX_STATIC_CHECK(vx::logical_or<int>()(0, 2));
        VX_STATIC_CHECK(vx::logical_not<int>()(0));
    }

    VX_SECTION("transparent");
    {
        VX_STATIC_CHECK(vx::plus<>()(2, 3) == 5);
        VX_STATIC_CHECK(vx::plus<>()(1, 2.5) == 3.5);
        VX_STATIC_CHECK(vx::minus<>()(5, 3) == 2);
        VX_STATIC_CHECK(vx::multiplies<>()(4, 3) == 12);
        VX_STATIC_CHECK(vx::divides<>()(7, 2) == 3);
        VX_STATIC_CHECK(vx::modulus<>()(7, 3) == 1);
        VX_STATIC_CHECK(vx::negate<>()(5) == -5);
        VX_STATIC_CHECK(vx::equal_to<>()(1, 1.0));
        VX_STATIC_CHECK(vx::not_equal_to<>()(1, 2));
        VX_STATIC_CHECK(vx::less<>()(1, 2.5));
        VX_STATIC_CHECK(vx::less_equal<>()(2, 2));
        VX_STATIC_CHECK(vx::greater<>()(3, 2));
        VX_STATIC_CHECK(vx::greater_equal<>()(2, 2));
        VX_STATIC_CHECK(vx::logical_and<>()(1, 2));
        VX_STATIC_CHECK(vx::logical_or<>()(0, 2));
        VX_STATIC_CHECK(vx::logical_not<>()(0));
        VX_STATIC_CHECK(vx::bit_and<>()(6, 3) == 2);
        VX_STATIC_CHECK(vx::bit_or<>()(6, 3) == 7);
        VX_STATIC_CHECK(vx::bit_xor<>()(6, 3) == 5);
        VX_STATIC_CHECK(vx::bit_not<>()(0) == -1);
    }

    VX_SECTION("custom literal type");
    {
        VX_STATIC_CHECK(vx::plus<nx>()(nx{ 1 }, nx{ 2 }).v == 3);
        VX_STATIC_CHECK(vx::plus<>()(nx{ 1 }, nx{ 2 }).v == 3);
        VX_STATIC_CHECK(vx::negate<nx>()(nx{ 4 }).v == -4);
        VX_STATIC_CHECK(vx::less<>()(nx{ 1 }, nx{ 2 }));
        VX_STATIC_CHECK(vx::logical_not<nx>()(nx{ 0 }));
        VX_STATIC_CHECK(vx::bit_not<>()(nx{ 0 }).v == -1);
    }

    VX_SECTION("usable as a constant expression initializer");
    {
        constexpr int sum = vx::plus<>()(20, 22);
        VX_CHECK(sum == 42);
    }
}

//=============================================================================
// SFINAE
//=============================================================================

VX_TEST_CASE(test_transparent_functors_are_sfinae_friendly)
{
    VX_SECTION("valid calls");
    {
        VX_STATIC_CHECK((can_call<vx::plus<>, int, int>::value));
        VX_STATIC_CHECK((can_call<vx::plus<>, int, double>::value));
        VX_STATIC_CHECK((can_call<vx::plus<>, std::string, const char*>::value));
        VX_STATIC_CHECK((can_call<vx::modulus<>, int, long>::value));
        VX_STATIC_CHECK((can_call<vx::negate<>, int>::value));
        VX_STATIC_CHECK((can_call<vx::bit_not<>, unsigned>::value));
        VX_STATIC_CHECK((can_call<vx::logical_not<>, int*>::value));
        VX_STATIC_CHECK((can_call<vx::equal_to<>, nx, nx>::value));
    }

    VX_SECTION("types without the operator");
    {
        VX_STATIC_CHECK((!can_call<vx::plus<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::minus<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::multiplies<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::divides<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::modulus<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::negate<>, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::equal_to<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::not_equal_to<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::less<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::less_equal<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::greater<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::greater_equal<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::logical_and<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::logical_or<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::logical_not<>, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_and<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_or<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_xor<>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_not<>, nothing>::value));
    }

    VX_SECTION("operator not valid for the built-in operand types");
    {
        VX_STATIC_CHECK((!can_call<vx::modulus<>, double, double>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_and<>, double, double>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_or<>, double, int>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_xor<>, float, float>::value));
        VX_STATIC_CHECK((!can_call<vx::bit_not<>, double>::value));
        VX_STATIC_CHECK((!can_call<vx::negate<>, std::string>::value));
        VX_STATIC_CHECK((!can_call<vx::logical_not<>, std::string>::value));
        VX_STATIC_CHECK((!can_call<vx::plus<>, std::string, int>::value));
        VX_STATIC_CHECK((!can_call<vx::equal_to<>, int, std::string>::value));
        VX_STATIC_CHECK((!can_call<vx::plus<>, int*, int*>::value));
    }

    VX_SECTION("wrong arity");
    {
        VX_STATIC_CHECK((!can_call<vx::plus<>, int>::value));
        VX_STATIC_CHECK((!can_call<vx::plus<>, int, int, int>::value));
        VX_STATIC_CHECK((!can_call<vx::negate<>>::value));
        VX_STATIC_CHECK((!can_call<vx::negate<>, int, int>::value));
        VX_STATIC_CHECK((!can_call<vx::less<>>::value));
    }
}

VX_TEST_CASE(test_typed_functors_call_requirements)
{
    VX_SECTION("valid calls, including implicit conversions");
    {
        VX_STATIC_CHECK((can_call<vx::plus<int>, int, int>::value));
        VX_STATIC_CHECK((can_call<vx::plus<int>, long, long>::value));
        VX_STATIC_CHECK((can_call<vx::plus<double>, int, int>::value));
        VX_STATIC_CHECK((can_call<vx::plus<std::string>, const char*, const char*>::value));
        VX_STATIC_CHECK((can_call<vx::negate<int>, int>::value));
        VX_STATIC_CHECK((can_call<vx::less<std::string>, const char*, std::string>::value));
    }

    VX_SECTION("arguments not convertible to T");
    {
        VX_STATIC_CHECK((!can_call<vx::plus<int>, nothing, nothing>::value));
        VX_STATIC_CHECK((!can_call<vx::plus<int>, const char*, const char*>::value));
        VX_STATIC_CHECK((!can_call<vx::less<int>, nothing, int>::value));
        VX_STATIC_CHECK((!can_call<vx::negate<int>, nothing>::value));
    }

    VX_SECTION("wrong arity");
    {
        VX_STATIC_CHECK((!can_call<vx::plus<int>, int>::value));
        VX_STATIC_CHECK((!can_call<vx::plus<int>, int, int, int>::value));
        VX_STATIC_CHECK((!can_call<vx::negate<int>, int, int>::value));
        VX_STATIC_CHECK((!can_call<vx::logical_not<int>>::value));
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
