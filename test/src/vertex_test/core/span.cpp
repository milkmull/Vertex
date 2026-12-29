#include "vertex/core/container/span.hpp"
#include "vertex_test/test.hpp"
#include <algorithm>
#include <vector>

using vx::array;
using vx::dynamic_extent;
using vx::span;
using vx::traits::is_same;

struct base {};
struct derived : base {};

template <typename T, size_t E>
static bool views(span<T, E> s, const void* data, size_t size)
{
    return s.data() == data && s.size() == size && s.empty() == (size == 0);
}

//=============================================================================

VX_TEST_CASE(test_constraints)
{
    VX_STATIC_CHECK(std::is_constructible<span<const int>, span<int>>::value);
    VX_STATIC_CHECK(!std::is_constructible<span<int>, span<const int>>::value);
    VX_STATIC_CHECK(!std::is_constructible<span<int>, const array<int, 3>&>::value);
    VX_STATIC_CHECK(!std::is_constructible<span<int, 3>, array<int, 4>&>::value);
    VX_STATIC_CHECK(!std::is_constructible<span<int, 3>, span<int, 4>>::value);
    VX_STATIC_CHECK(!std::is_constructible<span<base>, derived (&)[3]>::value);
    VX_STATIC_CHECK(!std::is_constructible<span<base>, derived*, size_t>::value);
    VX_STATIC_CHECK(!std::is_constructible<span<int>, const int*, size_t>::value);
    VX_STATIC_CHECK(!std::is_default_constructible<span<int, 3>>::value);
    VX_STATIC_CHECK(std::is_trivially_copyable<span<int>>::value);
}

VX_TEST_CASE(test_default_and_empty)
{
    VX_CHECK(views(span<int>(), nullptr, 0));
    VX_CHECK(views(span<int, 0>(), nullptr, 0));

    array<int, 0> none{};
    VX_CHECK(views(span<int>(none), nullptr, 0));
    VX_CHECK(views(span<int>(none.begin(), none.end()), nullptr, 0));
    VX_CHECK(views(span<int>(none.begin(), size_t{ 0 }), nullptr, 0));

    const span<int> s;
    VX_CHECK(s.begin() == s.end() && s.rbegin() == s.rend() && s.size_bytes() == 0);
    VX_CHECK(!s.at(0).has_value());
    VX_CHECK(s.first(0).empty() && s.last(0).empty() && s.subspan(0).empty());
}

VX_TEST_CASE(test_pointer_and_iterator_construction)
{
    int raw[4]{ 1, 2, 3, 4 };
    array<int, 4> arr{ { 1, 2, 3, 4 } };
    std::vector<int> vec{ 1, 2, 3, 4 };

    VX_CHECK(views(span<int>(raw, 4), raw, 4));
    VX_CHECK(views(span<int, 4>(raw, 4), raw, 4));
    VX_CHECK(views(span<int>(raw, raw + 4), raw, 4));
    VX_CHECK(views(span<int, 4>(raw, raw + 4), raw, 4));
    VX_CHECK(views(span<int>(arr.begin(), 4), arr.data(), 4));
    VX_CHECK(views(span<int>(arr.begin(), arr.cend()), arr.data(), 4));
    VX_CHECK(views(span<const int>(arr.cbegin(), arr.cend()), arr.data(), 4));
    VX_CHECK(views(span<int>(vec.begin(), vec.end()), vec.data(), 4));
    VX_CHECK(views(span<const int>(vec.cbegin(), size_t{ 4 }), vec.data(), 4));
}

VX_TEST_CASE(test_array_construction)
{
    int raw[3]{ 1, 2, 3 };
    const int const_raw[3]{ 1, 2, 3 };
    array<int, 3> arr{ { 1, 2, 3 } };
    const array<int, 3> const_arr{ { 1, 2, 3 } };

    VX_CHECK(views(span<int>(raw), raw, 3));
    VX_CHECK(views(span<int, 3>(raw), raw, 3));
    VX_CHECK(views(span<const int>(const_raw), const_raw, 3));
    VX_CHECK(views(span<int>(arr), arr.data(), 3));
    VX_CHECK(views(span<int, 3>(arr), arr.data(), 3));
    VX_CHECK(views(span<const int>(arr), arr.data(), 3));
    VX_CHECK(views(span<const int, 3>(const_arr), const_arr.data(), 3));
}

static int sum(span<const int, 3> s)
{
    return s[0] + s[1] + s[2];
}

VX_TEST_CASE(test_initializer_list)
{
    VX_CHECK(sum({ 1, 2, 3 }) == 6);
}

VX_TEST_CASE(test_conversion_copy_and_assign)
{
    int raw[3]{ 1, 2, 3 };
    int other[2]{ 4, 5 };
    const span<int> dyn(raw);
    const span<int, 3> fixed(raw);

    VX_CHECK(views(span<int>(dyn), raw, 3));
    VX_CHECK(views(span<int>(fixed), raw, 3));
    VX_CHECK(views(span<const int>(dyn), raw, 3));
    VX_CHECK(views(span<const int>(fixed), raw, 3));
    VX_CHECK(views(span<int, 3>(dyn), raw, 3));
    VX_CHECK(views(span<const int, 3>(fixed), raw, 3));

    span<int> target(dyn);
    target = span<int>(other);
    VX_CHECK(views(target, other, 2) && views(dyn, raw, 3));
}

VX_TEST_CASE(test_element_access_and_writes)
{
    int raw[3]{ 10, 20, 30 };
    const span<int> s(raw);

    VX_STATIC_CHECK(is_same<decltype(s.front()), int&>::value);
    VX_STATIC_CHECK(is_same<decltype(span<const int>(s)[0]), const int&>::value);
    VX_CHECK(&s.front() == raw && &s.back() == raw + 2 && &s[1] == raw + 1);
    VX_CHECK(&s.at(2).value() == raw + 2);
    VX_CHECK(!s.at(3).has_value());

    s.front() = 1;
    s[1] = 2;
    s.at(2).value() = 3;
    VX_CHECK(raw[0] == 1 && raw[1] == 2 && raw[2] == 3);
    VX_CHECK(s.size_bytes() == sizeof(raw));
}

VX_TEST_CASE(test_iterators)
{
    int raw[4]{ 1, 2, 3, 4 };
    const span<int> s(raw);

    VX_CHECK(s.end() - s.begin() == 4 && s.cend() - s.cbegin() == 4);
    for (int& v : s)
    {
        v *= 10;
    }
    VX_CHECK(raw[0] == 10 && raw[3] == 40);
    VX_CHECK(*s.rbegin() == 40 && *s.crbegin() == 40);
    VX_CHECK(s.rend() - s.rbegin() == 4 && s.crend() - s.crbegin() == 4);
    *s.rbegin() = 5;
    VX_CHECK(raw[3] == 5);

    // reverse iterators: distance and ordering run backwards through memory
    VX_CHECK(s.rend() - s.rbegin() == 4);
    VX_CHECK(s.rbegin() < s.rend() && s.rend() > s.rbegin());
    VX_CHECK(s.rbegin() <= s.rbegin() && s.rend() >= s.rbegin());
    VX_CHECK(!(s.rend() < s.rbegin()) && !(s.rbegin() > s.rend()));
    std::sort(s.rbegin(), s.rend()); // ascending in reverse is descending in memory
    VX_CHECK(std::is_sorted(s.begin(), s.end(), [](int x, int y) { return y < x; }));
}

VX_TEST_CASE(test_subviews)
{
    int raw[6]{ 0, 1, 2, 3, 4, 5 };
    const span<int> dyn(raw);
    const span<int, 6> fixed(raw);

    VX_STATIC_CHECK(is_same<decltype(dyn.first<2>()), span<int, 2>>::value);
    VX_STATIC_CHECK(is_same<decltype(dyn.last<2>()), span<int, 2>>::value);
    VX_STATIC_CHECK(is_same<decltype(fixed.subspan<2>()), span<int, 4>>::value);
    VX_STATIC_CHECK(is_same<decltype(dyn.subspan<2>()), span<int>>::value);
    VX_STATIC_CHECK(is_same<decltype(dyn.subspan<2, 3>()), span<int, 3>>::value);

    // every valid offset and count
    for (size_t off = 0; off <= 6; ++off)
    {
        VX_CHECK(views(dyn.first(off), raw, off));
        VX_CHECK(views(dyn.last(off), raw + 6 - off, off));
        VX_CHECK(views(dyn.subspan(off), raw + off, 6 - off));

        for (size_t n = 0; off + n <= 6; ++n)
        {
            VX_CHECK(views(dyn.subspan(off, n), raw + off, n));
            VX_CHECK(views(fixed.subspan(off, n), raw + off, n));
        }
    }

    VX_CHECK(views(fixed.first<0>(), raw, 0));
    VX_CHECK(views(fixed.first<6>(), raw, 6));
    VX_CHECK(views(fixed.last<2>(), raw + 4, 2));
    VX_CHECK(views(fixed.subspan<6>(), raw + 6, 0));
    VX_CHECK(views(dyn.subspan<1, 4>().subspan<1, 2>(), raw + 2, 2));
}

static constexpr int constexpr_values[4]{ 1, 2, 3, 4 };

VX_TEST_CASE(test_constexpr)
{
    constexpr span<const int> s(constexpr_values);
    VX_STATIC_CHECK(s.size() == 4 && s[2] == 3 && s.front() == 1 && s.back() == 4);
    VX_STATIC_CHECK(s.first(2).back() == 2 && s.last<2>()[0] == 3);
    VX_STATIC_CHECK(s.subspan(1, 2).size() == 2 && s.subspan<1>().front() == 2);
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
