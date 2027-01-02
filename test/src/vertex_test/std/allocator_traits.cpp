#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

#include "vertex/std/memory/allocator_traits.hpp" // header under test
#include "vertex/std/memory/default_allocator.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// test allocators
//=========================================================================

// Only what the contract requires: value_type, allocate, deallocate. Empty.
template <typename T>
struct empty_alloc
{
    using value_type = T;

    T* allocate(const size_t n) noexcept
    {
        return static_cast<T*>(os::heap::allocate(n * sizeof(T)));
    }

    void deallocate(T* p, const size_t n) noexcept
    {
        os::heap::deallocate(p, n * sizeof(T));
    }
};

// Same, with a second type parameter, to test the A<U, Rest...> rebind.
template <typename T, typename Tag>
struct tagged_alloc
{
    using value_type = T;

    T* allocate(const size_t n) noexcept
    {
        return static_cast<T*>(os::heap::allocate(n * sizeof(T)));
    }

    void deallocate(T* p, const size_t n) noexcept
    {
        os::heap::deallocate(p, n * sizeof(T));
    }
};

struct tag_a
{};

// Stateful: records the calls it receives.
template <typename T>
struct recording_alloc
{
    using value_type = T;

    int allocs = 0;
    int deallocs = 0;
    size_t last_n = 0;
    void* last_ptr = nullptr;

    T* allocate(const size_t n) noexcept
    {
        ++allocs;
        last_n = n;
        T* const p = static_cast<T*>(os::heap::allocate(n * sizeof(T)));
        last_ptr = p;
        return p;
    }

    void deallocate(T* p, const size_t n) noexcept
    {
        ++deallocs;
        last_n = n;
        last_ptr = p;
        os::heap::deallocate(p, n * sizeof(T));
    }
};

// A member rebind wins over the A<U, Rest...> pattern.
template <typename U>
struct rebind_target
{
    using value_type = U;
};

template <typename T>
struct rebind_member_alloc
{
    using value_type = T;

    template <typename U>
    struct rebind
    {
        using other = rebind_target<U>;
    };
};

// Every optional typedef customized, with distinct types where possible.
struct custom_ptr_tag
{};
struct custom_cptr_tag
{};
struct custom_vptr_tag
{};
struct custom_cvptr_tag
{};

template <typename T>
struct typedef_alloc
{
    using value_type = T;
    using pointer = custom_ptr_tag;
    using const_pointer = custom_cptr_tag;
    using void_pointer = custom_vptr_tag;
    using const_void_pointer = custom_cvptr_tag;
    using difference_type = int;
    using size_type = unsigned short; // narrow on purpose

    using propagate_on_container_copy_assignment = std::true_type;
    using propagate_on_container_move_assignment = std::true_type;
    using propagate_on_container_swap = std::true_type;
    using is_always_equal = std::false_type; // overrides is_empty
};

// Only difference_type given: size_type is derived from it.
template <typename T>
struct diff_only_alloc
{
    using value_type = T;
    using difference_type = short;
};

// Stateful, equality by id.
template <typename T>
struct stateful_alloc
{
    using value_type = T;
    int id;

    explicit stateful_alloc(const int i) noexcept : id(i)
    {}

    friend bool operator==(const stateful_alloc& a, const stateful_alloc& b) noexcept
    {
        return a.id == b.id;
    }
};

// Declares itself always-equal even though operator== says otherwise,
// so equal() must not call operator==.
template <typename T>
struct always_equal_alloc
{
    using value_type = T;
    using is_always_equal = std::true_type;
    int id;

    explicit always_equal_alloc(const int i) noexcept : id(i)
    {}

    friend bool operator==(const always_equal_alloc&, const always_equal_alloc&) noexcept
    {
        return false;
    }
};

// Provides its own construct/destroy/max_size/select_on_container_copy_construction.
template <typename T>
struct custom_ops_alloc
{
    using value_type = T;

    int id = 1;
    int constructs = 0;
    int destroys = 0;

    template <typename U, typename... Args>
    void construct(U* p, Args&&... args)
    {
        ++constructs;
        ::new (static_cast<void*>(p)) U(std::forward<Args>(args)...);
    }

    template <typename U>
    void destroy(U* p) noexcept
    {
        ++destroys;
        p->~U();
    }

    size_t max_size() const noexcept
    {
        return 1234;
    }

    custom_ops_alloc select_on_container_copy_construction() const
    {
        custom_ops_alloc copy;
        copy.id = id + 100;
        return copy;
    }
};

// A construct that only accepts (int*, int): other types must fall back.
struct int_only_construct_alloc
{
    using value_type = int;
    int constructs = 0;

    void construct(int* p, const int v)
    {
        ++constructs;
        *p = v * 2; // visibly different from the fallback
    }
};

// Copyable allocator with no select_on_container_copy_construction.
// Uses a stateful id so a copy is distinguishable from a default one.
template <typename T>
using plain_stateful = stateful_alloc<T>;

//=========================================================================
// helper types
//=========================================================================

int g_dtors = 0;

struct two_args
{
    int a;
    int b;
    two_args(const int a_, const int b_) : a(a_), b(b_)
    {}
    ~two_args()
    { ++g_dtors; }
};

struct three_bytes
{
    char data[3];
};

template <typename T>
using dalloc = mem::default_allocator<T>;

template <typename A>
using atraits = mem::allocator_traits<A>;

//=========================================================================
// compile-time checks
//=========================================================================

// ---- typedef defaults (default_allocator provides some, derives the rest)
using dt = atraits<dalloc<int>>;
VX_STATIC_CHECK((std::is_same<dt::allocator_type, dalloc<int>>::value));
VX_STATIC_CHECK((std::is_same<dt::value_type, int>::value));
VX_STATIC_CHECK((std::is_same<dt::pointer, int*>::value));
VX_STATIC_CHECK((std::is_same<dt::const_pointer, const int*>::value));
VX_STATIC_CHECK((std::is_same<dt::void_pointer, void*>::value));
VX_STATIC_CHECK((std::is_same<dt::const_void_pointer, const void*>::value));
VX_STATIC_CHECK((std::is_same<dt::difference_type, ptrdiff_t>::value));
VX_STATIC_CHECK((std::is_same<dt::size_type, size_t>::value));
VX_STATIC_CHECK(!dt::propagate_on_container_copy_assignment::value);
VX_STATIC_CHECK(!dt::propagate_on_container_move_assignment::value);
VX_STATIC_CHECK(!dt::propagate_on_container_swap::value);
VX_STATIC_CHECK(dt::is_always_equal::value);

// ---- everything derived from value_type alone
using et = atraits<empty_alloc<double>>;
VX_STATIC_CHECK((std::is_same<et::value_type, double>::value));
VX_STATIC_CHECK((std::is_same<et::pointer, double*>::value));
VX_STATIC_CHECK((std::is_same<et::const_pointer, const double*>::value));
VX_STATIC_CHECK((std::is_same<et::void_pointer, void*>::value));
VX_STATIC_CHECK((std::is_same<et::const_void_pointer, const void*>::value));
VX_STATIC_CHECK((std::is_same<et::difference_type, ptrdiff_t>::value));
VX_STATIC_CHECK((std::is_same<et::size_type, std::make_unsigned<ptrdiff_t>::type>::value));
VX_STATIC_CHECK(!et::propagate_on_container_copy_assignment::value);
VX_STATIC_CHECK(!et::propagate_on_container_move_assignment::value);
VX_STATIC_CHECK(!et::propagate_on_container_swap::value);

// is_always_equal defaults to is_empty
VX_STATIC_CHECK(atraits<empty_alloc<int>>::is_always_equal::value);
VX_STATIC_CHECK(!atraits<recording_alloc<int>>::is_always_equal::value);
VX_STATIC_CHECK(!atraits<stateful_alloc<int>>::is_always_equal::value);

// ---- every typedef taken from the allocator when present
using ft = atraits<typedef_alloc<int>>;
VX_STATIC_CHECK((std::is_same<ft::pointer, custom_ptr_tag>::value));
VX_STATIC_CHECK((std::is_same<ft::const_pointer, custom_cptr_tag>::value));
VX_STATIC_CHECK((std::is_same<ft::void_pointer, custom_vptr_tag>::value));
VX_STATIC_CHECK((std::is_same<ft::const_void_pointer, custom_cvptr_tag>::value));
VX_STATIC_CHECK((std::is_same<ft::difference_type, int>::value));
VX_STATIC_CHECK((std::is_same<ft::size_type, unsigned short>::value));
VX_STATIC_CHECK((std::is_same<ft::propagate_on_container_copy_assignment, std::true_type>::value));
VX_STATIC_CHECK((std::is_same<ft::propagate_on_container_move_assignment, std::true_type>::value));
VX_STATIC_CHECK((std::is_same<ft::propagate_on_container_swap, std::true_type>::value));
VX_STATIC_CHECK((std::is_same<ft::is_always_equal, std::false_type>::value)); // explicit wins over is_empty
VX_STATIC_CHECK(std::is_empty<typedef_alloc<int>>::value);

// size_type derived from a custom difference_type
VX_STATIC_CHECK((std::is_same<atraits<diff_only_alloc<int>>::difference_type, short>::value));
VX_STATIC_CHECK((std::is_same<atraits<diff_only_alloc<int>>::size_type, unsigned short>::value));

// ---- rebind
VX_STATIC_CHECK((std::is_same<dt::rebind_alloc<double>, dalloc<double>>::value)); // member rebind
VX_STATIC_CHECK((std::is_same<dt::rebind_alloc<int>, dalloc<int>>::value));
VX_STATIC_CHECK((std::is_same<atraits<empty_alloc<int>>::rebind_alloc<char>, empty_alloc<char>>::value)); // A<U>
VX_STATIC_CHECK((std::is_same<atraits<tagged_alloc<int, tag_a>>::rebind_alloc<char>, tagged_alloc<char, tag_a>>::value));
VX_STATIC_CHECK((std::is_same<atraits<rebind_member_alloc<int>>::rebind_alloc<char>, rebind_target<char>>::value));
VX_STATIC_CHECK((std::is_same<dt::rebind_traits<double>, atraits<dalloc<double>>>::value));
VX_STATIC_CHECK((std::is_same<atraits<tagged_alloc<int, tag_a>>::rebind_traits<char>,
    atraits<tagged_alloc<char, tag_a>>>::value));

// ---- signatures
VX_STATIC_CHECK((std::is_same<decltype(dt::allocate(std::declval<dalloc<int>&>(), 1)), int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(dt::deallocate(std::declval<dalloc<int>&>(), nullptr, 1)), void>::value));
VX_STATIC_CHECK((std::is_same<decltype(dt::max_size(std::declval<const dalloc<int>&>())), size_t>::value));
VX_STATIC_CHECK((std::is_same<decltype(dt::equal(std::declval<const dalloc<int>&>(), std::declval<const dalloc<int>&>())), bool>::value));
VX_STATIC_CHECK((std::is_same<decltype(dt::select_on_container_copy_construction(std::declval<const dalloc<int>&>())),
    dalloc<int>>::value));
VX_STATIC_CHECK((std::is_same<decltype(dt::destroy(std::declval<dalloc<int>&>(), static_cast<int*>(nullptr))), void>::value));

VX_STATIC_CHECK(noexcept(dt::allocate(std::declval<dalloc<int>&>(), 1)));
VX_STATIC_CHECK(noexcept(dt::deallocate(std::declval<dalloc<int>&>(), nullptr, 1)));
VX_STATIC_CHECK(noexcept(dt::destroy(std::declval<dalloc<int>&>(), static_cast<int*>(nullptr))));
VX_STATIC_CHECK(noexcept(dt::max_size(std::declval<const dalloc<int>&>())));
VX_STATIC_CHECK(noexcept(dt::equal(std::declval<const dalloc<int>&>(), std::declval<const dalloc<int>&>())));

// ---- max_size is size_type typed, also for the fallback
VX_STATIC_CHECK((std::is_same<decltype(ft::max_size(std::declval<const typedef_alloc<int>&>())), unsigned short>::value));

// ---- equal is constexpr when the allocator is always equal
VX_STATIC_CHECK((dt::equal(dalloc<int>(), dalloc<int>())));
VX_STATIC_CHECK((atraits<empty_alloc<int>>::equal(empty_alloc<int>(), empty_alloc<int>())));

} // namespace

//=========================================================================
// allocate / deallocate
//=========================================================================

VX_TEST_CASE(allocator_traits_allocate)
{
    VX_SECTION("forwards to a stateless allocator");
    {
        dalloc<int> a;
        int* const p = dt::allocate(a, 8);
        VX_CHECK(p != nullptr);
        for (int i = 0; i < 8; ++i)
        {
            p[i] = i;
        }
        VX_CHECK(p[7] == 7);
        dt::deallocate(a, p, 8);
    }

    VX_SECTION("forwards the allocator instance, count and pointer");
    {
        recording_alloc<int> a;
        using rt = atraits<recording_alloc<int>>;

        int* const p = rt::allocate(a, 12);
        VX_CHECK(p != nullptr);
        VX_CHECK(a.allocs == 1);
        VX_CHECK(a.deallocs == 0);
        VX_CHECK(a.last_n == 12);
        VX_CHECK(a.last_ptr == p);

        rt::deallocate(a, p, 12);
        VX_CHECK(a.deallocs == 1);
        VX_CHECK(a.last_n == 12);
        VX_CHECK(a.last_ptr == p);
    }

    VX_SECTION("failure returns nullptr from the allocator");
    {
        dalloc<int> a;
        VX_CHECK(dt::allocate(a, dt::max_size(a) + 1) == nullptr);
    }

    VX_SECTION("minimal allocator");
    {
        empty_alloc<three_bytes> a;
        using mt = atraits<empty_alloc<three_bytes>>;
        three_bytes* const p = mt::allocate(a, 5);
        VX_CHECK(p != nullptr);
        mt::deallocate(a, p, 5);
    }

    VX_SECTION("allocation through a rebound allocator");
    {
        dt::rebind_alloc<double> r;
        double* const p = dt::rebind_traits<double>::allocate(r, 4);
        VX_CHECK(p != nullptr);
        dt::rebind_traits<double>::deallocate(r, p, 4);
    }
}

//=========================================================================
// construct / destroy
//=========================================================================

VX_TEST_CASE(allocator_traits_construct)
{
    using et2 = atraits<empty_alloc<two_args>>;

    VX_SECTION("fallback: constructs in place, forwarding the arguments");
    {
        empty_alloc<two_args> a;
        alignas(two_args) unsigned char storage[sizeof(two_args)];
        two_args* const p = reinterpret_cast<two_args*>(storage);

        g_dtors = 0;
        et2::construct(a, p, 3, 4);
        VX_CHECK(p->a == 3);
        VX_CHECK(p->b == 4);

        et2::destroy(a, p);
        VX_CHECK(g_dtors == 1); // fallback destroy runs the destructor
    }

    VX_SECTION("fallback: trivial type");
    {
        empty_alloc<int> a;
        int value = 0;
        atraits<empty_alloc<int>>::construct(a, &value, 9);
        VX_CHECK(value == 9);
        atraits<empty_alloc<int>>::destroy(a, &value);
    }

    VX_SECTION("the allocator's own construct and destroy are used when present");
    {
        custom_ops_alloc<two_args> a;
        using ct = atraits<custom_ops_alloc<two_args>>;
        alignas(two_args) unsigned char storage[sizeof(two_args)];
        two_args* const p = reinterpret_cast<two_args*>(storage);

        g_dtors = 0;
        ct::construct(a, p, 5, 6);
        VX_CHECK(a.constructs == 1);
        VX_CHECK(p->a == 5);
        VX_CHECK(p->b == 6);

        ct::destroy(a, p);
        VX_CHECK(a.destroys == 1);
        VX_CHECK(g_dtors == 1);
    }

    VX_SECTION("own construct is used for other element types too");
    {
        custom_ops_alloc<int> a;
        int x = 0;
        atraits<custom_ops_alloc<int>>::construct(a, &x, 7);
        VX_CHECK(a.constructs == 1);
        VX_CHECK(x == 7);
    }

    VX_SECTION("a construct that does not accept the arguments falls back");
    {
        int_only_construct_alloc a;
        using it = atraits<int_only_construct_alloc>;

        int i = 0;
        it::construct(a, &i, 5); // (int*, int) matches: custom, doubles the value
        VX_CHECK(a.constructs == 1);
        VX_CHECK(i == 10);

        double d = 0.0;
        it::construct(a, &d, 2.5); // (double*, double) does not match: fallback
        VX_CHECK(a.constructs == 1);
        VX_CHECK(d == 2.5);
    }

    VX_SECTION("construct and destroy over an array of elements");
    {
        empty_alloc<two_args> a;
        constexpr int n = 4;
        alignas(two_args) unsigned char storage[n * sizeof(two_args)];
        two_args* const arr = reinterpret_cast<two_args*>(storage);

        g_dtors = 0;
        for (int i = 0; i < n; ++i)
        {
            et2::construct(a, arr + i, i, i * 10);
        }
        for (int i = 0; i < n; ++i)
        {
            VX_SOFT_CHECK(arr[i].a == i);
            VX_SOFT_CHECK(arr[i].b == i * 10);
        }
        for (int i = 0; i < n; ++i)
        {
            et2::destroy(a, arr + i);
        }
        VX_CHECK(g_dtors == n);
    }
}

//=========================================================================
// max_size
//=========================================================================

VX_TEST_CASE(allocator_traits_max_size)
{
    VX_SECTION("the allocator's own max_size is used");
    {
        const custom_ops_alloc<int> a;
        VX_CHECK(atraits<custom_ops_alloc<int>>::max_size(a) == 1234);

        const dalloc<int> d;
        VX_CHECK(dt::max_size(d) == dalloc<int>::max_size());
    }

    VX_SECTION("fallback is max_array_size<value_type>");
    {
        const empty_alloc<int> a;
        VX_CHECK(atraits<empty_alloc<int>>::max_size(a) == mem::max_array_size<int>());

        const empty_alloc<three_bytes> b;
        VX_CHECK(atraits<empty_alloc<three_bytes>>::max_size(b) == mem::max_array_size<three_bytes>());

        const empty_alloc<char> c;
        VX_CHECK(atraits<empty_alloc<char>>::max_size(c) == mem::max_array_size<char>());
    }

    VX_SECTION("fallback is clamped to a narrow size_type");
    {
        const typedef_alloc<int> a; // size_type = unsigned short
        VX_CHECK(ft::max_size(a) == 65535);

        const typedef_alloc<char> b; // array limit is SIZE_MAX, still clamped
        VX_CHECK(atraits<typedef_alloc<char>>::max_size(b) == 65535);

        const typedef_alloc<three_bytes> c;
        VX_CHECK(atraits<typedef_alloc<three_bytes>>::max_size(c) == 65535);
    }

    VX_SECTION("derived size_type: clamped to its range");
    {
        const diff_only_alloc<char> a;
        VX_CHECK(atraits<diff_only_alloc<char>>::max_size(a) == 65535);
    }
}

//=========================================================================
// select_on_container_copy_construction
//=========================================================================

VX_TEST_CASE(allocator_traits_select_copy)
{
    VX_SECTION("the allocator's own function is used when present");
    {
        custom_ops_alloc<int> a;
        a.id = 5;
        const custom_ops_alloc<int> r = atraits<custom_ops_alloc<int>>::select_on_container_copy_construction(a);
        VX_CHECK(r.id == 105);
        VX_CHECK(a.id == 5);
    }

    VX_SECTION("otherwise a plain copy");
    {
        const stateful_alloc<int> a(42);
        const stateful_alloc<int> r = atraits<stateful_alloc<int>>::select_on_container_copy_construction(a);
        VX_CHECK(r.id == 42);
        VX_CHECK(r == a);
    }

    VX_SECTION("stateless allocators");
    {
        const dalloc<int> a;
        const dalloc<int> r = dt::select_on_container_copy_construction(a);
        VX_CHECK(r == a);
    }
}

//=========================================================================
// equal
//=========================================================================

VX_TEST_CASE(allocator_traits_equal)
{
    VX_SECTION("stateful allocators compare with operator==");
    {
        using st = atraits<stateful_alloc<int>>;
        const stateful_alloc<int> a(1);
        const stateful_alloc<int> b(1);
        const stateful_alloc<int> c(2);

        VX_CHECK(st::equal(a, a));
        VX_CHECK(st::equal(a, b));
        VX_CHECK(!st::equal(a, c));
        VX_CHECK(!st::equal(c, a));
    }

    VX_SECTION("always-equal allocators never call operator==");
    {
        using at = atraits<always_equal_alloc<int>>;
        const always_equal_alloc<int> a(1);
        const always_equal_alloc<int> b(2);

        VX_CHECK(!(a == b));       // operator== says no ...
        VX_CHECK(at::equal(a, b)); // ... equal() does not consult it
    }

    VX_SECTION("empty allocators without operator==");
    {
        const empty_alloc<int> a;
        const empty_alloc<int> b;
        VX_CHECK(atraits<empty_alloc<int>>::equal(a, b));
    }

    VX_SECTION("default_allocator");
    {
        VX_CHECK(dt::equal(dalloc<int>(), dalloc<int>()));
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
