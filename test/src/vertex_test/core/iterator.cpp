#include <algorithm>
#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <memory>
#include <numeric>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__has_include)
    #if __has_include(<version>)
        #include <version> // __cpp_lib_concepts
    #endif
#endif

#include "vertex/base/type_traits.hpp"
#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/traits/is_character_iterator.hpp"
#include "vertex/core/traits/range_traits.hpp"
#include "vertex_test/test.hpp"

namespace {

//=============================================================================
// helpers
//=============================================================================

// operator& is hijacked: iterators must use addressof to form pointers.
struct evil_elem
{
    int value;

    evil_elem* operator&()
    {
        return nullptr;
    }

    const evil_elem* operator&() const
    {
        return nullptr;
    }
};

// Container whose operator& is hijacked: back_insert_iterator must use addressof.
struct evil_container
{
    using value_type = int;

    std::vector<int> items;

    void push_back(const int& v)
    {
        items.push_back(v);
    }

    void push_back(int&& v)
    {
        items.push_back(v);
    }

    evil_container* operator&()
    {
        return nullptr;
    }
};

// Counts which push_back overload was used.
struct counting_container
{
    using value_type = std::string;

    int copies = 0;
    int moves = 0;
    std::vector<std::string> items;

    void push_back(const std::string& s)
    {
        ++copies;
        items.push_back(s);
    }

    void push_back(std::string&& s)
    {
        ++moves;
        items.push_back(std::move(s));
    }
};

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

std::vector<std::unique_ptr<int>> make_unique_vector(int count)
{
    std::vector<std::unique_ptr<int>> v;
    for (int i = 0; i < count; ++i)
    {
        v.push_back(std::unique_ptr<int>(new int(i)));
    }
    return v;
}

// traits helpers

enum E : unsigned char
{
    E_a,
    E_b
};

struct Incomplete; // intentionally never defined in this TU

struct Empty
{};
struct Trivial
{
    int a;
    int b;
};
struct HasMembers
{
    int m;
};

using fn_t = void();

// Independent type-equality helper so vx::is_same can be tested on its own.
template <typename A, typename B>
struct test_same
{
    static constexpr bool value = false;
};
template <typename A>
struct test_same<A, A>
{
    static constexpr bool value = true;
};

#define SAME(...) VX_STATIC_CHECK(test_same<__VA_ARGS__>::value)

// Check `trait<T>::value`.
#define YES(trait, ...) \
    VX_STATIC_CHECK(vx::traits::trait<__VA_ARGS__>::value)
#define NO(trait, ...) \
    VX_STATIC_CHECK(!vx::traits::trait<__VA_ARGS__>::value)

// --- container / iterator / value_type fixtures ---

struct MemberRange
{
    int* begin();
    int* end();
};
struct ConstOnlyRange
{
    const int* begin() const;
    const int* end() const;
};
struct OnlyBegin
{
    int* begin();
};
struct VoidPtrRange // elements can't be dereferenced
{
    void* begin();
    void* end();
};
struct NoIncIter
{
    int& operator*() const;
};
struct NoIncRange // iterator has no operator++
{
    NoIncIter begin();
    NoIncIter end();
};

// found only through ADL
struct AdlRange
{};
VX_WARNING_PUSH()
VX_WARNING_DISABLE_GCC_CLANG("-Wunused-function")
VX_WARNING_DISABLE_CLANG("-Wunneeded-internal-declaration")
int* begin(AdlRange&);
int* end(AdlRange&);
VX_WARNING_POP()

struct MyFwdIter
{
    using iterator_category = std::forward_iterator_tag;
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using pointer = int*;
    using reference = int&;
};

struct WithValueType
{
    using value_type = long;
};
struct WithConstValueType
{
    using value_type = const int;
};

struct NoCmpIter // iterator with no operator!=
{
    int& operator*() const;
    NoCmpIter& operator++();
};
struct NoCmpRange
{
    NoCmpIter begin();
    NoCmpIter end();
};

struct Sentinel
{};
VX_WARNING_PUSH()
VX_WARNING_DISABLE_GCC_CLANG("-Wunused-function")
VX_WARNING_DISABLE_CLANG("-Wunneeded-internal-declaration")
bool operator!=(int*, Sentinel);
VX_WARNING_POP()
struct SentinelRange // begin() and end() return different types
{
    int* begin();
    Sentinel end();
};

struct OptInIter // opted in to is_contiguous_iterator below
{
    using iterator_category = std::random_access_iterator_tag;
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using pointer = int*;
    using reference = int&;
};

} // namespace

namespace vx {
namespace traits {

template <>
struct is_contiguous_iterator<OptInIter> : true_type
{};

} // namespace traits
} // namespace vx

//=============================================================================
// reverse_iterator: types / construction
//=============================================================================

VX_TEST_CASE(test_reverse_iterator_types)
{
    VX_SECTION("pointer");
    {
        using R = vx::reverse_iterator<int*>;
        VX_STATIC_CHECK((std::is_same<R::iterator_type, int*>::value));
        VX_STATIC_CHECK((std::is_same<R::value_type, int>::value));
        VX_STATIC_CHECK((std::is_same<R::difference_type, std::ptrdiff_t>::value));
        VX_STATIC_CHECK((std::is_same<R::pointer, int*>::value));
        VX_STATIC_CHECK((std::is_same<R::reference, int&>::value));
        VX_STATIC_CHECK((std::is_same<R::iterator_category, std::random_access_iterator_tag>::value));
    }

    VX_SECTION("pointer to const");
    {
        using R = vx::reverse_iterator<const int*>;
        VX_STATIC_CHECK((std::is_same<R::value_type, int>::value));
        VX_STATIC_CHECK((std::is_same<R::pointer, const int*>::value));
        VX_STATIC_CHECK((std::is_same<R::reference, const int&>::value));
    }

    VX_SECTION("category follows the underlying iterator");
    {
        using list_it = std::list<int>::iterator;
        VX_STATIC_CHECK(
            (std::is_same<vx::reverse_iterator<list_it>::iterator_category, std::bidirectional_iterator_tag>::value));
        VX_STATIC_CHECK((std::is_same<vx::reverse_iterator<std::vector<int>::iterator>::iterator_category,
            std::random_access_iterator_tag>::value));
    }

    VX_SECTION("usable through std::iterator_traits");
    {
        using R = vx::reverse_iterator<int*>;
        VX_STATIC_CHECK((std::is_same<std::iterator_traits<R>::value_type, int>::value));
        VX_STATIC_CHECK((std::is_same<std::iterator_traits<R>::reference, int&>::value));
    }
}

VX_TEST_CASE(test_reverse_iterator_construction)
{
    int arr[3] = { 1, 2, 3 };

    VX_SECTION("default constructed is value-initialized");
    {
        vx::reverse_iterator<int*> r;
        VX_CHECK(r.base() == nullptr);
        VX_CHECK(vx::reverse_iterator<int*>().base() == nullptr);
    }

    VX_SECTION("explicit from iterator");
    {
        vx::reverse_iterator<int*> r(arr + 3);
        VX_CHECK(r.base() == arr + 3);
        VX_STATIC_CHECK((std::is_constructible<vx::reverse_iterator<int*>, int*>::value));
        VX_STATIC_CHECK((!std::is_convertible<int*, vx::reverse_iterator<int*>>::value));
    }

    VX_SECTION("converting from a compatible reverse_iterator");
    {
        vx::reverse_iterator<int*> r(arr + 3);
        vx::reverse_iterator<const int*> cr = r;
        VX_CHECK(cr.base() == arr + 3);
        VX_STATIC_CHECK((std::is_convertible<vx::reverse_iterator<int*>, vx::reverse_iterator<const int*>>::value));
    }

    VX_SECTION("conversions are constrained to compatible iterators");
    {
        using R = vx::reverse_iterator<int*>;
        using CR = vx::reverse_iterator<const int*>;

        VX_STATIC_CHECK((std::is_convertible<R, CR>::value));
        VX_STATIC_CHECK((std::is_assignable<CR&, R>::value));

        // const -> non-const must be rejected
        VX_STATIC_CHECK((!std::is_convertible<CR, R>::value));
        VX_STATIC_CHECK((!std::is_constructible<R, CR>::value));
        VX_STATIC_CHECK((!std::is_assignable<R&, CR>::value));

        // unrelated iterator types must be rejected
        VX_STATIC_CHECK((!std::is_constructible<R, vx::reverse_iterator<std::string*>>::value));
        VX_STATIC_CHECK((!std::is_assignable<R&, vx::reverse_iterator<std::string*>>::value));
    }

    VX_SECTION("converting assignment");
    {
        vx::reverse_iterator<int*> r(arr + 2);
        vx::reverse_iterator<const int*> cr;
        cr = r;
        VX_CHECK(cr.base() == arr + 2);
    }

    VX_SECTION("copy");
    {
        vx::reverse_iterator<int*> r(arr + 3);
        vx::reverse_iterator<int*> copy(r);
        VX_CHECK(copy.base() == r.base());
        vx::reverse_iterator<int*> assigned;
        assigned = r;
        VX_CHECK(assigned.base() == r.base());
    }

    VX_SECTION("make_reverse_iterator");
    {
        auto r = vx::make_reverse_iterator(arr + 3);
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reverse_iterator<int*>>::value));
        VX_CHECK(r.base() == arr + 3);
    }
}

//=============================================================================
// reverse_iterator: access / arithmetic
//=============================================================================

VX_TEST_CASE(test_reverse_iterator_dereference)
{
    VX_SECTION("dereferences the element before base");
    {
        int arr[5] = { 10, 11, 12, 13, 14 };
        vx::reverse_iterator<int*> r(arr + 5);

        VX_CHECK(*r == 14);
        VX_CHECK(&*r == &arr[4]);
    }

    VX_SECTION("writes through the reference");
    {
        int arr[5] = { 10, 11, 12, 13, 14 };
        vx::reverse_iterator<int*> r(arr + 5);

        *r = 99;
        VX_CHECK(arr[4] == 99);
    }

    VX_SECTION("const iterator object");
    {
        int arr[5] = { 10, 11, 12, 13, 14 };
        const vx::reverse_iterator<int*> cr(arr + 3);

        VX_CHECK(*cr == 12);
    }

    VX_SECTION("operator[]");
    {
        int arr[5] = { 10, 11, 12, 13, 14 };
        vx::reverse_iterator<int*> r(arr + 5);

        VX_CHECK(r[0] == 14);
        VX_CHECK(r[1] == 13);
        VX_CHECK(r[4] == 10);
        r[2] = 77;
        VX_CHECK(arr[2] == 77);
    }

    VX_SECTION("dereference does not move the iterator");
    {
        int arr[5] = { 10, 11, 12, 13, 14 };
        vx::reverse_iterator<int*> r(arr + 5);

        (void)*r;
        VX_CHECK(r.base() == arr + 5);
    }
}

VX_TEST_CASE(test_reverse_iterator_arrow)
{
    VX_SECTION("class type");
    {
        std::string strs[2] = { "ab", "cde" };
        vx::reverse_iterator<std::string*> r(strs + 2);
        VX_CHECK(r->size() == 3);
        ++r;
        VX_CHECK(r->size() == 2);
    }

    VX_SECTION("uses addressof, not operator&");
    {
        evil_elem arr[3] = { { 1 }, { 2 }, { 3 } };
        vx::reverse_iterator<evil_elem*> r(arr + 3);
        VX_CHECK(&arr[2] == nullptr); // sanity: operator& is hijacked
        VX_CHECK(static_cast<void*>(&r->value) == static_cast<void*>(&arr[2].value));
        VX_CHECK(r->value == 3);
        ++r;
        VX_CHECK(r->value == 2);
    }

    VX_SECTION("pointer-to-const");
    {
        const std::string strs[1] = { "xyz" };
        vx::reverse_iterator<const std::string*> r(strs + 1);
        VX_CHECK(r->size() == 3);
    }
}

VX_TEST_CASE(test_reverse_iterator_increment_decrement)
{
    VX_SECTION("pre-increment moves the base backwards");
    {
        int arr[4] = { 0, 1, 2, 3 };
        vx::reverse_iterator<int*> r(arr + 4);

        auto& ref = ++r;
        VX_CHECK(&ref == &r);
        VX_CHECK(r.base() == arr + 3);
        VX_CHECK(*r == 2);
    }

    VX_SECTION("post-increment returns the old position");
    {
        int arr[4] = { 0, 1, 2, 3 };
        vx::reverse_iterator<int*> r(arr + 4);

        auto old = r++;
        VX_CHECK(old.base() == arr + 4);
        VX_CHECK(*old == 3);
        VX_CHECK(r.base() == arr + 3);
    }

    VX_SECTION("pre-decrement moves the base forwards");
    {
        int arr[4] = { 0, 1, 2, 3 };
        vx::reverse_iterator<int*> r(arr + 4);

        ++r;
        ++r;
        VX_CHECK(r.base() == arr + 2);

        auto& ref = --r;
        VX_CHECK(&ref == &r);
        VX_CHECK(r.base() == arr + 3);
    }

    VX_SECTION("post-decrement returns the old position");
    {
        int arr[4] = { 0, 1, 2, 3 };
        vx::reverse_iterator<int*> r(arr + 4);

        ++r;
        auto old = r--;
        VX_CHECK(old.base() == arr + 3);
        VX_CHECK(r.base() == arr + 4);
    }

    VX_SECTION("visits the elements in reverse order");
    {
        int arr[4] = { 0, 1, 2, 3 };
        int seen[4];
        int i = 0;
        for (vx::reverse_iterator<int*> it(arr + 4), end(arr); it != end; ++it)
        {
            seen[i++] = *it;
        }
        VX_CHECK(i == 4);
        VX_CHECK(seen[0] == 3 && seen[1] == 2 && seen[2] == 1 && seen[3] == 0);
    }
}

VX_TEST_CASE(test_reverse_iterator_random_access_arithmetic)
{
    VX_SECTION("operator+ / operator-");
    {
        int arr[6] = { 0, 1, 2, 3, 4, 5 };
        vx::reverse_iterator<int*> r(arr + 6);

        VX_CHECK((r + 2).base() == arr + 4);
        VX_CHECK(*(r + 2) == 3);
        VX_CHECK((r + 5).base() == arr + 1);
        VX_CHECK(((r + 3) - 2).base() == arr + 5);
        VX_CHECK((r - 0).base() == r.base());
        VX_CHECK((r + 0).base() == r.base());
    }

    VX_SECTION("operator+ is not modifying");
    {
        int arr[6] = { 0, 1, 2, 3, 4, 5 };
        vx::reverse_iterator<int*> r(arr + 6);

        auto moved = r + 3;
        (void)moved;
        VX_CHECK(r.base() == arr + 6);
    }

    VX_SECTION("n + it");
    {
        int arr[6] = { 0, 1, 2, 3, 4, 5 };
        vx::reverse_iterator<int*> r(arr + 6);

        auto moved = 2 + r;
        VX_STATIC_CHECK((std::is_same<decltype(moved), vx::reverse_iterator<int*>>::value));
        VX_CHECK(moved.base() == arr + 4);
        VX_CHECK(*moved == 3);
    }

    VX_SECTION("compound assignment");
    {
        int arr[6] = { 0, 1, 2, 3, 4, 5 };
        vx::reverse_iterator<int*> r(arr + 6);

        auto& a = (r += 3);
        VX_CHECK(&a == &r);
        VX_CHECK(r.base() == arr + 3);

        auto& b = (r -= 2);
        VX_CHECK(&b == &r);
        VX_CHECK(r.base() == arr + 5);
    }

    VX_SECTION("negative offsets");
    {
        int arr[6] = { 0, 1, 2, 3, 4, 5 };
        vx::reverse_iterator<int*> r(arr + 6);

        r += 4;
        VX_CHECK(r.base() == arr + 2);
        VX_CHECK((r + (-2)).base() == arr + 4);
        VX_CHECK((r - (-1)).base() == arr + 1);
    }

    VX_SECTION("difference swaps the operands");
    {
        int arr[6] = { 0, 1, 2, 3, 4, 5 };
        vx::reverse_iterator<int*> rbegin(arr + 6);
        vx::reverse_iterator<int*> rend(arr);

        VX_CHECK(rend - rbegin == 6);
        VX_CHECK(rbegin - rend == -6);
        VX_CHECK(rbegin - rbegin == 0);
        VX_CHECK((rbegin + 2) - rbegin == 2);
        VX_STATIC_CHECK((std::is_same<decltype(rend - rbegin), std::ptrdiff_t>::value));
    }

    VX_SECTION("indexing agrees with addition");
    {
        int arr[6] = { 0, 1, 2, 3, 4, 5 };
        vx::reverse_iterator<int*> r(arr + 6);

        for (int i = 0; i < 6; ++i)
        {
            VX_SOFT_CHECK(r[i] == *(r + i));
            VX_SOFT_CHECK(r[i] == arr[5 - i]);
        }
    }
}

VX_TEST_CASE(test_reverse_iterator_comparisons)
{
    int arr[4] = { 0, 1, 2, 3 };
    vx::reverse_iterator<int*> first(arr + 4); // rbegin
    vx::reverse_iterator<int*> second(arr + 3);
    vx::reverse_iterator<int*> same(arr + 4);

    VX_SECTION("equality");
    {
        VX_CHECK(first == same);
        VX_CHECK(!(first != same));
        VX_CHECK(first != second);
        VX_CHECK(!(first == second));
    }

    VX_SECTION("ordering is reversed relative to the base iterators");
    {
        VX_CHECK(first < second);
        VX_CHECK(!(second < first));
        VX_CHECK(second > first);
        VX_CHECK(!(first > second));
        VX_CHECK(first <= second);
        VX_CHECK(first <= same);
        VX_CHECK(second >= first);
        VX_CHECK(first >= same);
        VX_CHECK(!(second <= first));
        VX_CHECK(!(first >= second));
        VX_CHECK(!(first < same));
        VX_CHECK(!(first > same));
    }

    VX_SECTION("comparing iterator and const_iterator wrappers");
    {
        vx::reverse_iterator<const int*> cfirst(arr + 4);
        vx::reverse_iterator<const int*> csecond(arr + 3);

        VX_CHECK(first == cfirst);
        VX_CHECK(cfirst == first);
        VX_CHECK(second != cfirst);
        VX_CHECK(first < csecond);
        VX_CHECK(csecond > first);
        VX_CHECK(first <= cfirst);
        VX_CHECK(cfirst >= first);
        VX_CHECK(csecond - first == 1);
    }

    VX_SECTION("return type is bool");
    {
        VX_STATIC_CHECK((std::is_same<decltype(first == second), bool>::value));
        VX_STATIC_CHECK((std::is_same<decltype(first < second), bool>::value));
    }
}

VX_TEST_CASE(test_reverse_iterator_of_reverse_iterator)
{
    int arr[3] = { 1, 2, 3 };
    auto r = vx::make_reverse_iterator(arr + 3);
    auto rr = vx::make_reverse_iterator(r);

    VX_STATIC_CHECK((std::is_same<decltype(rr), vx::reverse_iterator<vx::reverse_iterator<int*>>>::value));

    // reversing twice restores forward order
    VX_CHECK(rr.base().base() == arr + 3);

    auto start = vx::make_reverse_iterator(vx::make_reverse_iterator(arr));
    VX_CHECK(*start == 1);
    ++start;
    VX_CHECK(*start == 2);
    ++start;
    VX_CHECK(*start == 3);
}

VX_TEST_CASE(test_reverse_iterator_noexcept)
{
    using R = vx::reverse_iterator<int*>;

    VX_STATIC_CHECK(std::is_nothrow_default_constructible<R>::value);
    VX_STATIC_CHECK((std::is_nothrow_constructible<R, int*>::value));
    VX_STATIC_CHECK((std::is_nothrow_constructible<vx::reverse_iterator<const int*>, const R&>::value));
    VX_STATIC_CHECK(noexcept(vx::make_reverse_iterator(std::declval<int*>())));

    VX_STATIC_CHECK(noexcept(std::declval<const R&>().base()));
    VX_STATIC_CHECK(noexcept(++std::declval<R&>()));
    VX_STATIC_CHECK(noexcept(std::declval<R&>()++));
    VX_STATIC_CHECK(noexcept(--std::declval<R&>()));
    VX_STATIC_CHECK(noexcept(std::declval<R&>()--));
    VX_STATIC_CHECK(noexcept(std::declval<const R&>() + 1));
    VX_STATIC_CHECK(noexcept(std::declval<const R&>() - 1));
    VX_STATIC_CHECK(noexcept(std::declval<R&>() += 1));
    VX_STATIC_CHECK(noexcept(std::declval<R&>() -= 1));
    VX_STATIC_CHECK(noexcept(1 + std::declval<const R&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const R&>() - std::declval<const R&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const R&>() == std::declval<const R&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const R&>() != std::declval<const R&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const R&>() < std::declval<const R&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const R&>() >= std::declval<const R&>()));
}

//=============================================================================
// reverse_iterator with containers and algorithms
//=============================================================================

VX_TEST_CASE(test_reverse_iterator_with_containers)
{
    VX_SECTION("vector");
    {
        std::vector<int> v = { 1, 2, 3, 4 };
        auto rbegin = vx::make_reverse_iterator(v.end());
        auto rend = vx::make_reverse_iterator(v.begin());

        std::vector<int> out;
        for (auto it = rbegin; it != rend; ++it)
        {
            out.push_back(*it);
        }

        VX_CHECK(out.size() == 4);
        VX_CHECK(out[0] == 4 && out[1] == 3 && out[2] == 2 && out[3] == 1);
    }

    VX_SECTION("bidirectional (list)");
    {
        std::list<int> l = { 1, 2, 3 };
        auto rbegin = vx::make_reverse_iterator(l.end());
        auto rend = vx::make_reverse_iterator(l.begin());

        auto it = rbegin;
        VX_CHECK(*it == 3);
        ++it;
        VX_CHECK(*it == 2);
        ++it;
        VX_CHECK(*it == 1);
        ++it;
        VX_CHECK(it == rend);
        --it;
        VX_CHECK(*it == 1);
    }

    VX_SECTION("string");
    {
        std::string s = "abc";
        std::string reversed(vx::make_reverse_iterator(s.end()), vx::make_reverse_iterator(s.begin()));
        VX_CHECK(reversed == "cba");
    }

    VX_SECTION("modifying through the reverse iterator");
    {
        std::vector<int> v = { 1, 2, 3 };
        *vx::make_reverse_iterator(v.end()) = 30;
        VX_CHECK(v[2] == 30);
    }

    VX_SECTION("vector of strings and operator->");
    {
        std::vector<std::string> v = { "a", "bbb" };
        auto r = vx::make_reverse_iterator(v.end());
        VX_CHECK(r->size() == 3);
    }
}

VX_TEST_CASE(test_reverse_iterator_with_algorithms)
{
    VX_SECTION("std::copy into a vector");
    {
        const std::vector<int> v = { 1, 2, 3, 4, 5 };
        std::vector<int> out(v.size());
        std::copy(vx::make_reverse_iterator(v.end()), vx::make_reverse_iterator(v.begin()), out.begin());
        VX_CHECK(out[0] == 5 && out[1] == 4 && out[2] == 3 && out[3] == 2 && out[4] == 1);
    }

    VX_SECTION("std::distance");
    {
        const std::vector<int> v = { 1, 2, 3, 4, 5 };
        VX_CHECK(std::distance(vx::make_reverse_iterator(v.end()), vx::make_reverse_iterator(v.begin())) == 5);

        const std::list<int> l = { 1, 2, 3 };
        VX_CHECK(std::distance(vx::make_reverse_iterator(l.end()), vx::make_reverse_iterator(l.begin())) == 3);
    }

    VX_SECTION("std::equal against a palindrome check");
    {
        const std::string s = "racecar";
        VX_CHECK(std::equal(s.begin(), s.end(), vx::make_reverse_iterator(s.end())));

        const std::string t = "racecars";
        VX_CHECK(!std::equal(t.begin(), t.end(), vx::make_reverse_iterator(t.end())));
    }

    VX_SECTION("std::find / std::count");
    {
        const std::vector<int> v = { 1, 2, 3, 2, 1 };
        auto rbegin = vx::make_reverse_iterator(v.end());
        auto rend = vx::make_reverse_iterator(v.begin());

        auto found = std::find(rbegin, rend, 2);
        VX_CHECK(found - rbegin == 1); // second-to-last element
        VX_CHECK(found.base() == v.begin() + 4);
        VX_CHECK(std::count(rbegin, rend, 1) == 2);
    }

    VX_SECTION("std::sort on a reversed range sorts the container descending");
    {
        std::vector<int> v = { 3, 1, 4, 1, 5, 9, 2, 6 };
        std::sort(vx::make_reverse_iterator(v.end()), vx::make_reverse_iterator(v.begin()));
        VX_CHECK(std::is_sorted(v.begin(), v.end(), std::greater<int>()));
        VX_CHECK(v.front() == 9);
        VX_CHECK(v.back() == 1);
    }

    VX_SECTION("std::reverse on a reversed range restores the order");
    {
        std::vector<int> v = { 1, 2, 3, 4 };
        std::reverse(vx::make_reverse_iterator(v.end()), vx::make_reverse_iterator(v.begin()));
        VX_CHECK(v[0] == 4 && v[1] == 3 && v[2] == 2 && v[3] == 1);
    }
}

//=============================================================================
// back_insert_iterator
//=============================================================================

VX_TEST_CASE(test_back_insert_iterator_types)
{
    using BI = vx::back_insert_iterator<std::vector<int>>;

    VX_STATIC_CHECK((std::is_same<BI::iterator_category, std::output_iterator_tag>::value));
    VX_STATIC_CHECK((std::is_same<BI::value_type, void>::value));
    VX_STATIC_CHECK((std::is_same<BI::pointer, void>::value));
    VX_STATIC_CHECK((std::is_same<BI::reference, void>::value));
    VX_STATIC_CHECK((std::is_same<BI::difference_type, std::ptrdiff_t>::value));
    VX_STATIC_CHECK((std::is_same<BI::container_type, std::vector<int>>::value));

    VX_STATIC_CHECK((std::is_constructible<BI, std::vector<int>&>::value));
    VX_STATIC_CHECK((!std::is_convertible<std::vector<int>&, BI>::value)); // explicit
    VX_STATIC_CHECK(!std::is_default_constructible<BI>::value);
    VX_STATIC_CHECK(std::is_copy_constructible<BI>::value);
    VX_STATIC_CHECK(std::is_copy_assignable<BI>::value);
    VX_STATIC_CHECK(sizeof(BI) == sizeof(void*));
}

VX_TEST_CASE(test_back_inserter_basic)
{
    VX_SECTION("function returns the matching iterator type");
    {
        std::vector<int> v;
        auto it = vx::back_inserter(v);
        VX_STATIC_CHECK((std::is_same<decltype(it), vx::back_insert_iterator<std::vector<int>>>::value));
    }

    VX_SECTION("assignment appends");
    {
        std::vector<int> v;
        auto it = vx::back_inserter(v);
        *it = 1;
        *it = 2;
        *it = 3;
        VX_CHECK(v.size() == 3);
        VX_CHECK(v[0] == 1 && v[1] == 2 && v[2] == 3);
    }

    VX_SECTION("increment and dereference are no-ops");
    {
        std::vector<int> v;
        auto it = vx::back_inserter(v);
        ++it;
        it++;
        (void)*it;
        VX_CHECK(v.empty());
    }

    VX_SECTION("dereference and increment return the iterator itself");
    {
        std::vector<int> v;
        auto it = vx::back_inserter(v);
        VX_CHECK(&*it == &it);
        VX_CHECK(&++it == &it);
    }

    VX_SECTION("typical *it++ = value pattern");
    {
        std::vector<int> v;
        auto it = vx::back_inserter(v);
        *it++ = 10;
        *it++ = 20;
        VX_CHECK(v.size() == 2);
        VX_CHECK(v[0] == 10 && v[1] == 20);
    }

    VX_SECTION("assignment returns the iterator, so it can be chained");
    {
        std::vector<int> v;
        auto it = vx::back_inserter(v);
        (it = 1) = 2;
        VX_CHECK(v.size() == 2);
        VX_CHECK(v[0] == 1 && v[1] == 2);
    }

    VX_SECTION("copies share the same container");
    {
        std::vector<int> v;
        auto it = vx::back_inserter(v);
        auto copy = it;
        auto old = it++;
        *copy = 1;
        *old = 2;
        *it = 3;
        VX_CHECK(v.size() == 3);
        VX_CHECK(v[0] == 1 && v[1] == 2 && v[2] == 3);
    }

    VX_SECTION("copy-assigned iterator targets the other container");
    {
        std::vector<int> a;
        std::vector<int> b;
        auto ia = vx::back_inserter(a);
        auto ib = vx::back_inserter(b);
        ia = ib;
        *ia = 5;
        VX_CHECK(a.empty());
        VX_CHECK(b.size() == 1 && b[0] == 5);
    }
}

VX_TEST_CASE(test_back_inserter_containers)
{
    VX_SECTION("vector of strings, from const char*");
    {
        std::vector<std::string> v;
        auto it = vx::back_inserter(v);
        *it = "abc";
        *it = std::string("def");
        VX_CHECK(v.size() == 2);
        VX_CHECK(v[0] == "abc" && v[1] == "def");
    }

    VX_SECTION("std::string");
    {
        std::string s;
        auto it = vx::back_inserter(s);
        *it = 'a';
        *it = 'b';
        VX_CHECK(s == "ab");
    }

    VX_SECTION("deque");
    {
        std::deque<int> d;
        auto it = vx::back_inserter(d);
        *it = 1;
        *it = 2;
        VX_CHECK(d.size() == 2);
        VX_CHECK(d.front() == 1 && d.back() == 2);
    }

    VX_SECTION("list");
    {
        std::list<int> l;
        auto it = vx::back_inserter(l);
        *it = 1;
        *it = 2;
        VX_CHECK(l.size() == 2);
        VX_CHECK(l.front() == 1 && l.back() == 2);
    }
}

VX_TEST_CASE(test_back_insert_iterator_overloads)
{
    VX_SECTION("lvalue is copied, rvalue is moved");
    {
        counting_container c;
        auto it = vx::back_inserter(c);

        const std::string lvalue(100, 'x');
        *it = lvalue;
        VX_CHECK(c.copies == 1);
        VX_CHECK(c.moves == 0);

        *it = std::string(100, 'y');
        VX_CHECK(c.copies == 1);
        VX_CHECK(c.moves == 1);

        std::string movable(100, 'z');
        *it = std::move(movable);
        VX_CHECK(c.copies == 1);
        VX_CHECK(c.moves == 2);

        VX_CHECK(c.items.size() == 3);
        VX_CHECK(lvalue == std::string(100, 'x')); // unchanged
    }

    VX_SECTION("move-only values");
    {
        std::vector<std::unique_ptr<int>> v;
        auto it = vx::back_inserter(v);
        *it = std::unique_ptr<int>(new int(7));
        std::unique_ptr<int> p(new int(8));
        *it = std::move(p);
        VX_CHECK(p == nullptr);
        VX_CHECK(v.size() == 2);
        VX_CHECK(*v[0] == 7);
        VX_CHECK(*v[1] == 8);
    }
}

VX_TEST_CASE(test_back_insert_iterator_uses_addressof)
{
    evil_container c;
    VX_CHECK(&c == nullptr); // sanity: operator& is hijacked

    auto it = vx::back_inserter(c);
    *it = 1;
    *it = 2;

    VX_CHECK(c.items.size() == 2);
    VX_CHECK(c.items[0] == 1 && c.items[1] == 2);
}

VX_TEST_CASE(test_back_insert_iterator_with_algorithms)
{
    VX_SECTION("std::copy");
    {
        const std::vector<int> src = { 1, 2, 3 };
        std::vector<int> dst = { 0 };
        std::copy(src.begin(), src.end(), vx::back_inserter(dst));
        VX_CHECK(dst.size() == 4);
        VX_CHECK(dst[0] == 0 && dst[1] == 1 && dst[2] == 2 && dst[3] == 3);
    }

    VX_SECTION("std::copy_if");
    {
        const std::vector<int> src = { 1, 2, 3, 4, 5, 6 };
        std::vector<int> evens;
        std::copy_if(src.begin(), src.end(), vx::back_inserter(evens), [](int x)
            { return x % 2 == 0; });
        VX_CHECK(evens.size() == 3);
        VX_CHECK(evens[0] == 2 && evens[1] == 4 && evens[2] == 6);
    }

    VX_SECTION("std::transform");
    {
        const std::vector<int> src = { 1, 2, 3 };
        std::vector<int> dst;
        std::transform(src.begin(), src.end(), vx::back_inserter(dst), [](int x)
            { return x * 10; });
        VX_CHECK(dst.size() == 3);
        VX_CHECK(dst[0] == 10 && dst[1] == 20 && dst[2] == 30);
    }

    VX_SECTION("std::fill_n");
    {
        std::vector<int> v;
        std::fill_n(vx::back_inserter(v), 4, 9);
        VX_CHECK(v.size() == 4);
        VX_CHECK(v[0] == 9 && v[3] == 9);
    }

    VX_SECTION("std::move with move-only elements");
    {
        auto src = make_unique_vector(3);
        std::vector<std::unique_ptr<int>> dst;
        std::move(src.begin(), src.end(), vx::back_inserter(dst));
        VX_CHECK(dst.size() == 3);
        VX_CHECK(*dst[0] == 0 && *dst[1] == 1 && *dst[2] == 2);
        VX_CHECK(src[0] == nullptr && src[1] == nullptr && src[2] == nullptr);
    }

    VX_SECTION("chars into a string");
    {
        const std::string src = "hello";
        std::string dst;
        std::copy(src.begin(), src.end(), vx::back_inserter(dst));
        VX_CHECK(dst == "hello");
    }

    VX_SECTION("copying a range onto itself through a back inserter of another container");
    {
        const std::list<int> src = { 4, 5, 6 };
        std::deque<int> dst;
        std::copy(src.begin(), src.end(), vx::back_inserter(dst));
        VX_CHECK(dst.size() == 3);
        VX_CHECK(dst[0] == 4 && dst[1] == 5 && dst[2] == 6);
    }
}

VX_TEST_CASE(test_back_insert_iterator_noexcept)
{
    using C = std::vector<int>;
    using BI = vx::back_insert_iterator<C>;

    VX_STATIC_CHECK(noexcept(vx::back_inserter(std::declval<C&>())));
    VX_STATIC_CHECK((std::is_nothrow_constructible<BI, C&>::value));
    VX_STATIC_CHECK(noexcept(*std::declval<BI&>()));
    VX_STATIC_CHECK(noexcept(++std::declval<BI&>()));
    VX_STATIC_CHECK(noexcept(std::declval<BI&>()++));
}

//=============================================================================
// move_iterator
//=============================================================================

VX_TEST_CASE(test_move_iterator_types)
{
    VX_SECTION("pointer");
    {
        using M = vx::move_iterator<std::string*>;
        VX_STATIC_CHECK((std::is_same<M::iterator_type, std::string*>::value));
        VX_STATIC_CHECK((std::is_same<M::value_type, std::string>::value));
        VX_STATIC_CHECK((std::is_same<M::difference_type, std::ptrdiff_t>::value));
        VX_STATIC_CHECK((std::is_same<M::pointer, std::string*>::value));
        VX_STATIC_CHECK((std::is_same<M::reference, std::string&&>::value));
        VX_STATIC_CHECK((std::is_same<M::iterator_category, std::random_access_iterator_tag>::value));
    }

    VX_SECTION("pointer type is the underlying iterator");
    {
        using It = std::vector<std::string>::iterator;
        VX_STATIC_CHECK((std::is_same<vx::move_iterator<It>::pointer, It>::value));
        VX_STATIC_CHECK((std::is_same<vx::move_iterator<It>::reference, std::string&&>::value));
    }

    VX_SECTION("category follows the underlying iterator");
    {
        using list_it = std::list<int>::iterator;
        VX_STATIC_CHECK(
            (std::is_same<vx::move_iterator<list_it>::iterator_category, std::bidirectional_iterator_tag>::value));
    }

    VX_SECTION("dereference yields an rvalue reference");
    {
        using M = vx::move_iterator<std::unique_ptr<int>*>;
        VX_STATIC_CHECK((std::is_same<decltype(*std::declval<M&>()), std::unique_ptr<int>&&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(std::declval<M&>()[0]), std::unique_ptr<int>&&>::value));
    }

    VX_SECTION("const iterators keep their constness");
    {
        using M = vx::move_iterator<const std::string*>;
        VX_STATIC_CHECK((std::is_same<M::reference, const std::string&&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(*std::declval<M&>()), const std::string&&>::value));
        VX_STATIC_CHECK((std::is_same<decltype(std::declval<M&>()[0]), const std::string&&>::value));

        using CM = vx::move_iterator<std::vector<std::string>::const_iterator>;
        VX_STATIC_CHECK((std::is_same<CM::reference, const std::string&&>::value));
    }
}

VX_TEST_CASE(test_move_iterator_construction)
{
    int arr[3] = { 1, 2, 3 };

    VX_SECTION("default constructed is value-initialized");
    {
        VX_CHECK(vx::move_iterator<int*>().base() == nullptr);
    }

    VX_SECTION("explicit from iterator");
    {
        vx::move_iterator<int*> m(arr);
        VX_CHECK(m.base() == arr);
        VX_STATIC_CHECK((std::is_constructible<vx::move_iterator<int*>, int*>::value));
        VX_STATIC_CHECK((!std::is_convertible<int*, vx::move_iterator<int*>>::value));
    }

    VX_SECTION("converting from a compatible move_iterator");
    {
        vx::move_iterator<int*> m(arr + 1);
        vx::move_iterator<const int*> cm = m;
        VX_CHECK(cm.base() == arr + 1);
    }

    VX_SECTION("assignment from a compatible move_iterator (via converting constructor)");
    {
        vx::move_iterator<int*> m(arr + 2);
        vx::move_iterator<const int*> cm;
        cm = m;
        VX_CHECK(cm.base() == arr + 2);
    }

    VX_SECTION("conversions are constrained to compatible iterators");
    {
        using M = vx::move_iterator<int*>;
        using CM = vx::move_iterator<const int*>;

        VX_STATIC_CHECK((std::is_convertible<M, CM>::value));

        // const -> non-const must be rejected
        VX_STATIC_CHECK((!std::is_convertible<CM, M>::value));
        VX_STATIC_CHECK((!std::is_constructible<M, CM>::value));
        VX_STATIC_CHECK((!std::is_assignable<M&, CM>::value));

        // unrelated iterator types must be rejected
        VX_STATIC_CHECK((!std::is_constructible<M, vx::move_iterator<std::string*>>::value));
    }

    VX_SECTION("make_move_iterator");
    {
        auto m = vx::make_move_iterator(arr);
        VX_STATIC_CHECK((std::is_same<decltype(m), vx::move_iterator<int*>>::value));
        VX_CHECK(m.base() == arr);
    }
}

VX_TEST_CASE(test_move_iterator_dereference_moves)
{
    VX_SECTION("operator*");
    {
        auto src = make_unique_vector(3);
        int* raw = src[1].get();

        auto m = vx::make_move_iterator(src.begin() + 1);
        std::unique_ptr<int> taken = *m;

        VX_CHECK(taken.get() == raw);
        VX_CHECK(src[1] == nullptr);
        VX_CHECK(*src[0] == 0);
        VX_CHECK(*src[2] == 2);
    }

    VX_SECTION("operator[]");
    {
        auto src = make_unique_vector(4);
        int* raw = src[2].get();

        auto m = vx::make_move_iterator(src.begin());
        std::unique_ptr<int> taken = m[2];

        VX_CHECK(taken.get() == raw);
        VX_CHECK(src[2] == nullptr);
        VX_CHECK(src[0] != nullptr);
        VX_CHECK(src[1] != nullptr);
        VX_CHECK(src[3] != nullptr);
    }

    VX_SECTION("moves strings out of the source");
    {
        std::string source(100, 'a');
        std::string* p = &source;

        std::string taken = *vx::make_move_iterator(p);
        VX_CHECK(taken == std::string(100, 'a'));
    }

    VX_SECTION("dereference does not move the iterator");
    {
        auto src = make_unique_vector(2);
        auto m = vx::make_move_iterator(src.begin());
        (void)static_cast<std::unique_ptr<int>&&>(*m);
        VX_CHECK(m.base() == src.begin());
    }

    VX_SECTION("dereferencing a const iterator copies instead of moving");
    {
        const std::vector<std::string> src = { std::string(100, 'a'), std::string(100, 'b') };

        auto m = vx::make_move_iterator(src.begin());
        std::string first = *m;
        std::string second = m[1];

        VX_CHECK(first == std::string(100, 'a'));
        VX_CHECK(second == std::string(100, 'b'));

        // the source is const, so the elements were copied, not moved from
        VX_CHECK(src[0] == std::string(100, 'a'));
        VX_CHECK(src[1] == std::string(100, 'b'));
    }

    VX_SECTION("range constructed from const iterators leaves the source intact");
    {
        const std::vector<std::string> src = { std::string(100, 'x'), std::string(100, 'y') };
        std::vector<std::string> dst(vx::make_move_iterator(src.begin()), vx::make_move_iterator(src.end()));

        VX_CHECK(dst[0] == std::string(100, 'x'));
        VX_CHECK(dst[1] == std::string(100, 'y'));
        VX_CHECK(src[0] == std::string(100, 'x'));
        VX_CHECK(src[1] == std::string(100, 'y'));
    }
}

VX_TEST_CASE(test_move_iterator_arrow)
{
    std::vector<std::string> v = { "ab", "cde" };
    auto m = vx::make_move_iterator(v.begin());

    // pointer is the underlying iterator, so -> reaches the element's members
    VX_CHECK(m->size() == 2);
    ++m;
    VX_CHECK(m->size() == 3);

    VX_STATIC_CHECK((std::is_same<decltype(m.operator->()), std::vector<std::string>::iterator>::value));
}

VX_TEST_CASE(test_move_iterator_increment_and_arithmetic)
{
    VX_SECTION("pre/post increment");
    {
        std::vector<int> v = { 0, 1, 2, 3, 4, 5 };
        auto m = vx::make_move_iterator(v.begin());

        auto& ref = ++m;
        VX_CHECK(&ref == &m);
        VX_CHECK(m.base() == v.begin() + 1);

        auto old = m++;
        VX_CHECK(old.base() == v.begin() + 1);
        VX_CHECK(m.base() == v.begin() + 2);
    }

    VX_SECTION("pre/post decrement");
    {
        std::vector<int> v = { 0, 1, 2, 3, 4, 5 };
        auto m = vx::make_move_iterator(v.begin());

        m += 3;
        auto& ref = --m;
        VX_CHECK(&ref == &m);
        VX_CHECK(m.base() == v.begin() + 2);

        auto old = m--;
        VX_CHECK(old.base() == v.begin() + 2);
        VX_CHECK(m.base() == v.begin() + 1);
    }

    VX_SECTION("operator+ / operator-");
    {
        std::vector<int> v = { 0, 1, 2, 3, 4, 5 };
        auto m = vx::make_move_iterator(v.begin());

        VX_CHECK((m + 3).base() == v.begin() + 3);
        VX_CHECK(((m + 4) - 1).base() == v.begin() + 3);
        VX_CHECK((m + 0).base() == m.base());
        VX_CHECK(m.base() == v.begin()); // not modified
    }

    VX_SECTION("n + it");
    {
        std::vector<int> v = { 0, 1, 2, 3, 4, 5 };
        auto m = vx::make_move_iterator(v.begin());

        auto moved = 2 + m;
        VX_STATIC_CHECK((std::is_same<decltype(moved), vx::move_iterator<std::vector<int>::iterator>>::value));
        VX_CHECK(moved.base() == v.begin() + 2);
    }

    VX_SECTION("compound assignment");
    {
        std::vector<int> v = { 0, 1, 2, 3, 4, 5 };
        auto m = vx::make_move_iterator(v.begin());

        auto& a = (m += 4);
        VX_CHECK(&a == &m);
        VX_CHECK(m.base() == v.begin() + 4);

        auto& b = (m -= 3);
        VX_CHECK(&b == &m);
        VX_CHECK(m.base() == v.begin() + 1);
    }

    VX_SECTION("difference has the natural sign");
    {
        std::vector<int> v = { 0, 1, 2, 3, 4, 5 };
        auto first = vx::make_move_iterator(v.begin());
        auto last = vx::make_move_iterator(v.end());

        VX_CHECK(last - first == 6);
        VX_CHECK(first - last == -6);
        VX_CHECK(first - first == 0);
    }
}

VX_TEST_CASE(test_move_iterator_comparisons)
{
    int arr[4] = { 0, 1, 2, 3 };
    vx::move_iterator<int*> first(arr);
    vx::move_iterator<int*> second(arr + 1);
    vx::move_iterator<int*> same(arr);

    VX_SECTION("equality");
    {
        VX_CHECK(first == same);
        VX_CHECK(!(first != same));
        VX_CHECK(first != second);
        VX_CHECK(!(first == second));
    }

    VX_SECTION("ordering follows the underlying iterators");
    {
        VX_CHECK(first < second);
        VX_CHECK(!(second < first));
        VX_CHECK(second > first);
        VX_CHECK(!(first > second));
        VX_CHECK(first <= second);
        VX_CHECK(first <= same);
        VX_CHECK(second >= first);
        VX_CHECK(first >= same);
        VX_CHECK(!(first < same));
        VX_CHECK(!(first > same));
    }

    VX_SECTION("comparing iterator and const_iterator wrappers");
    {
        vx::move_iterator<const int*> cfirst(arr);
        vx::move_iterator<const int*> csecond(arr + 1);

        VX_CHECK(first == cfirst);
        VX_CHECK(cfirst == first);
        VX_CHECK(second != cfirst);
        VX_CHECK(first < csecond);
        VX_CHECK(csecond > first);
        VX_CHECK(csecond - first == 1);
    }
}

VX_TEST_CASE(test_move_iterator_noexcept)
{
    using M = vx::move_iterator<int*>;

    VX_STATIC_CHECK((std::is_nothrow_constructible<M, int*>::value));
    VX_STATIC_CHECK((std::is_nothrow_constructible<vx::move_iterator<const int*>, const M&>::value));
    VX_STATIC_CHECK(noexcept(vx::make_move_iterator(std::declval<int*>())));

    VX_STATIC_CHECK(noexcept(std::declval<const M&>().base()));
    VX_STATIC_CHECK(noexcept(std::declval<const M&>().operator->()));
    VX_STATIC_CHECK(noexcept(++std::declval<M&>()));
    VX_STATIC_CHECK(noexcept(std::declval<M&>()++));
    VX_STATIC_CHECK(noexcept(--std::declval<M&>()));
    VX_STATIC_CHECK(noexcept(std::declval<M&>()--));
    VX_STATIC_CHECK(noexcept(std::declval<const M&>() + 1));
    VX_STATIC_CHECK(noexcept(std::declval<const M&>() - 1));
    VX_STATIC_CHECK(noexcept(std::declval<M&>() += 1));
    VX_STATIC_CHECK(noexcept(std::declval<M&>() -= 1));
    VX_STATIC_CHECK(noexcept(1 + std::declval<const M&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const M&>() - std::declval<const M&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const M&>() == std::declval<const M&>()));
    VX_STATIC_CHECK(noexcept(std::declval<const M&>() < std::declval<const M&>()));
}

VX_TEST_CASE(test_move_iterator_with_algorithms)
{
    VX_SECTION("vector range constructor moves the elements");
    {
        auto src = make_unique_vector(4);
        std::vector<std::unique_ptr<int>> dst(vx::make_move_iterator(src.begin()), vx::make_move_iterator(src.end()));

        VX_CHECK(dst.size() == 4);
        for (size_t i = 0; i < 4; ++i)
        {
            VX_SOFT_CHECK(dst[i] != nullptr);
            VX_SOFT_CHECK(*dst[i] == static_cast<int>(i));
            VX_SOFT_CHECK(src[i] == nullptr);
        }
    }

    VX_SECTION("std::copy through move iterators");
    {
        auto src = make_unique_vector(3);
        std::vector<std::unique_ptr<int>> dst(3);
        std::copy(vx::make_move_iterator(src.begin()), vx::make_move_iterator(src.end()), dst.begin());

        VX_CHECK(*dst[0] == 0 && *dst[1] == 1 && *dst[2] == 2);
        VX_CHECK(src[0] == nullptr && src[1] == nullptr && src[2] == nullptr);
    }

    VX_SECTION("combined with back_inserter");
    {
        auto src = make_unique_vector(3);
        std::vector<std::unique_ptr<int>> dst;
        std::copy(vx::make_move_iterator(src.begin()), vx::make_move_iterator(src.end()), vx::back_inserter(dst));

        VX_CHECK(dst.size() == 3);
        VX_CHECK(*dst[0] == 0 && *dst[1] == 1 && *dst[2] == 2);
        VX_CHECK(src[0] == nullptr && src[1] == nullptr && src[2] == nullptr);
    }

    VX_SECTION("strings keep their contents in the destination");
    {
        std::vector<std::string> src = { std::string(100, 'a'), std::string(100, 'b') };
        std::vector<std::string> dst(vx::make_move_iterator(src.begin()), vx::make_move_iterator(src.end()));
        VX_CHECK(dst[0] == std::string(100, 'a'));
        VX_CHECK(dst[1] == std::string(100, 'b'));
    }

    VX_SECTION("std::distance");
    {
        std::vector<int> v = { 1, 2, 3 };
        VX_CHECK(std::distance(vx::make_move_iterator(v.begin()), vx::make_move_iterator(v.end())) == 3);
    }

    VX_SECTION("bidirectional underlying iterator");
    {
        std::list<std::string> src = { std::string(50, 'x'), std::string(50, 'y') };
        std::vector<std::string> dst(vx::make_move_iterator(src.begin()), vx::make_move_iterator(src.end()));
        VX_CHECK(dst.size() == 2);
        VX_CHECK(dst[0] == std::string(50, 'x'));
        VX_CHECK(dst[1] == std::string(50, 'y'));
    }
}

//=============================================================================
// re-exported standard functions
//=============================================================================

VX_TEST_CASE(test_begin_end_reexports)
{
    int arr[4] = { 1, 2, 3, 4 };
    std::vector<int> v = { 1, 2, 3 };
    const std::vector<int>& cv = v;

    VX_SECTION("arrays");
    {
        VX_CHECK(vx::begin(arr) == arr);
        VX_CHECK(vx::end(arr) == arr + 4);
        VX_CHECK(vx::cbegin(arr) == arr);
        VX_CHECK(vx::cend(arr) == arr + 4);
        VX_CHECK(*vx::rbegin(arr) == 4);
        VX_CHECK(*vx::crbegin(arr) == 4);
        VX_CHECK(vx::rend(arr) - vx::rbegin(arr) == 4);
        VX_CHECK(vx::crend(arr) - vx::crbegin(arr) == 4);
    }

    VX_SECTION("containers");
    {
        VX_CHECK(vx::begin(v) == v.begin());
        VX_CHECK(vx::end(v) == v.end());
        VX_CHECK(vx::cbegin(v) == v.cbegin());
        VX_CHECK(vx::cend(v) == v.cend());
        VX_CHECK(*vx::rbegin(v) == 3);
        VX_CHECK(*vx::crbegin(v) == 3);
        VX_CHECK(vx::rend(v) - vx::rbegin(v) == 3);
        VX_CHECK(vx::crend(v) - vx::crbegin(v) == 3);
    }

    VX_SECTION("constness of the results");
    {
        VX_STATIC_CHECK((std::is_same<decltype(vx::begin(v)), std::vector<int>::iterator>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::begin(cv)), std::vector<int>::const_iterator>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::cbegin(v)), std::vector<int>::const_iterator>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::cend(v)), std::vector<int>::const_iterator>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::rbegin(v)), std::vector<int>::reverse_iterator>::value));
        VX_STATIC_CHECK((std::is_same<decltype(vx::crbegin(v)), std::vector<int>::const_reverse_iterator>::value));
    }

    VX_SECTION("range-for style traversal");
    {
        int sum = 0;
        for (auto it = vx::begin(v); it != vx::end(v); ++it)
        {
            sum += *it;
        }
        VX_CHECK(sum == 6);
    }
}

VX_TEST_CASE(test_distance_and_next_reexports)
{
    std::vector<int> v = { 10, 20, 30, 40 };
    std::list<int> l = { 1, 2, 3 };

    VX_SECTION("distance");
    {
        VX_CHECK(vx::distance(v.begin(), v.end()) == 4);
        VX_CHECK(vx::distance(v.begin() + 1, v.end()) == 3);
        VX_CHECK(vx::distance(l.begin(), l.end()) == 3);
        VX_CHECK(vx::distance(v.begin(), v.begin()) == 0);
        VX_STATIC_CHECK((std::is_same<decltype(vx::distance(v.begin(), v.end())), std::ptrdiff_t>::value));
    }

    VX_SECTION("next");
    {
        VX_CHECK(*vx::next(v.begin()) == 20);
        VX_CHECK(*vx::next(v.begin(), 3) == 40);
        VX_CHECK(vx::next(v.begin(), 4) == v.end());
        VX_CHECK(*vx::next(l.begin(), 2) == 3);
        VX_CHECK(*vx::next(v.end(), -1) == 40);
        VX_CHECK(vx::next(v.begin(), 0) == v.begin());
    }
}

//=============================================================================
// iter_swap
//=============================================================================

VX_TEST_CASE(test_iter_swap)
{
    VX_SECTION("pointers");
    {
        int a = 1;
        int b = 2;
        vx::iter_swap(&a, &b);
        VX_CHECK(a == 2);
        VX_CHECK(b == 1);
    }

    VX_SECTION("vector iterators");
    {
        std::vector<int> v = { 1, 2, 3 };
        vx::iter_swap(v.begin(), v.begin() + 2);
        VX_CHECK(v[0] == 3 && v[1] == 2 && v[2] == 1);
    }

    VX_SECTION("two different iterator types");
    {
        int arr[2] = { 1, 2 };
        std::vector<int> v = { 10, 20 };
        vx::iter_swap(arr, v.begin() + 1);
        VX_CHECK(arr[0] == 20 && arr[1] == 2);
        VX_CHECK(v[0] == 10 && v[1] == 1);
    }

    VX_SECTION("list iterators");
    {
        std::list<std::string> l = { "a", "b", "c" };
        vx::iter_swap(l.begin(), std::prev(l.end()));
        VX_CHECK(l.front() == "c");
        VX_CHECK(l.back() == "a");
    }

    VX_SECTION("swapping an element with itself");
    {
        int a = 5;
        vx::iter_swap(&a, &a);
        VX_CHECK(a == 5);
    }

    VX_SECTION("move-only elements");
    {
        auto v = make_unique_vector(2);
        int* p0 = v[0].get();
        int* p1 = v[1].get();
        vx::iter_swap(v.begin(), v.begin() + 1);
        VX_CHECK(v[0].get() == p1);
        VX_CHECK(v[1].get() == p0);
    }

    VX_SECTION("finds an ADL swap for user types");
    {
        adl_test::widget a{ 1, 0 };
        adl_test::widget b{ 2, 0 };
        vx::iter_swap(&a, &b);
        VX_CHECK(a.v == 2);
        VX_CHECK(b.v == 1);
        VX_CHECK(a.swaps == 1);
        VX_CHECK(b.swaps == 1);
    }

    VX_SECTION("works through reverse iterators");
    {
        std::vector<int> v = { 1, 2, 3, 4 };
        auto r = vx::make_reverse_iterator(v.end());
        vx::iter_swap(r, r + 3);
        VX_CHECK(v[0] == 4 && v[3] == 1);
    }
}

//=============================================================================
// is_iterable
//=============================================================================

VX_TEST_CASE(traits_is_iterable)
{
    VX_SECTION("standard containers");
    {
        YES(is_iterable, std::vector<int>);
        YES(is_iterable, std::list<int>);
        YES(is_iterable, std::forward_list<int>);
        YES(is_iterable, std::array<int, 4>);
        YES(is_iterable, std::string);
    }

    VX_SECTION("arrays");
    {
        YES(is_iterable, int[3]);
        YES(is_iterable, const int[3]);
        YES(is_iterable, int[2][3]);
        YES(is_iterable, Trivial[4]);
        NO(is_iterable, int[]); // std::begin can't deduce an unbounded array
    }

    VX_SECTION("references are ignored");
    {
        YES(is_iterable, std::vector<int>&);
        YES(is_iterable, const std::vector<int>&);
        YES(is_iterable, std::vector<int>&&);
        YES(is_iterable, MemberRange&);
        YES(is_iterable, int (&)[3]);
        YES(is_iterable, const int (&)[3]);
    }

    VX_SECTION("cv is respected");
    {
        YES(is_iterable, const std::vector<int>);
        YES(is_iterable, ConstOnlyRange);
        YES(is_iterable, const ConstOnlyRange);
        YES(is_iterable, const ConstOnlyRange&);
        NO(is_iterable, const MemberRange); // begin() is not const
        NO(is_iterable, const volatile MemberRange);
        NO(is_iterable, volatile ConstOnlyRange); // const member can't be called on volatile
        NO(is_iterable, const AdlRange);          // free begin takes a non-const ref
    }

    VX_SECTION("custom ranges");
    {
        YES(is_iterable, MemberRange);
        YES(is_iterable, AdlRange);      // free begin/end found via ADL
        YES(is_iterable, SentinelRange); // begin/end types may differ
    }

    VX_SECTION("non-containers");
    {
        NO(is_iterable, int);
        NO(is_iterable, int*);
        NO(is_iterable, const char*);
        NO(is_iterable, void);
        NO(is_iterable, decltype(nullptr));
        NO(is_iterable, Trivial);
        NO(is_iterable, Empty);
        NO(is_iterable, E);
        NO(is_iterable, fn_t);
        NO(is_iterable, std::vector<int>::iterator);
    }

    VX_SECTION("incomplete protocol");
    {
        NO(is_iterable, OnlyBegin);    // no end()
        NO(is_iterable, VoidPtrRange); // *begin() is ill-formed
        NO(is_iterable, NoIncRange);   // ++begin() is ill-formed
        NO(is_iterable, NoCmpRange);   // begin != end is ill-formed
    }
}

//=============================================================================
// iterator_traits members
//=============================================================================

VX_TEST_CASE(traits_iter_members)
{
    VX_SECTION("iter_category");
    {
        SAME(vx::traits::iter_category_t<int*>, std::random_access_iterator_tag);
        SAME(vx::traits::iter_category_t<const int*>, std::random_access_iterator_tag);
        SAME(vx::traits::iter_category_t<std::vector<int>::iterator>, std::random_access_iterator_tag);
        SAME(vx::traits::iter_category_t<std::vector<int>::const_iterator>, std::random_access_iterator_tag);
        SAME(vx::traits::iter_category_t<std::list<int>::iterator>, std::bidirectional_iterator_tag);
        SAME(vx::traits::iter_category_t<std::forward_list<int>::iterator>, std::forward_iterator_tag);
        SAME(vx::traits::iter_category_t<std::istream_iterator<int>>, std::input_iterator_tag);
        SAME(vx::traits::iter_category_t<std::ostream_iterator<int>>, std::output_iterator_tag);
        SAME(vx::traits::iter_category_t<MyFwdIter>, std::forward_iterator_tag);
        SAME(vx::traits::iter_category<int*>::type, std::random_access_iterator_tag);

        // SFINAE-friendly: no `type` for non-iterators
        YES(is_detected, vx::traits::iter_category_t, int*);
        NO(is_detected, vx::traits::iter_category_t, int);
        NO(is_detected, vx::traits::iter_category_t, void);
        NO(is_detected, vx::traits::iter_category_t, Trivial);
        NO(is_detected, vx::traits::iter_category_t, std::vector<int>);
    }

    VX_SECTION("iter_value");
    {
        SAME(vx::traits::iter_value_t<int*>, int);
        SAME(vx::traits::iter_value_t<const int*>, int); // cv stripped
        SAME(vx::traits::iter_value_t<std::vector<int>::iterator>, int);
        SAME(vx::traits::iter_value_t<std::vector<int>::const_iterator>, int);
        SAME(vx::traits::iter_value_t<std::list<double>::iterator>, double);
        SAME(vx::traits::iter_value_t<MyFwdIter>, int);
        SAME(vx::traits::iter_value<int*>::type, int);

        YES(is_detected, vx::traits::iter_value_t, int*);
        NO(is_detected, vx::traits::iter_value_t, int);
        NO(is_detected, vx::traits::iter_value_t, Trivial);
        NO(is_detected, vx::traits::iter_value_t, std::vector<int>);
    }

    VX_SECTION("iter_reference");
    {
        SAME(vx::traits::iter_reference_t<int*>, int&);
        SAME(vx::traits::iter_reference_t<const int*>, const int&);
        SAME(vx::traits::iter_reference_t<std::vector<int>::iterator>, int&);
        SAME(vx::traits::iter_reference_t<std::vector<int>::const_iterator>, const int&);
        SAME(vx::traits::iter_reference_t<std::vector<bool>::iterator>, std::vector<bool>::reference); // proxy
        SAME(vx::traits::iter_reference_t<MyFwdIter>, int&);
        SAME(vx::traits::iter_reference<int*>::type, int&);

        YES(is_detected, vx::traits::iter_reference_t, int*);
        NO(is_detected, vx::traits::iter_reference_t, int);
        NO(is_detected, vx::traits::iter_reference_t, Trivial);
    }

    VX_SECTION("iter_difference");
    {
        SAME(vx::traits::iter_difference_t<int*>, std::ptrdiff_t);
        SAME(vx::traits::iter_difference_t<std::vector<int>::iterator>, std::vector<int>::difference_type);
        SAME(vx::traits::iter_difference_t<std::list<int>::iterator>, std::list<int>::difference_type);
        SAME(vx::traits::iter_difference_t<std::istream_iterator<int>>, std::ptrdiff_t);
        SAME(vx::traits::iter_difference_t<MyFwdIter>, std::ptrdiff_t);
        SAME(vx::traits::iter_difference<int*>::type, std::ptrdiff_t);

        YES(is_detected, vx::traits::iter_difference_t, int*);
        NO(is_detected, vx::traits::iter_difference_t, int);
        NO(is_detected, vx::traits::iter_difference_t, Trivial);
    }

    VX_SECTION("iter_pointer");
    {
        SAME(vx::traits::iter_pointer_t<int*>, int*);
        SAME(vx::traits::iter_pointer_t<const int*>, const int*);
        SAME(vx::traits::iter_pointer_t<std::vector<int>::iterator>, int*);
        SAME(vx::traits::iter_pointer_t<std::vector<int>::const_iterator>, const int*);
        SAME(vx::traits::iter_pointer_t<MyFwdIter>, int*);
        SAME(vx::traits::iter_pointer<int*>::type, int*);

        YES(is_detected, vx::traits::iter_pointer_t, int*);
        NO(is_detected, vx::traits::iter_pointer_t, int);
        NO(is_detected, vx::traits::iter_pointer_t, Trivial);
    }
}

//=============================================================================
// Iterator categories
//=============================================================================

VX_TEST_CASE(traits_iterator)
{
    VX_SECTION("is_iterator");
    {
        YES(is_iterator, int*);
        YES(is_iterator, const int*);
        YES(is_iterator, std::vector<int>::iterator);
        YES(is_iterator, std::vector<int>::const_iterator);
        YES(is_iterator, std::list<int>::iterator);
        YES(is_iterator, std::forward_list<int>::iterator);
        YES(is_iterator, std::istream_iterator<int>);
        YES(is_iterator, std::ostream_iterator<int>);
        YES(is_iterator, MyFwdIter);
        NO(is_iterator, int);
        NO(is_iterator, void);
        NO(is_iterator, Trivial);
        NO(is_iterator, Empty);
        NO(is_iterator, std::vector<int>);
        NO(is_iterator, int[3]);
        NO(is_iterator, MemberRange);
    }

    VX_SECTION("is_input_iterator");
    {
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_input_iterator, int*);
        YES(is_input_iterator, std::vector<int>::iterator);
        YES(is_input_iterator, std::list<int>::iterator);
        YES(is_input_iterator, std::forward_list<int>::iterator);
        YES(is_input_iterator, std::istream_iterator<int>);
        YES(is_input_iterator, MyFwdIter);
#endif
        NO(is_input_iterator, std::ostream_iterator<int>);
        NO(is_input_iterator, int);
        NO(is_input_iterator, void);
        NO(is_input_iterator, std::vector<int>);
    }

    VX_SECTION("is_forward_iterator");
    {
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_forward_iterator, int*);
        YES(is_forward_iterator, std::vector<int>::iterator);
        YES(is_forward_iterator, std::list<int>::iterator);
        YES(is_forward_iterator, std::forward_list<int>::iterator);
        YES(is_forward_iterator, MyFwdIter);
#endif
        NO(is_forward_iterator, std::istream_iterator<int>);
        NO(is_forward_iterator, std::ostream_iterator<int>);
        NO(is_forward_iterator, int);
        NO(is_forward_iterator, void);
        NO(is_forward_iterator, std::vector<int>);
    }

    VX_SECTION("is_bidirectional_iterator");
    {
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_bidirectional_iterator, int*);
        YES(is_bidirectional_iterator, std::vector<int>::iterator);
        YES(is_bidirectional_iterator, std::list<int>::iterator);
#endif
        NO(is_bidirectional_iterator, std::forward_list<int>::iterator);
        NO(is_bidirectional_iterator, MyFwdIter);
        NO(is_bidirectional_iterator, std::istream_iterator<int>);
        NO(is_bidirectional_iterator, int);
    }

    VX_SECTION("is_random_access_iterator");
    {
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_random_access_iterator, int*);
        YES(is_random_access_iterator, const int*);
        YES(is_random_access_iterator, std::vector<int>::iterator);
        YES(is_random_access_iterator, std::vector<int>::const_iterator);
        YES(is_random_access_iterator, std::string::iterator);
#endif
        NO(is_random_access_iterator, std::list<int>::iterator);
        NO(is_random_access_iterator, std::forward_list<int>::iterator);
        NO(is_random_access_iterator, MyFwdIter);
        NO(is_random_access_iterator, std::ostream_iterator<int>);
        NO(is_random_access_iterator, int);
    }

    VX_SECTION("is_non_pointer_iterator");
    {
        YES(is_non_pointer_iterator, std::vector<int>::iterator);
        YES(is_non_pointer_iterator, std::list<int>::iterator);
        YES(is_non_pointer_iterator, std::istream_iterator<int>);
        YES(is_non_pointer_iterator, MyFwdIter);
        NO(is_non_pointer_iterator, int*);
        NO(is_non_pointer_iterator, const int*);
        NO(is_non_pointer_iterator, int);
        NO(is_non_pointer_iterator, Trivial);
        NO(is_non_pointer_iterator, std::vector<int>);
    }

    VX_SECTION("is_iterator_of");
    {
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_iterator_of, int*, int);
        YES(is_iterator_of, const int*, int); // value_type has cv stripped
        YES(is_iterator_of, std::vector<int>::iterator, int);
        YES(is_iterator_of, std::vector<int>::const_iterator, int);
        YES(is_iterator_of, std::list<double>::iterator, double);
        YES(is_iterator_of, std::istream_iterator<int>, int);
        YES(is_iterator_of, MyFwdIter, int);
#endif
        // exact match only
        NO(is_iterator_of, int*, long);
        NO(is_iterator_of, int*, const int);
        NO(is_iterator_of, int*, int&);
        NO(is_iterator_of, std::vector<int>::iterator, double);
        // output iterators are not input iterators
        NO(is_iterator_of, std::ostream_iterator<int>, int);
        NO(is_iterator_of, std::ostream_iterator<int>, void);
        // non-iterators
        NO(is_iterator_of, int, int);
        NO(is_iterator_of, void, int);
        NO(is_iterator_of, Trivial, Trivial);
        NO(is_iterator_of, std::vector<int>, int);
    }

    VX_SECTION("vx iterator adaptors");
    {
        using rev_ptr = vx::reverse_iterator<int*>;
        using rev_list = vx::reverse_iterator<std::list<int>::iterator>;
        using mov = vx::move_iterator<std::string*>;
        using back = vx::back_insert_iterator<std::vector<int>>;

        YES(is_iterator, rev_ptr);
        YES(is_iterator, rev_list);
        YES(is_iterator, mov);
        YES(is_iterator, back);
        YES(is_non_pointer_iterator, rev_ptr);
        YES(is_non_pointer_iterator, mov);
        YES(is_non_pointer_iterator, back);
        NO(is_input_iterator, back);
        NO(is_forward_iterator, back);
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_random_access_iterator, rev_ptr);
        YES(is_bidirectional_iterator, rev_list);
        NO(is_random_access_iterator, rev_list);
        YES(is_random_access_iterator, mov);
        YES(is_iterator_of, rev_ptr, int);
        YES(is_iterator_of, mov, std::string);
#endif
    }
}

//=============================================================================
// is_contiguous_iterator
//=============================================================================

VX_TEST_CASE(traits_contiguous_iterator_of)
{
    using own = vx::detail::pointer_iterator<Trivial, int>;
    using own_const = vx::detail::pointer_iterator<Trivial, const int>;
    using own_reverse = vx::detail::reverse_pointer_iterator<own>;

    YES(is_contiguous_iterator_of, int*, int);
    YES(is_contiguous_iterator_of, const int*, int); // const is ignored
    YES(is_contiguous_iterator_of, int*, const int);
    YES(is_contiguous_iterator_of, int* const, int);
    YES(is_contiguous_iterator_of, own, int);
    YES(is_contiguous_iterator_of, own_const, int);
    YES(is_contiguous_iterator_of, const own, int);

    NO(is_contiguous_iterator_of, own_reverse, int);
    NO(is_contiguous_iterator_of, volatile int*, int);
    NO(is_contiguous_iterator_of, int*, long); // same size on some targets, still another type
    NO(is_contiguous_iterator_of, int*, unsigned);
    NO(is_contiguous_iterator_of, std::list<int>::iterator, int);
    NO(is_contiguous_iterator_of, void*, void);
    NO(is_contiguous_iterator_of, int, int);

#if defined(__cpp_lib_concepts)
    YES(is_contiguous_iterator_of, std::vector<int>::iterator, int);
    YES(is_contiguous_iterator_of, std::vector<int>::const_iterator, int);
    NO(is_contiguous_iterator_of, std::vector<bool>::iterator, bool);
#endif
}

VX_TEST_CASE(traits_contiguous_iterator)
{
    VX_SECTION("pointers");
    {
        YES(is_contiguous_iterator, int*);
        YES(is_contiguous_iterator, const int*);
        YES(is_contiguous_iterator, volatile int*);
        YES(is_contiguous_iterator, Trivial*);
        YES(is_contiguous_iterator, int**);
        YES(is_contiguous_iterator, int* const); // top-level cv ignored
        YES(is_contiguous_iterator, int* const volatile);
        NO(is_contiguous_iterator, void*); // not an object type
        NO(is_contiguous_iterator, fn_t*); // function pointers aren't iterators
        NO(is_contiguous_iterator, int HasMembers::*);
    }

    VX_SECTION("not contiguous");
    {
        NO(is_contiguous_iterator, std::list<int>::iterator);
        NO(is_contiguous_iterator, std::forward_list<int>::iterator);
        NO(is_contiguous_iterator, std::istream_iterator<int>);
        NO(is_contiguous_iterator, std::ostream_iterator<int>);
        NO(is_contiguous_iterator, MyFwdIter);
        NO(is_contiguous_iterator, int);
        NO(is_contiguous_iterator, void);
        NO(is_contiguous_iterator, Trivial);
        NO(is_contiguous_iterator, std::vector<int>);
        NO(is_contiguous_iterator, int[3]);
    }

    VX_SECTION("opt-in specialization");
    {
        YES(is_contiguous_iterator, OptInIter);
    }

#if defined(__cpp_lib_concepts)
    VX_SECTION("std::contiguous_iterator is honored (C++20)");
    {
        YES(is_contiguous_iterator, std::vector<int>::iterator);
        YES(is_contiguous_iterator, std::vector<int>::const_iterator);
        YES(is_contiguous_iterator, std::string::iterator);
        YES(is_contiguous_iterator, std::array<int, 4>::iterator);
        NO(is_contiguous_iterator, std::deque<int>::iterator);
    }
#endif
}

//=============================================================================
// character, contiguous pair and volatile iterator traits
//=============================================================================

VX_STATIC_CHECK(vx::traits::is_character_iterator<const char*>::value);
VX_STATIC_CHECK(vx::traits::is_char_iter<std::wstring::iterator>::value);
VX_STATIC_CHECK(!vx::traits::is_character_iterator<int*>::value);
VX_STATIC_CHECK(!vx::traits::is_character_iterator<int>::value);
VX_STATIC_CHECK(vx::traits::is_character_forward_iterator<std::list<char>::iterator>::value);
VX_STATIC_CHECK(vx::traits::is_char_forward_iter<char16_t*>::value);
VX_STATIC_CHECK(vx::traits::is_character_iterator<std::istreambuf_iterator<char>>::value);
VX_STATIC_CHECK(!vx::traits::is_character_forward_iterator<std::istreambuf_iterator<char>>::value);

VX_STATIC_CHECK(vx::traits::iterators_are_contiguous<int*, const char*>::value);
VX_STATIC_CHECK(!vx::traits::iterators_are_contiguous<int*, std::list<int>::iterator>::value);
VX_STATIC_CHECK(vx::traits::iterator_is_volatile<volatile int*>::value);
VX_STATIC_CHECK(!vx::traits::iterator_is_volatile<const int*>::value);

//=============================================================================
// Range traits
//=============================================================================

VX_TEST_CASE(traits_range_types)
{
    VX_SECTION("range_iterator");
    {
        SAME(vx::traits::range_iterator_t<std::vector<int>>, std::vector<int>::iterator);
        SAME(vx::traits::range_iterator_t<std::vector<int>&>, std::vector<int>::iterator);
        SAME(vx::traits::range_iterator_t<std::vector<int>&&>, std::vector<int>::iterator);
        SAME(vx::traits::range_iterator_t<const std::vector<int>>, std::vector<int>::const_iterator);
        SAME(vx::traits::range_iterator_t<const std::vector<int>&>, std::vector<int>::const_iterator);
        SAME(vx::traits::range_iterator_t<std::list<int>>, std::list<int>::iterator);
        SAME(vx::traits::range_iterator_t<int[3]>, int*);
        SAME(vx::traits::range_iterator_t<const int[3]>, const int*);
        SAME(vx::traits::range_iterator_t<int (&)[3]>, int*);
        SAME(vx::traits::range_iterator_t<int[2][3]>, int (*)[3]);
        SAME(vx::traits::range_iterator_t<MemberRange>, int*);
        SAME(vx::traits::range_iterator_t<ConstOnlyRange>, const int*);
        SAME(vx::traits::range_iterator_t<AdlRange>, int*);
        SAME(vx::traits::range_iterator_t<SentinelRange>, int*);
        SAME(vx::traits::range_iterator<std::vector<int>>::type, std::vector<int>::iterator);

        // does not require a full iterable: only begin() must work
        SAME(vx::traits::range_iterator_t<OnlyBegin>, int*);

        YES(is_detected, vx::traits::range_iterator_t, std::vector<int>);
        NO(is_detected, vx::traits::range_iterator_t, int);
        NO(is_detected, vx::traits::range_iterator_t, int*);
        NO(is_detected, vx::traits::range_iterator_t, void);
        NO(is_detected, vx::traits::range_iterator_t, Trivial);
        NO(is_detected, vx::traits::range_iterator_t, const MemberRange);
    }

    VX_SECTION("range_sentinel");
    {
        SAME(vx::traits::range_sentinel_t<std::vector<int>>, std::vector<int>::iterator);
        SAME(vx::traits::range_sentinel_t<const std::vector<int>&>, std::vector<int>::const_iterator);
        SAME(vx::traits::range_sentinel_t<int[3]>, int*);
        SAME(vx::traits::range_sentinel_t<MemberRange>, int*);
        SAME(vx::traits::range_sentinel_t<AdlRange>, int*);
        SAME(vx::traits::range_sentinel_t<SentinelRange>, Sentinel);
        SAME(vx::traits::range_sentinel<SentinelRange>::type, Sentinel);

        YES(is_detected, vx::traits::range_sentinel_t, std::vector<int>);
        NO(is_detected, vx::traits::range_sentinel_t, OnlyBegin);
        NO(is_detected, vx::traits::range_sentinel_t, int);
        NO(is_detected, vx::traits::range_sentinel_t, Trivial);
    }

    VX_SECTION("range_value");
    {
        SAME(vx::traits::range_value_t<std::vector<int>>, int);
        SAME(vx::traits::range_value_t<const std::vector<int>&>, int); // cv stripped
        SAME(vx::traits::range_value_t<std::list<double>>, double);
        SAME(vx::traits::range_value_t<std::string>, char);
        SAME(vx::traits::range_value_t<std::vector<bool>>, bool);
        SAME(vx::traits::range_value_t<int[3]>, int);
        SAME(vx::traits::range_value_t<const int[3]>, int);
        SAME(vx::traits::range_value_t<int (&)[3]>, int);
        SAME(vx::traits::range_value_t<int[2][3]>, int[3]); // one level only
        SAME(vx::traits::range_value_t<MemberRange>, int);
        SAME(vx::traits::range_value_t<ConstOnlyRange>, int);
        SAME(vx::traits::range_value_t<AdlRange>, int); // no nested value_type needed
        SAME(vx::traits::range_value<std::vector<int>>::type, int);

        YES(is_detected, vx::traits::range_value_t, std::vector<int>);
        NO(is_detected, vx::traits::range_value_t, int);
        NO(is_detected, vx::traits::range_value_t, int*);
        NO(is_detected, vx::traits::range_value_t, void);
        NO(is_detected, vx::traits::range_value_t, Trivial);
    }

    VX_SECTION("range_reference");
    {
        SAME(vx::traits::range_reference_t<std::vector<int>>, int&);
        SAME(vx::traits::range_reference_t<std::vector<int>&>, int&);
        SAME(vx::traits::range_reference_t<const std::vector<int>>, const int&);
        SAME(vx::traits::range_reference_t<const std::vector<int>&>, const int&);
        SAME(vx::traits::range_reference_t<std::vector<bool>>, std::vector<bool>::reference); // proxy
        SAME(vx::traits::range_reference_t<int[3]>, int&);
        SAME(vx::traits::range_reference_t<const int[3]>, const int&);
        SAME(vx::traits::range_reference_t<MemberRange>, int&);
        SAME(vx::traits::range_reference_t<ConstOnlyRange>, const int&);
        SAME(vx::traits::range_reference<std::vector<int>>::type, int&);

        YES(is_detected, vx::traits::range_reference_t, std::vector<int>);
        NO(is_detected, vx::traits::range_reference_t, int);
        NO(is_detected, vx::traits::range_reference_t, Trivial);
    }
}

VX_TEST_CASE(traits_is_random_access_iterable)
{
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
    VX_SECTION("random access ranges");
    {
        YES(is_random_access_iterable, std::vector<int>);
        YES(is_random_access_iterable, std::vector<int>&);
        YES(is_random_access_iterable, const std::vector<int>&);
        YES(is_random_access_iterable, std::array<int, 4>);
        YES(is_random_access_iterable, std::string);
        YES(is_random_access_iterable, int[3]);
        YES(is_random_access_iterable, int (&)[3]);
        YES(is_random_access_iterable, MemberRange);
        YES(is_random_access_iterable, ConstOnlyRange);
        YES(is_random_access_iterable, AdlRange);
    }
#endif

    VX_SECTION("not random access");
    {
        NO(is_random_access_iterable, std::list<int>);
        NO(is_random_access_iterable, std::forward_list<int>);
        NO(is_random_access_iterable, const std::list<int>&);
    }

    VX_SECTION("not iterable");
    {
        NO(is_random_access_iterable, int);
        NO(is_random_access_iterable, int*);
        NO(is_random_access_iterable, void);
        NO(is_random_access_iterable, Trivial);
        NO(is_random_access_iterable, OnlyBegin);
        NO(is_random_access_iterable, VoidPtrRange);
        NO(is_random_access_iterable, NoIncRange);
        NO(is_random_access_iterable, NoCmpRange);
        NO(is_random_access_iterable, const MemberRange);
    }
}

VX_TEST_CASE(test_advance)
{
    std::list<int> l = { 1, 2, 3 };
    auto it = l.begin();
    vx::advance(it, 2);
    VX_CHECK(*it == 3);
    vx::advance(it, -1);
    VX_CHECK(*it == 2);
}

//=============================================================================
// container iterators
//=============================================================================

struct counting_base
{
    int a;
};

struct counting_derived : counting_base
{
    int b;
};

template <typename T>
using pointer_it = vx::detail::pointer_iterator<Trivial, T>;

template <typename T>
using reverse_pointer_it = vx::detail::reverse_pointer_iterator<pointer_it<T>>;

VX_TEST_CASE(test_pointer_iterator_conversions)
{
    // adds const, and nothing else
    VX_STATIC_CHECK((std::is_convertible<pointer_it<int>, pointer_it<const int>>::value));
    VX_STATIC_CHECK((!std::is_convertible<pointer_it<const int>, pointer_it<int>>::value));
    VX_STATIC_CHECK((!std::is_assignable<pointer_it<int>&, pointer_it<const int>>::value));
    VX_STATIC_CHECK((!std::is_convertible<pointer_it<int>, pointer_it<long>>::value));
    VX_STATIC_CHECK((!std::is_convertible<pointer_it<counting_derived>, pointer_it<counting_base>>::value));

    VX_STATIC_CHECK((std::is_convertible<reverse_pointer_it<int>, reverse_pointer_it<const int>>::value));
    VX_STATIC_CHECK((!std::is_convertible<reverse_pointer_it<const int>, reverse_pointer_it<int>>::value));
}

VX_TEST_CASE(test_pointer_iterator_types)
{
    // std algorithms declare variables of this type, so it must not be const
    VX_STATIC_CHECK((std::is_same<std::iterator_traits<pointer_it<const int>>::value_type, int>::value));
    VX_STATIC_CHECK((std::is_same<std::iterator_traits<pointer_it<const int>>::reference, const int&>::value));
    VX_STATIC_CHECK((std::is_same<std::iterator_traits<pointer_it<const int>>::pointer, const int*>::value));
    VX_STATIC_CHECK((std::is_same<std::iterator_traits<reverse_pointer_it<const int>>::value_type, int>::value));
    VX_STATIC_CHECK((std::is_same<std::iterator_traits<reverse_pointer_it<const int>>::reference, const int&>::value));

    const int a[3] = { 1, 2, 3 };
    int sums[3] = {};
    std::partial_sum(pointer_it<const int>(a), pointer_it<const int>(a + 3), sums);
    VX_CHECK(sums[0] == 1 && sums[1] == 3 && sums[2] == 6);

#if defined(__cpp_lib_concepts)
    VX_STATIC_CHECK(std::contiguous_iterator<pointer_it<int>>);
    VX_STATIC_CHECK(std::contiguous_iterator<pointer_it<const int>>);
    VX_STATIC_CHECK(std::random_access_iterator<reverse_pointer_it<int>>);
    VX_STATIC_CHECK(!std::contiguous_iterator<reverse_pointer_it<int>>);
#endif
}

//=============================================================================
// constexpr
//=============================================================================

// forwards and backwards through the same numbers with every operator
template <typename IT>
constexpr bool walks_over_1_to_4(IT first, IT last)
{
    int sum = 0;
    for (IT it = first; it != last; ++it)
    {
        sum = sum * 10 + *it;
    }

    IT it = first;
    it += 3;
    const bool back = *it == 4 && *--it == 3 && *(it - 1) == 2 && *(first + 1) == 2 && first[2] == 3;
    it -= 2;
    return sum == 1234 && back && it == first && last - first == 4 && first < last && last >= first;
}

constexpr int up[4] = { 1, 2, 3, 4 };
constexpr int down[4] = { 4, 3, 2, 1 };

VX_STATIC_CHECK(walks_over_1_to_4(vx::move_iterator<const int*>(up), vx::move_iterator<const int*>(up + 4)));
VX_STATIC_CHECK(walks_over_1_to_4(vx::make_reverse_iterator(down + 4), vx::make_reverse_iterator(down + 0)));
VX_STATIC_CHECK(walks_over_1_to_4(pointer_it<const int>(up), pointer_it<const int>(up + 4)));
VX_STATIC_CHECK(walks_over_1_to_4(reverse_pointer_it<const int>(pointer_it<const int>(down + 4)), reverse_pointer_it<const int>(pointer_it<const int>(down))));

//=============================================================================
// back inserter, containers that report errors
//=============================================================================

struct push_result
{
    bool ok;

    explicit operator bool() const
    { return ok; }
};

struct reporting_container
{
    using value_type = int;

    std::vector<int> v;

    push_result push_back(const int& x)
    {
        v.push_back(x);
        return { true };
    }
};

// what it returns is not an error, even if it is 0
struct returns_reference
{
    using value_type = int;

    std::vector<int> v;

    int& push_back(const int& x)
    {
        v.push_back(x);
        return v.back();
    }
};

VX_TEST_CASE(test_back_inserter_results)
{
    const int src[3] = { 1, 0, 2 };

    reporting_container a;
    std::copy(src, src + 3, vx::back_inserter(a));
    VX_CHECK((a.v == std::vector<int>{ 1, 0, 2 }));

    returns_reference b;
    std::copy(src, src + 3, vx::back_inserter(b));
    VX_CHECK((b.v == std::vector<int>{ 1, 0, 2 }));
}

VX_TEST_CASE(test_unwrap)
{
    int a[3] = { 1, 2, 3 };
    const auto it = pointer_it<int>(a + 1);

    VX_STATIC_CHECK((std::is_same<decltype(vx::unwrap(a + 1)), int*>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::unwrap(it)), int*>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::unwrap(pointer_it<const int>(a))), const int*>::value));
    VX_CHECK(vx::unwrap(a + 1) == a + 1);
    VX_CHECK(vx::unwrap(it) == a + 1);

    // these walk in another order or through nodes, so they stay what they are
    const reverse_pointer_it<int> r(it);
    VX_STATIC_CHECK((std::is_same<decltype(vx::unwrap(r)), reverse_pointer_it<int>>::value));
    VX_CHECK(vx::unwrap(r) == r);

    std::list<int> l{ 1, 2 };
    VX_STATIC_CHECK((std::is_same<decltype(vx::unwrap(l.begin())), std::list<int>::iterator>::value));
    VX_CHECK(vx::unwrap(l.begin()) == l.begin());
}

VX_TEST_CASE(test_prev_reexport)
{
    const int a[3] = { 1, 2, 3 };
    VX_CHECK(vx::prev(a + 3) == a + 2);
    VX_CHECK(vx::prev(a + 3, 2) == a + 1);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
