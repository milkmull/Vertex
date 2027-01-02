#include <cstddef>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "vertex/base/utility.hpp"
#include "vertex_test/test.hpp"

// Mirrors the logic of VX_EXCHANGE_CONSTEXPR in the header: relaxed constexpr is only
// usable on C++14 (and MSVC 1915+), so the constexpr test is compiled conditionally.
#if defined(_MSC_VER) && !defined(__clang__)
    #if defined(_MSVC_LANG) && _MSVC_LANG >= 201402L && _MSC_VER >= 1915
        #define VX_TEST_EXCHANGE_IS_CONSTEXPR 1
    #endif
#elif __cplusplus >= 201402L
    #define VX_TEST_EXCHANGE_IS_CONSTEXPR 1
#endif

namespace {

//=============================================================================
// helpers
//=============================================================================

// Type with an ADL-findable swap.
namespace adl_test {

struct widget
{
    int v;
    int swaps;
};

void swap(widget& a, widget& b)
{
    std::swap(a.v, b.v);
    ++a.swaps;
    ++b.swaps;
}

} // namespace adl_test

// Overloads selected by tag type.
struct tagged
{
    int which;

    tagged(vx::in_place_t) : which(1)
    {}

    template <typename T>
    tagged(vx::in_place_type_t<T>) : which(2)
    {}

    template <std::size_t I>
    tagged(vx::in_place_index_t<I>) : which(3 + static_cast<int>(I))
    {}
};

struct const_overload
{
    int f()
    {
        return 1;
    }

    int f() const
    {
        return 2;
    }
};

template <typename... Ts>
int first_of(Ts&&... ts)
{
    return vx::extract_first(vx::forward<Ts>(ts)...);
}

#if defined(VX_TEST_EXCHANGE_IS_CONSTEXPR)

constexpr int constexpr_exchange_test()
{
    int a = 1;
    int old = vx::exchange(a, 2);
    return old * 10 + a;
}

#endif

constexpr int g_const_value = 3;

//=============================================================================
// SFINAE detection
//=============================================================================

template <typename...>
struct make_void
{
    using type = void;
};

// copy-list-initialization from {} fails if the default constructor is explicit
template <typename T>
void implicit_from_braces(T);

template <typename T, typename = void>
struct is_implicitly_default_constructible : std::false_type
{};

template <typename T>
struct is_implicitly_default_constructible<T, typename make_void<decltype(implicit_from_braces<T>({}))>::type> : std::true_type
{};

template <typename T, typename = void>
struct can_as_const : std::false_type
{};

template <typename T>
struct can_as_const<T, typename make_void<decltype(vx::as_const(std::declval<T>()))>::type> : std::true_type
{};

} // namespace

VX_DISABLE_USE_AFTER_MOVE_WARNING()

//=============================================================================
// forward / move / swap
//=============================================================================

VX_TEST_CASE(test_utility_move)
{
    VX_SECTION("types");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::move(std::declval<int&>())), int&&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::move(std::declval<const int&>())), const int&&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::move(std::declval<int>())), int&&>::value));
        VX_STATIC_CHECK(noexcept(vx::move(std::declval<int&>())));
    }

    VX_SECTION("moves a unique_ptr");
    {
        std::unique_ptr<int> a(new int(5));
        int* raw = a.get();
        std::unique_ptr<int> b = vx::move(a);
        VX_CHECK(a == nullptr);
        VX_CHECK(b.get() == raw);
    }

    VX_SECTION("moves a string");
    {
        std::string a(100, 'x');
        std::string b = vx::move(a);
        VX_CHECK(b.size() == 100);
    }
}

VX_TEST_CASE(test_utility_forward)
{
    VX_SECTION("types");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::forward<int>(std::declval<int&>())), int&&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::forward<int&>(std::declval<int&>())), int&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::forward<const int&>(std::declval<const int&>())), const int&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::forward<int>(std::declval<int&&>())), int&&>::value));
        VX_STATIC_CHECK(noexcept(vx::forward<int>(std::declval<int&>())));
    }

    VX_SECTION("preserves identity");
    {
        int x = 1;
        VX_CHECK(&vx::forward<int&>(x) == &x);
    }
}

VX_TEST_CASE(test_utility_swap)
{
    VX_SECTION("ints");
    {
        int a = 1;
        int b = 2;
        vx::swap(a, b);
        VX_CHECK(a == 2);
        VX_CHECK(b == 1);
    }

    VX_SECTION("strings");
    {
        std::string a = "a";
        std::string b = "b";
        vx::swap(a, b);
        VX_CHECK(a == "b");
        VX_CHECK(b == "a");
    }

    VX_SECTION("arrays");
    {
        int a[3] = { 1, 2, 3 };
        int b[3] = { 4, 5, 6 };
        vx::swap(a, b);
        VX_CHECK(a[0] == 4 && a[1] == 5 && a[2] == 6);
        VX_CHECK(b[0] == 1 && b[1] == 2 && b[2] == 3);
    }

    VX_SECTION("move-only");
    {
        std::unique_ptr<int> a(new int(1));
        std::unique_ptr<int> b(new int(2));
        vx::swap(a, b);
        VX_CHECK(*a == 2);
        VX_CHECK(*b == 1);
    }

    VX_SECTION("pair");
    {
        std::pair<int, char> a(1, 'a');
        std::pair<int, char> b(2, 'b');
        vx::swap(a, b);
        VX_CHECK(a.first == 2 && a.second == 'b');
        VX_CHECK(b.first == 1 && b.second == 'a');
    }

    VX_SECTION("using vx::swap still finds ADL overloads");
    {
        using vx::swap;
        adl_test::widget a{ 1, 0 };
        adl_test::widget b{ 2, 0 };
        swap(a, b);
        VX_CHECK(a.v == 2);
        VX_CHECK(b.v == 1);
        VX_CHECK(a.swaps == 1);
        VX_CHECK(b.swaps == 1);
    }
}

//=============================================================================
// in_place tags
//=============================================================================

VX_TEST_CASE(test_in_place_tags_properties)
{
    VX_SECTION("in_place_t");
    {
        VX_STATIC_CHECK(std::is_empty<vx::in_place_t>::value);
        VX_STATIC_CHECK(std::is_default_constructible<vx::in_place_t>::value);
        VX_STATIC_CHECK(std::is_copy_constructible<vx::in_place_t>::value);
        VX_STATIC_CHECK(!is_implicitly_default_constructible<vx::in_place_t>::value);
    }

    VX_SECTION("in_place_type_t");
    {
        VX_STATIC_CHECK(std::is_empty<vx::in_place_type_t<int>>::value);
        VX_STATIC_CHECK(std::is_default_constructible<vx::in_place_type_t<int>>::value);
        VX_STATIC_CHECK(std::is_copy_constructible<vx::in_place_type_t<int>>::value);
        VX_STATIC_CHECK(!is_implicitly_default_constructible<vx::in_place_type_t<int>>::value);
    }

    VX_SECTION("in_place_index_t");
    {
        VX_STATIC_CHECK(std::is_empty<vx::in_place_index_t<0>>::value);
        VX_STATIC_CHECK(std::is_default_constructible<vx::in_place_index_t<0>>::value);
        VX_STATIC_CHECK(std::is_copy_constructible<vx::in_place_index_t<0>>::value);
        VX_STATIC_CHECK(!is_implicitly_default_constructible<vx::in_place_index_t<0>>::value);
    }

    VX_SECTION("distinct types");
    {
        VX_STATIC_CHECK((!std::is_same<vx::in_place_type_t<int>, vx::in_place_type_t<float>>::value));
        VX_STATIC_CHECK((!std::is_same<vx::in_place_index_t<0>, vx::in_place_index_t<1>>::value));
        VX_STATIC_CHECK((!std::is_same<vx::in_place_t, vx::in_place_type_t<int>>::value));
        VX_STATIC_CHECK((!std::is_convertible<vx::in_place_type_t<int>, vx::in_place_t>::value));
        VX_STATIC_CHECK((!std::is_convertible<vx::in_place_index_t<0>, vx::in_place_t>::value));
    }
}

VX_TEST_CASE(test_in_place_tags_overload_resolution)
{
    VX_CHECK(tagged(vx::in_place_t{}).which == 1);
    VX_CHECK(tagged(vx::in_place_type_t<int>{}).which == 2);
    VX_CHECK(tagged(vx::in_place_type_t<std::string>{}).which == 2);
    VX_CHECK(tagged(vx::in_place_index_t<0>{}).which == 3);
    VX_CHECK(tagged(vx::in_place_index_t<2>{}).which == 5);
}

//=============================================================================
// exchange
//=============================================================================

VX_TEST_CASE(test_exchange_basic)
{
    VX_SECTION("int");
    {
        int x = 1;
        int old = vx::exchange(x, 2);
        VX_CHECK(old == 1);
        VX_CHECK(x == 2);
    }

    VX_SECTION("returns by value");
    {
        int x = 1;
        VX_STATIC_CHECK((std::is_same<decltype(vx::exchange(x, 2)), int>::value));
        (void)x;
    }

    VX_SECTION("bool flag idiom");
    {
        bool flag = true;
        VX_CHECK(vx::exchange(flag, false) == true);
        VX_CHECK(flag == false);
        VX_CHECK(vx::exchange(flag, false) == false);
    }

    VX_SECTION("pointer reset");
    {
        int value = 5;
        int* p = &value;
        int* old = vx::exchange(p, nullptr);
        VX_CHECK(old == &value);
        VX_CHECK(p == nullptr);
    }

    VX_SECTION("exchange with itself");
    {
        int x = 7;
        VX_CHECK(vx::exchange(x, x) == 7);
        VX_CHECK(x == 7);
    }
}

VX_TEST_CASE(test_exchange_value_categories)
{
    VX_SECTION("lvalue new value is copied, not consumed");
    {
        std::string a = "old";
        std::string b = "new";
        std::string old = vx::exchange(a, b);
        VX_CHECK(old == "old");
        VX_CHECK(a == "new");
        VX_CHECK(b == "new");
    }

    VX_SECTION("rvalue new value");
    {
        std::string a = "old";
        std::string old = vx::exchange(a, std::string("new"));
        VX_CHECK(old == "old");
        VX_CHECK(a == "new");
    }

    VX_SECTION("moved lvalue new value is consumed");
    {
        std::string a(100, 'a');
        std::string b(100, 'b');
        std::string old = vx::exchange(a, vx::move(b));
        VX_CHECK(old == std::string(100, 'a'));
        VX_CHECK(a == std::string(100, 'b'));
    }

    VX_SECTION("old value is moved out (move-only)");
    {
        std::unique_ptr<int> p(new int(1));
        int* raw = p.get();
        std::unique_ptr<int> old = vx::exchange(p, std::unique_ptr<int>(new int(2)));
        VX_CHECK(old.get() == raw);
        VX_CHECK(*old == 1);
        VX_CHECK(*p == 2);
    }

    VX_SECTION("move-only reset to nullptr");
    {
        std::unique_ptr<int> p(new int(1));
        std::unique_ptr<int> old = vx::exchange(p, nullptr);
        VX_CHECK(*old == 1);
        VX_CHECK(p == nullptr);
    }
}

VX_TEST_CASE(test_exchange_distinct_new_type)
{
    VX_SECTION("string from const char*");
    {
        std::string s = "old";
        std::string old = vx::exchange(s, "new");
        VX_CHECK(old == "old");
        VX_CHECK(s == "new");
    }

    VX_SECTION("double from int");
    {
        double d = 1.5;
        double old = vx::exchange(d, 2);
        VX_CHECK(old == 1.5);
        VX_CHECK(d == 2.0);
    }

    VX_SECTION("shared_ptr from unique_ptr");
    {
        std::shared_ptr<int> sp(new int(1));
        std::shared_ptr<int> old = vx::exchange(sp, std::unique_ptr<int>(new int(2)));
        VX_CHECK(*old == 1);
        VX_CHECK(*sp == 2);
    }
}

VX_TEST_CASE(test_exchange_braced_init)
{
    // U defaults to T, so `{}` can be used as the new value.
    VX_SECTION("int");
    {
        int x = 5;
        VX_CHECK(vx::exchange(x, {}) == 5);
        VX_CHECK(x == 0);
    }

    VX_SECTION("string");
    {
        std::string s = "abc";
        std::string old = vx::exchange(s, {});
        VX_CHECK(old == "abc");
        VX_CHECK(s.empty());
    }
}

#if defined(VX_TEST_EXCHANGE_IS_CONSTEXPR)

VX_TEST_CASE(test_exchange_constexpr)
{
    VX_STATIC_CHECK(constexpr_exchange_test() == 12);
}

#endif

//=============================================================================
// as_const
//=============================================================================

VX_TEST_CASE(test_as_const)
{
    VX_SECTION("adds const, same object");
    {
        int x = 1;
        const int& r = vx::as_const(x);
        VX_CHECK(&r == &x);
        VX_STATIC_CHECK((std::is_same<decltype(vx::as_const(x)), const int&>::value));
    }

    VX_SECTION("already const");
    {
        const int x = 1;
        VX_CHECK(&vx::as_const(x) == &x);
        VX_STATIC_CHECK((std::is_same<decltype(vx::as_const(x)), const int&>::value));
    }

    VX_SECTION("selects the const overload");
    {
        const_overload o;
        VX_CHECK(o.f() == 1);
        VX_CHECK(vx::as_const(o).f() == 2);
    }

    VX_SECTION("noexcept");
    {
        int x = 0;
        VX_STATIC_CHECK(noexcept(vx::as_const(x)));
    }

    VX_SECTION("constexpr");
    {
        VX_STATIC_CHECK(vx::as_const(g_const_value) == 3);
        constexpr const int& r = vx::as_const(g_const_value);
        VX_CHECK(&r == &g_const_value);
    }
}

VX_TEST_CASE(test_as_const_rejects_rvalues)
{
    VX_STATIC_CHECK((can_as_const<int&>::value));
    VX_STATIC_CHECK((can_as_const<const int&>::value));

    VX_STATIC_CHECK((!can_as_const<int>::value));
    VX_STATIC_CHECK((!can_as_const<int&&>::value));
    VX_STATIC_CHECK((!can_as_const<const int>::value));
    VX_STATIC_CHECK((!can_as_const<const int&&>::value));
    VX_STATIC_CHECK((!can_as_const<std::string>::value));
}

//=============================================================================
// extract_first
//=============================================================================

VX_TEST_CASE(test_extract_first_values)
{
    VX_CHECK(vx::extract_first(1) == 1);
    VX_CHECK(vx::extract_first(1, 2, 3) == 1);
    VX_CHECK(vx::extract_first('a', 2, "three", 4.0) == 'a');

    VX_SECTION("pack expansion through forwarding");
    {
        VX_CHECK(first_of(7) == 7);
        VX_CHECK(first_of(7, 8, 9) == 7);
    }

    VX_SECTION("constexpr");
    {
        VX_STATIC_CHECK(vx::extract_first(4, 5, 6) == 4);
    }
}

VX_TEST_CASE(test_extract_first_value_categories)
{
    int a = 1;
    const int c = 2;

    VX_SECTION("lvalue is returned as the same object");
    {
        VX_CHECK(&vx::extract_first(a, 9) == &a);
        VX_STATIC_CHECK((std::is_same<decltype(vx::extract_first(a, 9)), int&>::value));
    }

    VX_SECTION("const lvalue");
    {
        VX_CHECK(&vx::extract_first(c, 9) == &c);
        VX_STATIC_CHECK((std::is_same<decltype(vx::extract_first(c, 9)), const int&>::value));
    }

    VX_SECTION("rvalue");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::extract_first(1, 9)), int&&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::extract_first(vx::move(a), 9)), int&&>::value));
    }

    VX_SECTION("lvalue can be modified through the result");
    {
        vx::extract_first(a, 9) = 42;
        VX_CHECK(a == 42);
    }
}

VX_TEST_CASE(test_extract_first_discards_rest)
{
    VX_SECTION("remaining arguments are not consumed");
    {
        std::unique_ptr<int> p(new int(5));
        VX_CHECK(vx::extract_first(1, vx::move(p)) == 1);
        VX_CHECK(p != nullptr); // only bound to a reference, never moved from
    }

    VX_SECTION("move-only first argument");
    {
        std::unique_ptr<int> p(new int(5));
        int* raw = p.get();
        // named arguments: GCC warns about a dangling reference with temporaries
        const int x = 1;
        const int y = 2;
        std::unique_ptr<int>&& r = vx::extract_first(vx::move(p), x, y);
        VX_CHECK(p.get() == raw); // still not moved until the caller does so
        std::unique_ptr<int> q = vx::move(r);
        VX_CHECK(q.get() == raw);
    }

    VX_SECTION("heterogeneous rest, including types without conversions");
    {
        struct non_copyable
        {
            non_copyable() = default;
            non_copyable(const non_copyable&) = delete;
        };

        non_copyable nc;
        VX_CHECK(vx::extract_first(3, nc, "text", 1.5) == 3);
    }

    VX_SECTION("noexcept");
    {
        VX_STATIC_CHECK(noexcept(vx::extract_first(1)));
        VX_STATIC_CHECK(noexcept(vx::extract_first(1, 2, 3)));
    }
}

VX_WARNING_POP()

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
