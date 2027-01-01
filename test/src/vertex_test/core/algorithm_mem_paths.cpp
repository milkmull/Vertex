// Checks WHICH path the algorithms take, not only what they return. Checks are
// non-fatal so one run lists every wrong path.

#include "vertex/config/warnings.hpp"

// Signed and unsigned values are compared on purpose. The warnings are in the headers.
VX_WARNING_DISABLE("-Wsign-compare", 4018 4389)

#include "vertex_test/core/mem_call_counter.hpp"

#include <algorithm>
#include <functional>
#include <list>
#include <vector>

#include "vertex/core/algorithm.hpp"
#include "vertex/core/container/vector.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"

namespace rng = vx::range;

namespace {

template <typename T>
using vec = vx::basic_vector<T, vx::mem::default_allocator<T>>;

enum class color : unsigned char
{
    red = 1,
    green = 2,
    blue = 200
};

enum class level : int
{
    low = -1,
    high = 1
};

// Compares equal to everything: comparing its bytes would be wrong.
enum class fuzzy : unsigned char
{
    a,
    b
};

constexpr bool operator==(fuzzy, fuzzy)
{ return true; }

// Ordered backwards: ordering its bytes would be wrong.
enum class backwards : unsigned char
{
    a,
    b
};

constexpr bool operator<(backwards l, backwards r)
{ return static_cast<unsigned char>(l) > static_cast<unsigned char>(r); }

struct pod
{
    int a;
    int b;
};

// Trivial to construct, but assignment does something.
struct custom_assign
{
    int value;

    custom_assign() = default;
    custom_assign(const custom_assign&) = default;
    custom_assign& operator=(const custom_assign& o)
    {
        value = o.value + 100;
        return *this;
    }
};

// Trivial to assign, but construction does something.
struct custom_construct
{
    int value;

    custom_construct() = default;
    custom_construct(const custom_construct& o) : value(o.value + 100) {}
    custom_construct& operator=(const custom_construct&) = default;
};

// Trivial to move, but not to copy.
struct custom_copy
{
    int value;

    custom_copy() = default;
    custom_copy(const custom_copy& o) : value(o.value + 100) {}
    custom_copy(custom_copy&&) = default;
    custom_copy& operator=(const custom_copy& o)
    {
        value = o.value + 100;
        return *this;
    }
    custom_copy& operator=(custom_copy&&) = default;
};

// Trivial to copy, but the destructor does something.
struct custom_destroy
{
    static int destroyed;
    int value;

    custom_destroy() = default;
    custom_destroy(const custom_destroy&) = default;
    custom_destroy& operator=(const custom_destroy&) = default;
    ~custom_destroy()
    { ++destroyed; }
};

int custom_destroy::destroyed = 0;

// Derives from equal_to but means something else.
struct never_equal : vx::equal_to<int>
{
    constexpr bool operator()(int, int) const
    { return false; }
};

template <typename T>
int byte_of(const T& x)
{ return *reinterpret_cast<const unsigned char*>(&x); }

} // namespace

//=============================================================================
// traits
//=============================================================================

namespace tr = vx::traits;

// the order is <source, destination>
VX_STATIC_CHECK(tr::memmove_copy_assign_is_safe<const bool*, unsigned char*>::value);
VX_STATIC_CHECK(!tr::memmove_copy_assign_is_safe<const unsigned char*, bool*>::value);
VX_STATIC_CHECK(tr::memmove_copy_assign_is_safe<int**, const int**>::value);
VX_STATIC_CHECK(!tr::memmove_copy_assign_is_safe<const int**, int**>::value);
VX_STATIC_CHECK(!tr::memmove_copy_assign_is_safe<const int*, const int*>::value);
VX_STATIC_CHECK(!tr::memmove_copy_assign_is_safe<const int*, float*>::value);
VX_STATIC_CHECK(!tr::memmove_copy_assign_is_safe<const int*, volatile int*>::value);

VX_STATIC_CHECK(!tr::memmove_copy_assign_is_safe<custom_assign*>::value);
VX_STATIC_CHECK(tr::memmove_copy_construct_is_safe<custom_assign*>::value);
VX_STATIC_CHECK(tr::memmove_relocate_is_safe<custom_assign*>::value);
VX_STATIC_CHECK(!tr::memmove_swap_is_safe<custom_assign*>::value);
VX_STATIC_CHECK(tr::memmove_copy_assign_is_safe<custom_construct*>::value);
VX_STATIC_CHECK(!tr::memmove_copy_construct_is_safe<custom_construct*>::value);
VX_STATIC_CHECK(!tr::memmove_copy_assign_is_safe<custom_copy*>::value);
VX_STATIC_CHECK(tr::memmove_move_assign_is_safe<custom_copy*>::value);
VX_STATIC_CHECK(tr::memmove_swap_is_safe<custom_copy*>::value);
VX_STATIC_CHECK(!tr::memmove_relocate_is_safe<custom_destroy*>::value);
VX_STATIC_CHECK(!tr::memmove_swap_is_safe<int*, unsigned*>::value);
VX_STATIC_CHECK(!tr::memmove_swap_is_safe<std::list<int>::iterator>::value);

VX_STATIC_CHECK(tr::is_contiguous_iterator<vec<int>::iterator>::value);
VX_STATIC_CHECK(tr::is_contiguous_iterator<const vec<int>::const_iterator>::value);
VX_STATIC_CHECK(!tr::is_contiguous_iterator<vec<int>::reverse_iterator>::value);

VX_STATIC_CHECK(tr::memcmp_equal_is_safe<color*, const color*>::value);
VX_STATIC_CHECK(!tr::memcmp_equal_is_safe<fuzzy*, fuzzy*>::value);
VX_STATIC_CHECK(!tr::memcmp_equal_is_safe<float*, float*>::value);
VX_STATIC_CHECK(!tr::memcmp_equal_is_safe<int*, int*, never_equal>::value);
VX_STATIC_CHECK(tr::memcmp_lexicographical_is_safe<color*, color*>::value);
VX_STATIC_CHECK(tr::memcmp_lexicographical_is_safe<bool*, unsigned char*>::value);
VX_STATIC_CHECK(!tr::memcmp_lexicographical_is_safe<backwards*, backwards*>::value);
VX_STATIC_CHECK(!tr::memcmp_lexicographical_is_safe<signed char*, signed char*>::value);
VX_STATIC_CHECK(!tr::memcmp_lexicographical_is_safe<unsigned*, unsigned*>::value);

// constant evaluation never reaches the mem functions
#if VX_HAVE_IS_CONSTANT_EVALUATED || __cplusplus >= 202002L
constexpr bool algorithms_work_in_constexpr()
{
    unsigned char a[3] = { 1, 2, 3 };
    unsigned char b[3] = { 0, 0, 0 };
    rng::copy(b, a, 3);
    bool ok = rng::equal(a, b, 3, vx::equal_to<>{}) && rng::compare(a, b, 3, vx::greater<>{}) == 0;
    ok = ok && rng::find(a, 3, 2) == a + 1 && rng::mismatch(a, b, 3, vx::equal_to<>{}).first == a + 3;
    rng::fill(b, 3, 9);
    return ok && b[2] == 9 && rng::compare(a, b, 3) == -1;
}

VX_STATIC_CHECK(algorithms_work_in_constexpr());
#endif

//=============================================================================
// copy / move
//=============================================================================

VX_TEST_CASE(test_copy_takes_memmove)
{
    int a[4] = { 1, 2, 3, 4 };
    int b[4] = {};
    const int* ca = a;

    VX_CHECK_FAST(move, rng::copy(b, a, 4));
    VX_CHECK_FAST(move, rng::copy(b, ca, ca + 4));
    VX_CHECK_FAST(move, rng::copy_n(b, ca, 4));
    VX_CHECK_FAST(move, rng::move(b, a, 4));
    VX_CHECK_FAST(move, rng::move(b, a, a + 4));
    VX_CHECK_FAST(move, rng::move_n(b, a, 4));
    VX_CHECK_FAST(move, rng::copy_backward(b + 4, a, 4));
    VX_CHECK_FAST(move, rng::copy_backward(b + 4, a, a + 4));
    VX_CHECK_FAST(move, rng::move_backward(b + 4, a, 4));
    VX_CHECK_FAST(move, rng::move_backward(b + 4, a, a + 4));
    VX_CHECK_FAST(copy, rng::copy_uninitialized(b, a, 4));
    VX_CHECK_FAST(copy, rng::copy_uninitialized(b, a, a + 4));
    VX_CHECK_FAST(copy, rng::copy_uninitialized_n(b, a, 4));
    VX_CHECK_FAST(move, rng::move_uninitialized(b, a, 4));
    VX_CHECK_FAST(move, rng::move_uninitialized(b, a, a + 4));
    VX_CHECK_FAST(move, rng::relocate(b, a, 4));
    VX_CHECK_FAST(move, rng::relocate(b, a, a + 4));
    VX_CHECK(rng::equal(a, b, 4));

    pod p[2] = { { 1, 2 }, { 3, 4 } };
    pod q[2] = {};
    VX_CHECK_FAST(move, rng::copy(q, p, 2));
    VX_CHECK_FAST(move, rng::copy(q, p, p + 2));
    VX_CHECK(q[1].a == 3 && q[1].b == 4);
}

VX_TEST_CASE(test_copy_converting_takes_memmove)
{
    int a[2] = { -1, 2 };
    unsigned u[2] = {};
    VX_CHECK_FAST(move, rng::copy(u, a, a + 2));
    VX_CHECK(u[0] == static_cast<unsigned>(-1) && u[1] == 2);

    // bool to a byte is a bit copy, a byte to bool is not
    const bool flags[2] = { true, false };
    unsigned char bytes[2] = { 9, 9 };
    VX_CHECK_FAST(move, rng::copy(bytes, flags, flags + 2));
    VX_CHECK(bytes[0] == 1 && bytes[1] == 0);

    // adding const or going to void* keeps the address
    int x = 0;
    int* ptrs[2] = { &x, nullptr };
    const int* cptrs[2] = {};
    void* vptrs[2] = {};
    VX_CHECK_FAST(move, rng::copy(cptrs, ptrs, ptrs + 2));
    VX_CHECK_FAST(move, rng::copy(vptrs, ptrs, ptrs + 2));
    VX_CHECK(cptrs[0] == &x && vptrs[0] == &x);
}

VX_TEST_CASE(test_copy_move_iterator_takes_memmove)
{
    int a[2] = { 1, 2 };
    int b[2] = {};
    const vx::move_iterator<int*> first(a);
    const vx::move_iterator<int*> last(a + 2);
    VX_CHECK_FAST(move, rng::copy(b, first, last));
    VX_CHECK(b[0] == 1 && b[1] == 2);
    VX_CHECK_FAST(copy, rng::copy_uninitialized(b, first, last));

    // the source elements must be moved, not copied
    custom_copy m[1];
    custom_copy n[1];
    m[0].value = 1;
    const vx::move_iterator<custom_copy*> mfirst(m);
    rng::copy(n, mfirst, mfirst + 1);
    VX_SOFT_CHECK(n[0].value == 1);
    rng::copy_n(n, mfirst, 1);
    VX_SOFT_CHECK(n[0].value == 1);
}

VX_TEST_CASE(test_copy_to_bool_converts)
{
    const unsigned char src[2] = { 2, 0 };
    bool dst[2] = {};
    VX_CHECK_LOOP(rng::copy(dst, src, src + 2));
    VX_CHECK(byte_of(dst[0]) == 1 && byte_of(dst[1]) == 0);
}

VX_TEST_CASE(test_copy_uses_custom_assignment)
{
    custom_assign a[3];
    custom_assign b[3];
    const auto reset = [&a, &b]()
    {
        for (int i = 0; i < 3; ++i)
        {
            a[i].value = i;
            b[i].value = -1;
        }
    };

    reset();
    VX_CHECK_LOOP(rng::copy(b, a, 1));
    VX_SOFT_CHECK(b[0].value == 100);
    reset();
    VX_CHECK_LOOP(rng::copy(b, a, a + 1));
    VX_SOFT_CHECK(b[0].value == 100);
    reset();
    VX_CHECK_LOOP(rng::copy_n(b, a + 0, 1));
    VX_SOFT_CHECK(b[0].value == 100);
    reset();
    VX_CHECK_LOOP(rng::move(b, a, 1));
    VX_SOFT_CHECK(b[0].value == 100);
    reset();
    VX_CHECK_LOOP(rng::copy_backward(b + 1, a, 1));
    VX_SOFT_CHECK(b[0].value == 100);
    reset();
    VX_CHECK_LOOP(rng::move_backward(b + 1, a, 1));
    VX_SOFT_CHECK(b[0].value == 100);
    reset();
    VX_CHECK_LOOP(rng::shift_forward(a, a + 1, 1));
    VX_SOFT_CHECK(a[1].value == 100);
    reset();
    VX_CHECK_LOOP(rng::shift_backward(a + 1, a + 2, 1));
    VX_SOFT_CHECK(a[0].value == 101);
    reset();
    VX_CHECK_LOOP(rng::swap(a, b, 1));
    VX_SOFT_CHECK(a[0].value == 99 && b[0].value == 100);
    reset();
    VX_CHECK_LOOP(rng::rotate(a, 2, 1));
    VX_SOFT_CHECK(a[0].value >= 100);

    // construction is still trivial
    reset();
    VX_CHECK_FAST(copy, rng::copy_uninitialized(b, a, 1));
    VX_CHECK_FAST(move, rng::move_uninitialized(b, a, 1));
    VX_CHECK_FAST(move, rng::relocate(b, a, 1));
    VX_SOFT_CHECK(b[0].value == 0);
}

VX_TEST_CASE(test_copy_uses_custom_construction)
{
    custom_construct a[1];
    custom_construct b[1];
    a[0].value = 1;

    VX_CHECK_LOOP(rng::copy_uninitialized(b, a, 1));
    VX_SOFT_CHECK(b[0].value == 101);
    VX_CHECK_LOOP(rng::relocate(b, a, 1));
    VX_SOFT_CHECK(b[0].value == 101);

    // assignment is still trivial
    VX_CHECK_FAST(move, rng::copy(b, a, 1));
    VX_CHECK_FAST(move, rng::copy(b, a, a + 1));
    VX_CHECK_FAST(move, rng::move(b, a, 1));
    VX_SOFT_CHECK(b[0].value == 1);
}

VX_TEST_CASE(test_trivial_move_takes_memmove)
{
    custom_copy a[2];
    custom_copy b[2];
    a[0].value = 1;
    a[1].value = 2;

    VX_CHECK_FAST(move, rng::move(b, a, 1));
    VX_SOFT_CHECK(b[0].value == 1);
    VX_CHECK_FAST(move, rng::move(b, a, a + 1));
    VX_CHECK_FAST(move, rng::move_backward(b + 1, a, 1));
    VX_CHECK_FAST(move, rng::move_uninitialized(b, a, 1));
    VX_CHECK_FAST(move, rng::relocate(b, a, 1));
    VX_CHECK_FAST(swap, rng::swap(a, b, 1));
    VX_CHECK_FAST(rotate, rng::rotate(a, 2, 1));

    VX_CHECK_LOOP(rng::copy(b, a, 1));
    VX_SOFT_CHECK(b[0].value == a[0].value + 100);
}

VX_TEST_CASE(test_relocate_runs_destructors)
{
    alignas(custom_destroy) unsigned char raw_a[sizeof(custom_destroy) * 2];
    alignas(custom_destroy) unsigned char raw_b[sizeof(custom_destroy) * 2];
    custom_destroy* a = reinterpret_cast<custom_destroy*>(raw_a);
    custom_destroy* b = reinterpret_cast<custom_destroy*>(raw_b);
    rng::construct(a, 2);

    custom_destroy::destroyed = 0;
    rng::relocate(b, a, 2);
    VX_SOFT_CHECK(custom_destroy::destroyed == 2);
    rng::destroy(b, 2);
}

VX_TEST_CASE(test_shift_swap_rotate_take_mem_paths)
{
    int a[4] = { 1, 2, 3, 4 };
    int b[4] = {};
    VX_CHECK_FAST(move, rng::shift_forward(a, a + 2, 2));
    VX_CHECK_FAST(move, rng::shift_backward(a + 2, a + 4, 2));
    VX_CHECK_FAST(move, rng::shift_forward_uninitialized(a, a + 2, 2));
    VX_CHECK_FAST(move, rng::shift_backward_uninitialized(a + 2, a + 4, 2));
    VX_CHECK_FAST(swap, rng::swap(a, b, 4));
    VX_CHECK_FAST(swap, rng::swap(a, a + 4, b));
    VX_CHECK_FAST(rotate, rng::rotate(a, 4, 1));
    VX_CHECK_FAST(rotate, rng::rotate(a, a + 1, a + 4));

    char c[4] = { 1, 2, 3, 4 };
    VX_CHECK_FAST(reverse_bytes, rng::reverse(c, 4));
    VX_CHECK_FAST(reverse_bytes, rng::reverse(c, c + 4));
    VX_CHECK_LOOP(rng::reverse(a, 4)); // would also reverse the bytes of each int
}

VX_TEST_CASE(test_volatile_takes_loops)
{
    volatile int a[2] = { 1, 2 };
    int b[2] = {};
    VX_CHECK_LOOP(rng::copy(b, a, a + 2));
    VX_CHECK_LOOP(rng::copy(a, b, b + 2));
    VX_CHECK_LOOP(rng::fill(a, 2, 0));
    VX_CHECK_LOOP(rng::equal(a, a + 2, b));
}

//=============================================================================
// container iterators
//=============================================================================

VX_TEST_CASE(test_container_iterators_take_mem_paths)
{
    vec<int> a(4, 1);
    vec<int> b(4, 2);
    const vec<int>& ca = a;
    a[2] = 3;

    VX_CHECK_FAST(move, rng::copy(b.begin(), a.begin(), a.end()));
    VX_CHECK_FAST(move, rng::copy(b.begin(), ca.begin(), ca.end()));
    VX_CHECK_FAST(move, rng::copy_n(b.begin(), ca.begin(), 4));
    VX_CHECK_FAST(move, rng::copy_backward(b.end(), a.begin(), a.end()));
    VX_CHECK_FAST(copy, rng::copy_uninitialized(b.begin(), a.begin(), a.end()));
    VX_CHECK_FAST(compare, rng::equal(a.begin(), a.end(), b.begin()));
    VX_CHECK_FAST(compare, rng::equal(ca.begin(), ca.end(), b.begin(), b.end()));
    VX_CHECK_FAST(swap, rng::swap(a.begin(), a.end(), b.begin()));
    VX_CHECK_FAST(rotate, rng::rotate(a.begin(), a.begin() + 1, a.end()));
    VX_CHECK_FAST(set, rng::fill(a.begin(), a.end(), 0));
    VX_CHECK_FAST(set, rng::fill_n(a.begin(), 4, 0));

    // const structs: the element type of a const_iterator is itself const
    vec<pod> p(2, pod{ 1, 2 });
    vec<pod> q(2, pod{ 3, 4 });
    const vec<pod>& cp = p;
    VX_CHECK_FAST(move, rng::copy(q.begin(), cp.begin(), cp.end()));

    vec<unsigned char> bytes(4);
    const vec<unsigned char>& cbytes = bytes;
    const unsigned char five = 5;
    VX_CHECK_FAST(set, rng::fill(bytes.begin(), bytes.end(), five));
    VX_CHECK_FAST(find, rng::find(bytes.begin(), bytes.end(), five));
    VX_CHECK_FAST(find, rng::find(cbytes.begin(), cbytes.end(), five));
    VX_CHECK_FAST(compare, rng::compare(bytes.begin(), bytes.end(), cbytes.begin(), cbytes.end()));

    // reversed ranges are not contiguous
    VX_CHECK_LOOP(rng::copy(b.begin(), a.rbegin(), a.rend()));
    VX_CHECK_LOOP(rng::equal(a.rbegin(), a.rend(), b.rbegin()));

    const std::list<int> l(4, 1);
    VX_CHECK_LOOP(rng::copy(b.begin(), l.begin(), l.end()));
}

//=============================================================================
// fill
//=============================================================================

VX_TEST_CASE(test_fill_takes_memset)
{
    unsigned char bytes[4] = {};
    const unsigned char seven = 7;
    VX_CHECK_FAST(set, rng::fill(bytes, 4, seven));
    VX_CHECK_FAST(set, rng::fill(bytes, bytes + 4, 7));
    VX_CHECK_FAST(set, rng::fill_n(bytes, 4, seven));
    VX_CHECK_FAST(set, rng::fill_uninitialized(bytes, 4, seven));
    VX_CHECK(bytes[0] == 7 && bytes[3] == 7);

    color colors[2] = {};
    VX_CHECK_FAST(set, rng::fill(colors, 2, color::blue));
    VX_CHECK(colors[0] == color::blue && colors[1] == color::blue);

    int ints[2] = { 1, 1 };
    float floats[2] = { 1, 1 };
    int* ptrs[2] = { ints, ints };
    VX_CHECK_FAST(set, rng::fill(ints, 2, 0));
    VX_CHECK_FAST(set, rng::fill_uninitialized(ints, 2, 0));
    VX_CHECK_FAST(set, rng::fill(floats, 2, 0.0f));
    VX_CHECK_FAST(set, rng::fill(ptrs, 2, nullptr));
    VX_CHECK(ints[1] == 0 && floats[1] == 0.0f && ptrs[1] == nullptr);

    VX_CHECK_LOOP(rng::fill(ints, 2, 5));
    VX_CHECK(ints[0] == 5 && ints[1] == 5);

    // -0.0 has a sign bit
    vx::test::mem_calls() = {};
    rng::fill(floats, 2, -0.0f);
    VX_CHECK(vx::test::mem_calls().set == 0);
    VX_CHECK(1.0f / floats[1] < 0.0f);
}

VX_TEST_CASE(test_fill_bool_converts)
{
    bool b[2] = {};
    VX_CHECK_FAST(set, rng::fill(b, 2, true));
    VX_SOFT_CHECK(byte_of(b[1]) == 1);

    rng::fill(b, 2, 2);
    VX_SOFT_CHECK(byte_of(b[0]) == 1 && byte_of(b[1]) == 1);
    rng::fill(b, 2, 256);
    VX_SOFT_CHECK(byte_of(b[0]) == 1);
    rng::fill(b, 2, 0.5);
    VX_SOFT_CHECK(byte_of(b[0]) == 1);
    rng::fill_uninitialized(b, 2, 2);
    VX_SOFT_CHECK(byte_of(b[0]) == 1);
    rng::fill(b, b + 2, 0);
    VX_SOFT_CHECK(byte_of(b[0]) == 0 && byte_of(b[1]) == 0);
}

//=============================================================================
// equal / mismatch / search
//=============================================================================

VX_TEST_CASE(test_equal_takes_memcmp)
{
    int a[4] = { 1, 2, 3, 4 };
    int b[4] = { 1, 2, 3, 4 };
    int* pa[1] = { a };
    int* pb[1] = { a };
    vx::byte ba[2] = {};
    vx::byte bb[2] = {};
    VX_CHECK_FAST(compare, rng::equal(a, b, 4));
    VX_CHECK_FAST(compare, rng::equal(a, a + 4, b));
    VX_CHECK_FAST(compare, rng::equal(a, a + 4, b, b + 4));
    VX_CHECK_FAST(compare, rng::equal(pa, pb, 1));
    VX_CHECK_FAST(compare, rng::equal(ba, bb, 2));

    const color ca[2] = { color::red, color::blue };
    const color cb[2] = { color::red, color::green };
    const level la[1] = { level::low };
    const level lb[1] = { level::low };
    VX_CHECK_FAST(compare, rng::equal(ca, cb, 2));
    VX_CHECK_FAST(compare, rng::equal(la, lb, 1));
    VX_CHECK(!rng::equal(ca, cb, 2) && rng::equal(la, lb, 1));

    // 0.0 == -0.0, and NaN != NaN
    const float zero[1] = { 0.0f };
    const float negative[1] = { -0.0f };
    VX_CHECK_LOOP(rng::equal(zero, negative, 1));
    VX_CHECK(rng::equal(zero, negative, 1));

    // an overloaded operator== must be used
    const fuzzy fa[1] = { fuzzy::a };
    const fuzzy fb[1] = { fuzzy::b };
    VX_CHECK_LOOP(rng::equal(fa, fb, 1));
    VX_CHECK(rng::equal(fa, fb, 1));
}

VX_TEST_CASE(test_equal_to_predicate_takes_memcmp)
{
    std::vector<int> va(1000, 1);
    std::vector<int> vb(va);
    vb[777] = 2;
    const int* a = va.data();
    const int* b = vb.data();
    const size_t n = va.size();

    VX_CHECK_FAST(compare, rng::equal(a, b, n, vx::equal_to<>{}));
    VX_CHECK_FAST(compare, rng::equal(a, b, n, vx::equal_to<int>{}));
    VX_CHECK_FAST(compare, rng::equal(a, b, n, std::equal_to<int>{}));
    VX_CHECK_FAST(compare, rng::equal(a, a + n, b, vx::equal_to<>{}));
    VX_CHECK_FAST(compare, rng::mismatch(a, b, n));
    VX_CHECK_FAST(compare, rng::mismatch(a, b, n, vx::equal_to<>{}));
    VX_CHECK_FAST(compare, rng::mismatch(a, a + n, b, vx::equal_to<>{}));
    VX_CHECK(rng::mismatch(a, b, n, vx::equal_to<>{}).first == a + 777);
    VX_CHECK(rng::mismatch(a, a + n, b, vx::equal_to<>{}).second == b + 777);
    VX_CHECK(!rng::equal(a, b, n, vx::equal_to<>{}));

    const int needle[2] = { 1, 2 };
    VX_CHECK_FAST(compare, rng::search(b, n, needle, 2, vx::equal_to<>{}));
    VX_CHECK_FAST(compare, rng::find_end(b, n, needle, 2, vx::equal_to<>{}));
    VX_CHECK_FAST(compare, rng::search(b, b + n, needle, needle + 2, vx::equal_to<>{}));
    VX_CHECK_FAST(compare, rng::find_end(b, b + n, needle, needle + 2, vx::equal_to<>{}));
    VX_CHECK(rng::search(b, n, needle, 2, vx::equal_to<>{}) == b + 776);
    VX_CHECK(rng::find_end(b, n, needle, 2, vx::equal_to<>{}) == b + 776);
    VX_CHECK(rng::search(b, n, needle, 0, vx::equal_to<>{}) == b);
    VX_CHECK(rng::find_end(b, n, needle, 0, vx::equal_to<>{}) == b + n);

    // converting to float or to a narrower type is not a bit comparison
    VX_CHECK_LOOP(rng::equal(a, b, n, vx::equal_to<float>{}));
    const int wide[1] = { 0x10001 };
    const int narrow[1] = { 1 };
    VX_CHECK(rng::equal(wide, narrow, 1, [](short x, short y) { return x == y; }));
    VX_CHECK_LOOP(rng::equal(wide, narrow, 1, vx::equal_to<short>{}));

    // -1 == 65535 as shorts, but not once promoted to int
    const short s[1] = { -1 };
    const unsigned short u[1] = { 65535 };
    VX_CHECK_LOOP(rng::equal(s, u, 1));
    VX_CHECK(!rng::equal(s, u, 1));
    VX_CHECK(rng::equal(s, u, 1, vx::equal_to<short>{}));

    // other predicates are never replaced
    VX_CHECK_LOOP(rng::equal(a, a, 3, never_equal{}));
    VX_CHECK(!rng::equal(a, a, 3, never_equal{}));
    VX_CHECK_LOOP(rng::equal(a, a, 3, [](int, int) { return true; }));
}

//=============================================================================
// compare
//=============================================================================

VX_TEST_CASE(test_compare_takes_memcmp)
{
    const unsigned char a[3] = { 1, 2, 3 };
    const unsigned char b[3] = { 1, 200, 3 };
    VX_CHECK_FAST(compare, rng::compare(a, b, 3));
    VX_CHECK_FAST(compare, rng::compare(a, a + 3, b, b + 3));
    VX_CHECK_FAST(compare, rng::lexicographical_compare(a, a + 3, b, b + 3));
    VX_CHECK(rng::compare(a, b, 3) == -1 && rng::compare(b, a, 3) == 1 && rng::compare(a, a, 3) == 0);
    VX_CHECK(rng::compare(a, 2, a, 3) == -1 && rng::compare(a, 3, a, 2) == 1);

    // passing the default comparison explicitly changes nothing
    VX_CHECK_FAST(compare, rng::compare(a, b, 3, vx::less<>{}));
    VX_CHECK_FAST(compare, rng::compare(a, b, 3, vx::less<unsigned char>{}));
    VX_CHECK_FAST(compare, rng::compare(a, b, 3, std::less<>{}));
    VX_CHECK_FAST(compare, rng::compare(a, a + 3, b, b + 3, vx::less<>{}));
    VX_CHECK_FAST(compare, rng::lexicographical_compare(a, a + 3, b, b + 3, vx::less<>{}));

    // greater reverses the values but not the lengths
    VX_CHECK_FAST(compare, rng::compare(a, b, 3, vx::greater<>{}));
    VX_CHECK(rng::compare(a, b, 3, vx::greater<>{}) == 1 && rng::compare(b, a, 3, vx::greater<>{}) == -1);
    VX_CHECK(rng::compare(a, 2, a, 3, vx::greater<>{}) == -1);
    VX_CHECK(!rng::lexicographical_compare(a, a + 3, b, b + 3, vx::greater<>{}));
    VX_CHECK(rng::lexicographical_compare(a, a + 2, a, a + 3, vx::greater<>{}));

    const bool x[2] = { false, true };
    const bool y[2] = { true, false };
    VX_CHECK_FAST(compare, rng::compare(x, y, 2));
    VX_CHECK(rng::compare(x, y, 2) == -1 && rng::compare(y, x, 2) == 1);

    const color c[1] = { color::green };
    const color d[1] = { color::blue };
    VX_CHECK_FAST(compare, rng::compare(c, d, 1));
    VX_CHECK(rng::compare(c, d, 1) == -1);

    // negative values sort before positive ones
    const signed char neg[1] = { -1 };
    const signed char pos[1] = { 1 };
    VX_CHECK_LOOP(rng::compare(neg, pos, 1));
    VX_CHECK(rng::compare(neg, pos, 1) == -1);

    // overloaded operators must be used
    const backwards e[1] = { backwards::a };
    const backwards f[1] = { backwards::b };
    VX_CHECK_LOOP(rng::compare(e, f, 1));
    VX_CHECK(rng::compare(e, f, 1) == 1);
}

VX_TEST_CASE(test_compare_skips_equal_blocks)
{
    std::vector<int> va(1000, -1);
    std::vector<int> vb(va);
    vb[777] = 2;
    const int* a = va.data();
    const int* b = vb.data();

    VX_CHECK_FAST(compare, rng::compare(a, b, 1000));
    VX_CHECK_FAST(compare, rng::compare(a, a + 1000, b, b + 1000));
    VX_CHECK_FAST(compare, rng::compare(a, b, 1000, vx::less<>{}));
    VX_CHECK_FAST(compare, rng::compare(a, b, 1000, vx::greater<>{}));
    VX_CHECK(rng::compare(a, a + 1000, b, b + 1000) == -1);
    VX_CHECK(rng::compare(a, b, 1000, vx::greater<>{}) == 1);
    VX_CHECK(rng::compare(a, 1000, a, 999) == 1);
}

//=============================================================================
// find
//=============================================================================

VX_TEST_CASE(test_find_takes_memchr)
{
    const unsigned char a[4] = { 1, 2, 3, 255 };
    const char s[] = "abcd";
    VX_CHECK_FAST(find, rng::find(a, 4, static_cast<unsigned char>(3)));
    VX_CHECK_FAST(find, rng::find(a, a + 4, 3));
    VX_CHECK_FAST(find, rng::find(s, s + 4, 'c'));
    VX_CHECK(rng::find(a, 4, 3) == a + 2 && rng::find(s, s + 4, 'c') == s + 2);
    VX_CHECK(rng::find(a, 4, 9) == a + 4 && rng::find(a, 4, 259) == a + 4);

    // unique needles only need a find for the first element
    const char needle[] = "cd";
    VX_CHECK_FAST(find, rng::search(s, size_t(4), needle, size_t(2)));

    const color c[3] = { color::red, color::blue, color::green };
    VX_CHECK_FAST(find, rng::find(c, 3, color::blue));
    VX_CHECK_FAST(find, rng::find(c, c + 3, color::blue));
    VX_CHECK(rng::find(c, 3, color::blue) == c + 1);

    const vx::byte b[2] = { static_cast<vx::byte>(1), static_cast<vx::byte>(2) };
    VX_CHECK_FAST(find, rng::find(b, 2, static_cast<vx::byte>(2)));
    VX_CHECK(rng::find(b, 2, static_cast<vx::byte>(2)) == b + 1);

    const int ints[2] = { 1, 2 };
    VX_CHECK_LOOP(rng::find(ints, 2, 2));

    // an overloaded operator== must be used
    const fuzzy f[1] = { fuzzy::a };
    VX_CHECK_LOOP(rng::find(f, 1, fuzzy::b));
    VX_CHECK(rng::find(f, 1, fuzzy::b) == f);
}

// find must agree with == for every byte and every kind of value
template <typename T, typename U>
static bool find_matches_operator()
{
    for (int i = 0; i < 256; ++i)
    {
        const T element[1] = { static_cast<T>(static_cast<unsigned char>(i)) };

        for (int j = -300; j < 600; ++j)
        {
            const U value = static_cast<U>(j);
            const bool expected = element[0] == value;

            if ((rng::find(element, 1, value) == element) != expected)
            {
                return false;
            }
        }
    }

    return true;
}

VX_TEST_CASE(test_find_matches_operator_equal)
{
    VX_SOFT_CHECK(find_matches_operator<unsigned char, signed char>());
    VX_SOFT_CHECK(find_matches_operator<unsigned char, int>());
    VX_SOFT_CHECK(find_matches_operator<unsigned char, bool>());
    VX_SOFT_CHECK(find_matches_operator<signed char, unsigned char>());
    VX_SOFT_CHECK(find_matches_operator<signed char, int>());
    VX_SOFT_CHECK(find_matches_operator<signed char, unsigned>());
    VX_SOFT_CHECK(find_matches_operator<signed char, unsigned short>());
    VX_SOFT_CHECK(find_matches_operator<char, long long>());
    VX_SOFT_CHECK(find_matches_operator<bool, int>());
    VX_SOFT_CHECK(find_matches_operator<bool, unsigned char>());
}

//=============================================================================
// reverse iterators
//=============================================================================

// They have a ptr() too, but it is one past the element and walks the other way.

struct counted // not trivial, so nothing can be copied as bytes
{
    int value;

    counted(int v = 0)
        : value(v)
    {}

    counted(const counted& other)
        : value(other.value)
    {}

    counted& operator=(const counted& other)
    {
        value = other.value;
        return *this;
    }
};

VX_TEST_CASE(test_reverse_iterators_sort)
{
    for (size_t n = 0; n < 200; ++n)
    {
        vec<int> in(n);
        unsigned state = 12345u + static_cast<unsigned>(n);
        for (int& x : in)
        {
            state = state * 1664525u + 1013904223u;
            x = static_cast<int>((state >> 16) % 50);
        }

        std::vector<int> expected(in.begin(), in.end());
        std::sort(expected.begin(), expected.end(), std::greater<int>());
        const auto is_expected = [&](const vec<int>& v)
        { return std::equal(expected.begin(), expected.end(), v.begin(), v.end()); };

        vec<int> v = in;
        rng::sort(v.rbegin(), v.rend());
        VX_CHECK(is_expected(v));

        v = in;
        rng::stable_sort(v.rbegin(), v.rend());
        VX_CHECK(is_expected(v));

        v = in;
        rng::partial_sort(v.rbegin(), v.rend(), v.rend());
        VX_CHECK(is_expected(v));

        if (n != 0)
        {
            const size_t mid = n / 2;
            v = in;
            rng::nth_element(v.rbegin(), v.rbegin() + static_cast<ptrdiff_t>(mid), v.rend());
            VX_CHECK(v[n - 1 - mid] == expected[n - 1 - mid]);
        }

        v = in;
        rng::make_heap(v.rbegin(), v.rend());
        rng::sort_heap(v.rbegin(), v.rend());
        VX_CHECK(is_expected(v));

        v = in;
        for (size_t i = 1; i <= n; ++i)
        {
            rng::push_heap(v.rbegin(), v.rbegin() + static_cast<ptrdiff_t>(i));
        }
        for (size_t i = n; 0 < i; --i)
        {
            rng::pop_heap(v.rbegin(), v.rbegin() + static_cast<ptrdiff_t>(i));
        }
        VX_CHECK(is_expected(v));
    }
}

VX_TEST_CASE(test_reverse_iterators_uninitialized)
{
    // counted is trivially destructible, so writing over live objects is fine
    const counted src[2] = { 7, 8 };
    vec<counted> v(4);

    rng::copy_uninitialized(v.rbegin() + 1, src, src + 2);
    VX_CHECK(v[0].value == 0 && v[1].value == 8 && v[2].value == 7 && v[3].value == 0);

    rng::fill_uninitialized(v.rbegin() + 1, v.rbegin() + 3, src[0]);
    VX_CHECK(v[0].value == 0 && v[1].value == 7 && v[2].value == 7 && v[3].value == 0);

    for (auto it = v.rbegin(); it != v.rend(); ++it)
    {
        VX_CHECK(vx::mem::to_address(it) == &*it);
    }

    // still a plain pointer going forward, also one past the end
    VX_CHECK(vx::mem::to_address(v.begin()) == v.data());
    VX_CHECK(vx::mem::to_address(v.end()) == v.data() + 4);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
