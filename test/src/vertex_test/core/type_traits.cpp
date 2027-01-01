#include "vertex_test/test.hpp"
#include "vertex/core/traits/strip.hpp"
#include "vertex/core/traits/unwrap_enum.hpp"
#include "vertex/core/traits/is_character_iterator.hpp"
#include "vertex/core/type_traits.hpp"

#include <array>
#include <forward_list>
#include <iterator>
#include <list>
#include <string>
#include <vector>

using namespace vx;

//=============================================================================
// Test fixtures
//=============================================================================

namespace {

enum E : unsigned char
{
    E_a,
    E_b
};
enum class SE
{
    a,
    b
};
union U
{
    int i;
    float f;
};

struct Incomplete; // intentionally never defined in this TU

struct Empty
{};
struct Trivial
{
    int a;
    int b;
};
struct NonTrivialCtor
{
    NonTrivialCtor()
    {}
};
struct NoexceptCtor
{
    NoexceptCtor() noexcept
    {}
};
struct NoDefault
{
    NoDefault(int)
    {}
};
struct MoveOnly
{
    MoveOnly() = default;
    MoveOnly(MoveOnly&&) = default;
    MoveOnly& operator=(MoveOnly&&) = default;
    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;
};
struct NonMovable
{
    NonMovable() = default;
    NonMovable(const NonMovable&) = delete;
    NonMovable& operator=(const NonMovable&) = delete;
};
struct UserCopy
{
    UserCopy() = default;
    UserCopy(const UserCopy&)
    {}
    UserCopy& operator=(const UserCopy&)
    { return *this; }
};
struct DeletedDtor
{
    ~DeletedDtor() = delete;
};
struct ThrowingDtor
{
    ~ThrowingDtor() noexcept(false)
    {}
};
struct UserDtor
{
    ~UserDtor()
    {}
};

struct Base
{};
struct Derived : Base
{};
struct VBase
{};
struct VDerived : virtual VBase
{};
struct VirtualDtorBase
{
    virtual ~VirtualDtorBase()
    {}
};
VX_WARNING_PUSH()
VX_WARNING_DISABLE_GCC("-Wnon-virtual-dtor")
struct Poly
{
    virtual void f()
    {}
};
struct Abstract
{
    virtual void f() = 0;
};
VX_WARNING_POP()
struct Final final
{};

struct HasFoo
{
    int foo()
    { return 0; }
};
struct NoFoo
{};

template <typename T>
using foo_t = decltype(traits::declval<T&>().foo());

template <typename T>
using enable_if_value_t = traits::enable_if_t<T::value>;

// Instantiating Bomb<T> is a hard error; used to verify short-circuiting.
template <typename T>
struct Bomb
{
    static_assert(sizeof(T) == 0, "Bomb instantiated");
};

struct HasMembers
{
    int m;
    void f();
    void cf() const;
    void nf() noexcept;
};

using fn_t = void();
using fn_ne_t = void() noexcept;
using fn_va_t = int(int, ...);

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

template <typename T>
using value_type_alias_t = typename traits::value_type<T>::type;

} // namespace

#define SAME(...) VX_STATIC_CHECK(test_same<__VA_ARGS__>::value)

// Check `trait<T>::value`.
#define YES(trait, ...) \
    VX_STATIC_CHECK(traits::trait<__VA_ARGS__>::value)
#define NO(trait, ...) \
    VX_STATIC_CHECK(!traits::trait<__VA_ARGS__>::value)

//=============================================================================
// Foundation and metaprogramming helpers
//=============================================================================

VX_TEST_CASE(traits_foundation)
{
    VX_SECTION("integral_constant");
    {
        using ic = traits::integral_constant<int, 5>;
        VX_STATIC_CHECK(ic::value == 5);
        SAME(ic::value_type, int);
        SAME(ic::type, ic);
        VX_STATIC_CHECK(ic{}() == 5);
        VX_STATIC_CHECK(static_cast<int>(ic{}) == 5);
        VX_CHECK(ic::value == 5);
        VX_CHECK(ic{}() == 5);
    }

    VX_SECTION("bool_constant");
    {
        VX_STATIC_CHECK(traits::bool_constant<true>::value);
        VX_STATIC_CHECK(!traits::bool_constant<false>::value);
        SAME(traits::bool_constant<true>::value_type, bool);
        SAME(traits::bool_constant<true>, traits::integral_constant<bool, true>);
        SAME(traits::true_type, traits::bool_constant<true>);
        SAME(traits::false_type, traits::bool_constant<false>);
    }

    VX_SECTION("type_identity");
    {
        SAME(traits::type_identity_t<int>, int);
        SAME(traits::type_identity_t<const int&>, const int&);
        SAME(traits::type_identity<int>::type, int);
        SAME(traits::type_identity_t<int[3]>, int[3]);
    }

    VX_SECTION("make_void");
    {
        SAME(traits::void_t<>, void);
        SAME(traits::void_t<int>, void);
        SAME(traits::void_t<int, double, Incomplete*>, void);
    }

    VX_SECTION("conditional");
    {
        SAME(traits::conditional_t<true, int, double>, int);
        SAME(traits::conditional_t<false, int, double>, double);
        SAME(traits::conditional<true, int, double>::type, int);
        SAME(traits::conditional_t<true, const int&, void>, const int&);
    }

    VX_SECTION("index_sequence");
    {
        SAME(traits::make_index_sequence<0>, traits::index_sequence<>);
        SAME(traits::make_index_sequence<1>, traits::index_sequence<0>);
        SAME(traits::make_index_sequence<4>, traits::index_sequence<0, 1, 2, 3>);
        VX_STATIC_CHECK(traits::index_sequence<0, 1, 2>::size() == 3);
        VX_STATIC_CHECK(traits::index_sequence<>::size() == 0);
    }

    VX_SECTION("enable_if");
    {
        SAME(traits::enable_if_t<true>, void);
        SAME(traits::enable_if_t<true, int>, int);
        SAME(traits::enable_if<true, double>::type, double);
        // SFINAE: a false condition must remove the alias
        YES(is_detected, enable_if_value_t, traits::true_type);
        NO(is_detected, enable_if_value_t, traits::false_type);
    }

    VX_SECTION("conjunction");
    {
        VX_STATIC_CHECK(traits::conjunction<>::value);
        VX_STATIC_CHECK(traits::conjunction<traits::true_type>::value);
        VX_STATIC_CHECK(!traits::conjunction<traits::false_type>::value);
        VX_STATIC_CHECK(traits::conjunction<traits::true_type, traits::true_type>::value);
        VX_STATIC_CHECK(!traits::conjunction<traits::true_type, traits::false_type>::value);
        // short-circuit: Bomb<int> must never be instantiated
        VX_STATIC_CHECK(!traits::conjunction<traits::false_type, Bomb<int>>::value);
    }

    VX_SECTION("disjunction");
    {
        VX_STATIC_CHECK(!traits::disjunction<>::value);
        VX_STATIC_CHECK(traits::disjunction<traits::true_type>::value);
        VX_STATIC_CHECK(!traits::disjunction<traits::false_type>::value);
        VX_STATIC_CHECK(traits::disjunction<traits::false_type, traits::true_type>::value);
        VX_STATIC_CHECK(!traits::disjunction<traits::false_type, traits::false_type>::value);
        VX_STATIC_CHECK(traits::disjunction<traits::true_type, Bomb<int>>::value);
    }

    VX_SECTION("negation");
    {
        VX_STATIC_CHECK(traits::negation<traits::false_type>::value);
        VX_STATIC_CHECK(!traits::negation<traits::true_type>::value);
        VX_STATIC_CHECK(traits::negation<traits::negation<traits::true_type>>::value);
    }

    VX_SECTION("declval");
    {
        SAME(decltype(traits::declval<int>()), int&&);
        SAME(decltype(traits::declval<int&>()), int&);
        SAME(decltype(traits::declval<int&&>()), int&&);
        SAME(decltype(traits::declval<const Trivial>()), const Trivial&&);
        SAME(decltype(traits::declval<Incomplete&>()), Incomplete&);
    }

    VX_SECTION("nonesuch");
    {
        NO(is_default_constructible, traits::nonesuch);
        NO(is_copy_constructible, traits::nonesuch);
        NO(is_destructible, traits::nonesuch);
    }

    VX_SECTION("is_detected");
    {
        YES(is_detected, foo_t, HasFoo);
        NO(is_detected, foo_t, NoFoo);
        NO(is_detected, foo_t, int);
    }

    VX_SECTION("first");
    {
        SAME(traits::first_t<int>, int);
        SAME(traits::first_t<int, double>, int);
        SAME(traits::first_t<int, double, char>, int);
        SAME(traits::first_t<const int&, double>, const int&);
        SAME(traits::first_t<int&&, double>, int&&);
        SAME(traits::first_t<void, int>, void);
        SAME(traits::first_t<int[3], char>, int[3]);
        SAME(traits::first_t<fn_t, int>, fn_t);
        SAME(traits::first_t<Trivial, Incomplete>, Trivial); // trailing types are never inspected
        SAME(traits::first<int, double>::type, int);
    }

    VX_SECTION("is_one_of");
    {
        // empty list
        NO(is_one_of, int);

        // single candidate
        YES(is_one_of, int, int);
        NO(is_one_of, int, double);

        // position in the list
        YES(is_one_of, int, int, double, char);  // first
        YES(is_one_of, int, char, int, double);  // middle
        YES(is_one_of, int, char, double, int);  // last
        NO(is_one_of, int, char, double, float); // absent

        // exact matches only: cv and references are distinct types
        NO(is_one_of, int, const int);
        NO(is_one_of, const int, int);
        NO(is_one_of, int, int&, int&&, int*);
        YES(is_one_of, const int, int, const int);
        YES(is_one_of, int&, int, int&);
        NO(is_one_of, int, volatile int, const volatile int);

        // no implicit conversions or inheritance
        NO(is_one_of, Derived, Base);
        NO(is_one_of, Base, Derived);
        YES(is_one_of, Derived, Base, Derived);
        NO(is_one_of, int, unsigned, long, double);
        NO(is_one_of, E, int, unsigned char);
        YES(is_one_of, E, int, E);

        // unusual types
        YES(is_one_of, void, int, void);
        YES(is_one_of, int[3], int*, int[3]);
        NO(is_one_of, int[3], int[4], int*);
        YES(is_one_of, fn_t, int, fn_t);
        YES(is_one_of, Incomplete, int, Incomplete);
        YES(is_one_of, decltype(nullptr), void*, decltype(nullptr));

        // duplicates are fine
        YES(is_one_of, int, int, int, int);

        // long list
        YES(is_one_of, short, bool, char, signed char, unsigned char, wchar_t, char16_t, char32_t, int, unsigned, long, unsigned long, long long, unsigned long long, float, double, short);
        NO(is_one_of, short, bool, char, signed char, unsigned char, wchar_t, char16_t, char32_t, int, unsigned, long, unsigned long, long long, unsigned long long, float, double);
    }
}

//=============================================================================
// Primary type categories
//=============================================================================

VX_TEST_CASE(traits_primary_categories)
{
    VX_SECTION("is_void");
    {
        YES(is_void, void);
        YES(is_void, const void);
        YES(is_void, volatile void);
        YES(is_void, const volatile void);
        NO(is_void, int);
        NO(is_void, void*);
        NO(is_void, decltype(nullptr));
        NO(is_void, Empty);
    }

    VX_SECTION("is_null_pointer");
    {
        YES(is_null_pointer, decltype(nullptr));
        YES(is_null_pointer, const decltype(nullptr));
        NO(is_null_pointer, void*);
        NO(is_null_pointer, int*);
        NO(is_null_pointer, int);
        NO(is_null_pointer, void);
    }

    VX_SECTION("is_integral");
    {
        YES(is_integral, bool);
        YES(is_integral, char);
        YES(is_integral, signed char);
        YES(is_integral, unsigned char);
        YES(is_integral, wchar_t);
        YES(is_integral, char16_t);
        YES(is_integral, char32_t);
        YES(is_integral, short);
        YES(is_integral, unsigned short);
        YES(is_integral, int);
        YES(is_integral, unsigned int);
        YES(is_integral, long);
        YES(is_integral, unsigned long);
        YES(is_integral, long long);
        YES(is_integral, unsigned long long);
        YES(is_integral, const int);
        YES(is_integral, volatile int);
        YES(is_integral, const volatile unsigned);
        NO(is_integral, float);
        NO(is_integral, double);
        NO(is_integral, int*);
        NO(is_integral, int&);
        NO(is_integral, E);
        NO(is_integral, SE);
        NO(is_integral, void);
        NO(is_integral, Trivial);
    }

    VX_SECTION("is_floating_point");
    {
        YES(is_floating_point, float);
        YES(is_floating_point, double);
        YES(is_floating_point, long double);
        YES(is_floating_point, const double);
        YES(is_floating_point, volatile float);
        NO(is_floating_point, int);
        NO(is_floating_point, float*);
        NO(is_floating_point, float&);
        NO(is_floating_point, float[2]);
        NO(is_floating_point, Trivial);
    }

    VX_SECTION("is_array");
    {
        YES(is_array, int[3]);
        YES(is_array, int[]);
        YES(is_array, int[2][3]);
        YES(is_array, const int[4]);
        YES(is_array, Trivial[2]);
        NO(is_array, int);
        NO(is_array, int*);
        NO(is_array, int (&)[3]);
        NO(is_array, int (*)[3]);
    }

    VX_SECTION("is_enum");
    {
        // the YES cases will fail when there is no platform support
#if defined(VX_DETAIL_TRAITS_IS_ENUM)
        YES(is_enum, E);
        YES(is_enum, SE);
        YES(is_enum, const E);
#endif
        NO(is_enum, int);
        NO(is_enum, U);
        NO(is_enum, Trivial);
        NO(is_enum, E*);
        NO(is_enum, E&);
    }

    VX_SECTION("is_union");
    {
        // the YES cases will fail when there is no platform support
#if defined(VX_DETAIL_TRAITS_IS_UNION)
        YES(is_union, U);
        YES(is_union, const U);
#endif
        NO(is_union, Trivial);
        NO(is_union, E);
        NO(is_union, int);
        NO(is_union, U*);
    }

    VX_SECTION("is_class");
    {
        // the YES cases will fail when there is no platform support
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_class, Trivial);
        YES(is_class, Empty);
        YES(is_class, Poly);
        YES(is_class, const Trivial);
#endif
        NO(is_class, U);
        NO(is_class, E);
        NO(is_class, SE);
        NO(is_class, int);
        NO(is_class, Trivial*);
        NO(is_class, Trivial&);
        NO(is_class, Trivial[2]);
    }

    VX_SECTION("is_function");
    {
        YES(is_function, fn_t);
        YES(is_function, fn_ne_t);
        YES(is_function, fn_va_t);
        YES(is_function, int(double, char));
        YES(is_function, void() const);
        YES(is_function, void() &);
        NO(is_function, fn_t*);
        NO(is_function, fn_t&);
        NO(is_function, int);
        NO(is_function, Trivial);
        NO(is_function, void (HasMembers::*)());
    }

    VX_SECTION("is_pointer");
    {
        YES(is_pointer, int*);
        YES(is_pointer, const int*);
        YES(is_pointer, int* const);
        YES(is_pointer, int* volatile);
        YES(is_pointer, void*);
        YES(is_pointer, int**);
        YES(is_pointer, fn_t*);
        YES(is_pointer, int (*)[3]);
        NO(is_pointer, int);
        NO(is_pointer, int&);
        NO(is_pointer, int[3]);
        NO(is_pointer, decltype(nullptr));
        NO(is_pointer, int HasMembers::*);
        NO(is_pointer, void (HasMembers::*)());
    }

    VX_SECTION("is_lvalue_reference");
    {
        YES(is_lvalue_reference, int&);
        YES(is_lvalue_reference, const int&);
        YES(is_lvalue_reference, Trivial&);
        YES(is_lvalue_reference, fn_t&);
        YES(is_lvalue_reference, int (&)[3]);
        NO(is_lvalue_reference, int&&);
        NO(is_lvalue_reference, int);
        NO(is_lvalue_reference, int*);
    }

    VX_SECTION("is_rvalue_reference");
    {
        YES(is_rvalue_reference, int&&);
        YES(is_rvalue_reference, const int&&);
        YES(is_rvalue_reference, Trivial&&);
        NO(is_rvalue_reference, int&);
        NO(is_rvalue_reference, int);
        NO(is_rvalue_reference, int*);
    }

    VX_SECTION("is_member_object_pointer");
    {
        YES(is_member_object_pointer, int HasMembers::*);
        YES(is_member_object_pointer, int HasMembers::* const);
        YES(is_member_object_pointer, const int HasMembers::*);
        NO(is_member_object_pointer, void (HasMembers::*)());
        NO(is_member_object_pointer, int*);
        NO(is_member_object_pointer, int);
        NO(is_member_object_pointer, decltype(nullptr));
    }

    VX_SECTION("is_member_function_pointer");
    {
        YES(is_member_function_pointer, void (HasMembers::*)());
        YES(is_member_function_pointer, void (HasMembers::*)() const);
        YES(is_member_function_pointer, void (HasMembers::*)() noexcept);
        YES(is_member_function_pointer, void(HasMembers::* const)());
        NO(is_member_function_pointer, int HasMembers::*);
        NO(is_member_function_pointer, fn_t*);
        NO(is_member_function_pointer, int);
    }

    VX_SECTION("is_boolean");
    {
        YES(is_boolean, bool);
        NO(is_boolean, int);
        NO(is_boolean, char);
        NO(is_boolean, unsigned char);
        NO(is_boolean, float);
        NO(is_boolean, bool*);
        NO(is_boolean, bool&);
        NO(is_boolean, E);
    }

    VX_SECTION("is_character");
    {
        YES(is_character, char);
        YES(is_character, wchar_t);
        YES(is_character, char16_t);
        YES(is_character, char32_t);
#if defined(__cpp_char8_t)
        YES(is_character, char8_t);
#endif
        NO(is_character, int);
        NO(is_character, bool);
        NO(is_character, float);
        NO(is_character, char*);
        NO(is_character, void);
        NO(is_character, Trivial);
    }
}

//=============================================================================
// Composite type categories
//=============================================================================

VX_TEST_CASE(traits_composite_categories)
{
    VX_SECTION("is_reference");
    {
        YES(is_reference, int&);
        YES(is_reference, int&&);
        YES(is_reference, const Trivial&);
        YES(is_reference, fn_t&);
        NO(is_reference, int);
        NO(is_reference, int*);
        NO(is_reference, void);
    }

    VX_SECTION("is_member_pointer");
    {
        YES(is_member_pointer, int HasMembers::*);
        YES(is_member_pointer, void (HasMembers::*)());
        YES(is_member_pointer, void (HasMembers::*)() const);
        NO(is_member_pointer, int*);
        NO(is_member_pointer, fn_t*);
        NO(is_member_pointer, int);
        NO(is_member_pointer, decltype(nullptr));
    }

    VX_SECTION("is_arithmetic");
    {
        YES(is_arithmetic, bool);
        YES(is_arithmetic, char);
        YES(is_arithmetic, int);
        YES(is_arithmetic, unsigned long long);
        YES(is_arithmetic, float);
        YES(is_arithmetic, double);
        YES(is_arithmetic, long double);
        YES(is_arithmetic, const int);
        YES(is_arithmetic, volatile double);
        NO(is_arithmetic, void);
        NO(is_arithmetic, int*);
        NO(is_arithmetic, int&);
        NO(is_arithmetic, E);
        NO(is_arithmetic, SE);
        NO(is_arithmetic, decltype(nullptr));
        NO(is_arithmetic, Trivial);
    }

    VX_SECTION("is_fundamental");
    {
        YES(is_fundamental, int);
        YES(is_fundamental, double);
        YES(is_fundamental, bool);
        YES(is_fundamental, void);
        YES(is_fundamental, const void);
        YES(is_fundamental, decltype(nullptr));
        NO(is_fundamental, int*);
        NO(is_fundamental, int&);
        NO(is_fundamental, E);
        NO(is_fundamental, Trivial);
        NO(is_fundamental, int[3]);
        NO(is_fundamental, fn_t);
    }

    VX_SECTION("is_object");
    {
        YES(is_object, int);
        YES(is_object, int*);
        YES(is_object, int[3]);
        YES(is_object, int[]);
        YES(is_object, Trivial);
        YES(is_object, E);
        YES(is_object, U);
        YES(is_object, decltype(nullptr));
        YES(is_object, void (HasMembers::*)());
        NO(is_object, void);
        NO(is_object, int&);
        NO(is_object, int&&);
        NO(is_object, fn_t);
    }

    VX_SECTION("is_scalar");
    {
        YES(is_scalar, int);
        YES(is_scalar, double);
        YES(is_scalar, bool);
        // these 2 cases will fail without is_enum support
#if defined(VX_DETAIL_TRAITS_IS_ENUM)
        YES(is_scalar, E);
        YES(is_scalar, SE);
#endif
        YES(is_scalar, int*);
        YES(is_scalar, fn_t*);
        YES(is_scalar, int HasMembers::*);
        YES(is_scalar, void (HasMembers::*)());
        YES(is_scalar, decltype(nullptr));
        YES(is_scalar, const int);
        NO(is_scalar, void);
        NO(is_scalar, int&);
        NO(is_scalar, int[3]);
        NO(is_scalar, Trivial);
        NO(is_scalar, U);
        NO(is_scalar, fn_t);
    }

    VX_SECTION("is_compound");
    {
        YES(is_compound, int*);
        YES(is_compound, int&);
        YES(is_compound, int[3]);
        YES(is_compound, Trivial);
        YES(is_compound, U);
        YES(is_compound, E);
        YES(is_compound, fn_t);
        YES(is_compound, int HasMembers::*);
        NO(is_compound, int);
        NO(is_compound, void);
        NO(is_compound, double);
        NO(is_compound, decltype(nullptr));
    }
}

//=============================================================================
// Type properties
//=============================================================================

VX_TEST_CASE(traits_type_properties)
{
    VX_SECTION("is_const");
    {
        YES(is_const, const int);
        YES(is_const, const volatile int);
        YES(is_const, int* const);
        YES(is_const, const Trivial);
        YES(is_const, const int[3]);
        NO(is_const, int);
        NO(is_const, const int*);
        NO(is_const, const int&);
        NO(is_const, volatile int);
        NO(is_const, void);
    }

    VX_SECTION("is_volatile");
    {
        YES(is_volatile, volatile int);
        YES(is_volatile, const volatile int);
        YES(is_volatile, int* volatile);
        NO(is_volatile, int);
        NO(is_volatile, volatile int*);
        NO(is_volatile, volatile int&);
        NO(is_volatile, const int);
    }

    VX_SECTION("is_signed");
    {
        YES(is_signed, signed char);
        YES(is_signed, short);
        YES(is_signed, int);
        YES(is_signed, long);
        YES(is_signed, long long);
        YES(is_signed, float);
        YES(is_signed, double);
        YES(is_signed, long double);
        YES(is_signed, const int);
        NO(is_signed, unsigned char);
        NO(is_signed, unsigned);
        NO(is_signed, unsigned long long);
        NO(is_signed, bool);
        NO(is_signed, int*);
        NO(is_signed, Trivial);
        NO(is_signed, void);
    }

    VX_SECTION("is_unsigned");
    {
        YES(is_unsigned, unsigned char);
        YES(is_unsigned, unsigned short);
        YES(is_unsigned, unsigned);
        YES(is_unsigned, unsigned long);
        YES(is_unsigned, unsigned long long);
        YES(is_unsigned, bool);
        YES(is_unsigned, const unsigned);
        NO(is_unsigned, signed char);
        NO(is_unsigned, int);
        NO(is_unsigned, long long);
        NO(is_unsigned, float);
        NO(is_unsigned, double);
        NO(is_unsigned, int*);
        NO(is_unsigned, Trivial);
        NO(is_unsigned, void);
    }

    VX_SECTION("is_trivially_copyable");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_COPYABLE)
        YES(is_trivially_copyable, int);
        YES(is_trivially_copyable, double);
        YES(is_trivially_copyable, int*);
        YES(is_trivially_copyable, Trivial);
        YES(is_trivially_copyable, Empty);
        YES(is_trivially_copyable, E);
        YES(is_trivially_copyable, U);
        YES(is_trivially_copyable, int[3]);
#endif
        NO(is_trivially_copyable, UserCopy);
        NO(is_trivially_copyable, Poly);
    }

    VX_SECTION("is_standard_layout");
    {
#if defined(VX_DETAIL_TRAITS_IS_STANDARD_LAYOUT)
        YES(is_standard_layout, int);
        YES(is_standard_layout, Trivial);
        YES(is_standard_layout, Empty);
        YES(is_standard_layout, U);
        YES(is_standard_layout, int[3]);
#endif
        NO(is_standard_layout, Poly);
        NO(is_standard_layout, VDerived);
        NO(is_standard_layout, int&);
    }

    VX_SECTION("is_pod");
    {
#if defined(VX_DETAIL_TRAITS_IS_POD)
        YES(is_pod, int);
        YES(is_pod, Trivial);
        YES(is_pod, Empty);
        YES(is_pod, U);
        YES(is_pod, int*);
#endif
        NO(is_pod, Poly);
        NO(is_pod, UserCopy);
        NO(is_pod, NonTrivialCtor);
        NO(is_pod, int&);
    }

    VX_SECTION("is_empty");
    {
#if defined(VX_DETAIL_TRAITS_IS_EMPTY)
        YES(is_empty, Empty);
        YES(is_empty, Base);
        YES(is_empty, Derived);
        YES(is_empty, const Empty);
#endif
        NO(is_empty, Trivial);
        NO(is_empty, Poly);
        NO(is_empty, VDerived);
        NO(is_empty, U);
        NO(is_empty, int);
        NO(is_empty, int*);
    }

    VX_SECTION("is_polymorphic");
    {
#if defined(VX_DETAIL_TRAITS_IS_POLYMORPHIC)
        YES(is_polymorphic, Poly);
        YES(is_polymorphic, Abstract);
        YES(is_polymorphic, VirtualDtorBase);
        YES(is_polymorphic, const Poly);
#endif
        NO(is_polymorphic, Empty);
        NO(is_polymorphic, Trivial);
        NO(is_polymorphic, VDerived);
        NO(is_polymorphic, int);
        NO(is_polymorphic, Poly*);
    }

    VX_SECTION("is_abstract");
    {
#if defined(VX_DETAIL_TRAITS_IS_ABSTRACT)
        YES(is_abstract, Abstract);
        YES(is_abstract, const Abstract);
#endif
        NO(is_abstract, Poly);
        NO(is_abstract, Empty);
        NO(is_abstract, int);
        NO(is_abstract, Abstract*);
        NO(is_abstract, Abstract&);
    }

    VX_SECTION("is_aggregate");
    {
        struct Plain
        {
            int a;
            int b;
        };

        struct WithConstructor
        {
            int a;
            WithConstructor(int a_) : a(a_)
            {}
        };

        YES(is_aggregate, Plain);
        YES(is_aggregate, const Plain);
        YES(is_aggregate, int[3]);

        NO(is_aggregate, WithConstructor);
        NO(is_aggregate, Abstract);
        NO(is_aggregate, int);
        NO(is_aggregate, Plain*);
        NO(is_aggregate, Plain&);
    }

    VX_SECTION("is_final");
    {
#if defined(VX_DETAIL_TRAITS_IS_FINAL)
        YES(is_final, Final);
        YES(is_final, const Final);
#endif
        NO(is_final, Empty);
        NO(is_final, Base);
        NO(is_final, int);
        NO(is_final, Final*);
        NO(is_final, Final&);
    }

    VX_SECTION("is_complete");
    {
        YES(is_complete, int);
        YES(is_complete, Trivial);
        YES(is_complete, Empty);
        YES(is_complete, E);
        YES(is_complete, int*);
        YES(is_complete, Incomplete*); // pointer to incomplete is itself complete
        NO(is_complete, Incomplete);
    }

    VX_SECTION("is_complete_or_exempt");
    {
        // Complete types
        YES(is_complete_or_exempt, int);
        YES(is_complete_or_exempt, Trivial);
        YES(is_complete_or_exempt, E);
        YES(is_complete_or_exempt, int*);
        YES(is_complete_or_exempt, int[5]);

        // cv-qualified void
        YES(is_complete_or_exempt, void);
        YES(is_complete_or_exempt, const void);
        YES(is_complete_or_exempt, volatile void);
        YES(is_complete_or_exempt, const volatile void);

        // Unbounded arrays
        YES(is_complete_or_exempt, int[]);
        YES(is_complete_or_exempt, const int[]);

        // References
        YES(is_complete_or_exempt, int&);
        YES(is_complete_or_exempt, int&&);

        // Function types
        YES(is_complete_or_exempt, void());
        YES(is_complete_or_exempt, int(int, double));

        // Incomplete types
        NO(is_complete_or_exempt, Incomplete);
    }

    VX_SECTION("is_bounded_array");
    {
        YES(is_bounded_array, int[3]);
        YES(is_bounded_array, int[2][3]);
        YES(is_bounded_array, const int[1]);
        YES(is_bounded_array, Trivial[4]);
        NO(is_bounded_array, int[]);
        NO(is_bounded_array, int);
        NO(is_bounded_array, int*);
        NO(is_bounded_array, int (&)[3]);
    }

    VX_SECTION("is_unbounded_array");
    {
        YES(is_unbounded_array, int[]);
        YES(is_unbounded_array, const int[]);
        YES(is_unbounded_array, Trivial[]);
        NO(is_unbounded_array, int[3]);
        NO(is_unbounded_array, int);
        NO(is_unbounded_array, int*);
        NO(is_unbounded_array, int (&)[]);
    }
}

//=============================================================================
// Supported operations
//=============================================================================

VX_TEST_CASE(traits_constructible)
{
    VX_SECTION("is_constructible");
    {
        YES(is_constructible, int);
        YES(is_constructible, int, int);
        YES(is_constructible, int, double);
        YES(is_constructible, Trivial);
        YES(is_constructible, NoDefault, int);
        YES(is_constructible, NoDefault, char);
        YES(is_constructible, const Trivial&, Trivial&); //
        NO(is_constructible, NoDefault);
        NO(is_constructible, NoDefault, int, int);
        NO(is_constructible, NoDefault, Trivial);
        NO(is_constructible, Abstract);
        NO(is_constructible, int*, Trivial);
        NO(is_constructible, int&, int); //
        NO(is_constructible, void);
        NO(is_constructible, MoveOnly, const MoveOnly&);
    }

    VX_SECTION("is_trivially_constructible");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_CONSTRUCTIBLE)
        YES(is_trivially_constructible, int);
        YES(is_trivially_constructible, int, int);
        YES(is_trivially_constructible, Trivial);
        YES(is_trivially_constructible, Trivial, const Trivial&);
#endif
        NO(is_trivially_constructible, NonTrivialCtor);
        NO(is_trivially_constructible, NoDefault, int);
        NO(is_trivially_constructible, Poly);
        NO(is_trivially_constructible, UserCopy, const UserCopy&);
    }

    VX_SECTION("is_nothrow_constructible");
    {
        YES(is_nothrow_constructible, int);
        YES(is_nothrow_constructible, int, int);
        YES(is_nothrow_constructible, Trivial);
        YES(is_nothrow_constructible, NoexceptCtor);
        NO(is_nothrow_constructible, NonTrivialCtor);
        NO(is_nothrow_constructible, NoDefault, int);
        NO(is_nothrow_constructible, NoDefault);
        NO(is_nothrow_constructible, UserCopy, const UserCopy&);
    }
}

VX_TEST_CASE(traits_default_constructible)
{
    VX_SECTION("is_default_constructible");
    {
        YES(is_default_constructible, int);
        YES(is_default_constructible, Trivial);
        YES(is_default_constructible, NonTrivialCtor);
        YES(is_default_constructible, Poly);
        YES(is_default_constructible, int*);
        NO(is_default_constructible, NoDefault);
        NO(is_default_constructible, Abstract);
        NO(is_default_constructible, void);
        NO(is_default_constructible, int&);
        NO(is_default_constructible, int[]);
    }

    VX_SECTION("is_trivially_default_constructible");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_CONSTRUCTIBLE)
        YES(is_trivially_default_constructible, int);
        YES(is_trivially_default_constructible, Trivial);
        YES(is_trivially_default_constructible, Empty);
#endif
        NO(is_trivially_default_constructible, NonTrivialCtor);
        NO(is_trivially_default_constructible, Poly);
        NO(is_trivially_default_constructible, NoDefault);
    }

    VX_SECTION("is_nothrow_default_constructible");
    {
        YES(is_nothrow_default_constructible, int);
        YES(is_nothrow_default_constructible, Trivial);
        YES(is_nothrow_default_constructible, NoexceptCtor);
        NO(is_nothrow_default_constructible, NonTrivialCtor);
        NO(is_nothrow_default_constructible, NoDefault);
    }
}

VX_TEST_CASE(traits_copy_constructible)
{
    VX_SECTION("is_copy_constructible");
    {
        YES(is_copy_constructible, int);
        YES(is_copy_constructible, Trivial);
        YES(is_copy_constructible, UserCopy);
        YES(is_copy_constructible, int*);
        YES(is_copy_constructible, int&);
        NO(is_copy_constructible, MoveOnly);
        NO(is_copy_constructible, NonMovable);
        NO(is_copy_constructible, Abstract);
        NO(is_copy_constructible, void);
        NO(is_copy_constructible, int[3]);
    }

    VX_SECTION("is_trivially_copy_constructible");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_CONSTRUCTIBLE)
        YES(is_trivially_copy_constructible, int);
        YES(is_trivially_copy_constructible, Trivial);
        YES(is_trivially_copy_constructible, Empty);
#endif
        NO(is_trivially_copy_constructible, UserCopy);
        NO(is_trivially_copy_constructible, Poly);
        NO(is_trivially_copy_constructible, MoveOnly);
    }

    VX_SECTION("is_nothrow_copy_constructible");
    {
        YES(is_nothrow_copy_constructible, int);
        YES(is_nothrow_copy_constructible, Trivial);
        NO(is_nothrow_copy_constructible, UserCopy);
        NO(is_nothrow_copy_constructible, MoveOnly);
    }
}

VX_TEST_CASE(traits_move_constructible)
{
    VX_SECTION("is_move_constructible");
    {
        YES(is_move_constructible, int);
        YES(is_move_constructible, Trivial);
        YES(is_move_constructible, MoveOnly);
        YES(is_move_constructible, UserCopy); // falls back to copy
        YES(is_move_constructible, int&);
        NO(is_move_constructible, NonMovable);
        NO(is_move_constructible, Abstract);
        NO(is_move_constructible, void);
    }

    VX_SECTION("is_trivially_move_constructible");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_CONSTRUCTIBLE)
        YES(is_trivially_move_constructible, int);
        YES(is_trivially_move_constructible, Trivial);
        YES(is_trivially_move_constructible, MoveOnly);
#endif
        NO(is_trivially_move_constructible, UserCopy);
        NO(is_trivially_move_constructible, NonMovable);
    }

    VX_SECTION("is_nothrow_move_constructible");
    {
        YES(is_nothrow_move_constructible, int);
        YES(is_nothrow_move_constructible, Trivial);
        YES(is_nothrow_move_constructible, MoveOnly);
        NO(is_nothrow_move_constructible, UserCopy);
        NO(is_nothrow_move_constructible, NonMovable);
    }
}

VX_TEST_CASE(traits_assignable)
{
    VX_SECTION("is_assignable");
    {
        YES(is_assignable, int&, int);
        YES(is_assignable, int&, double);
        YES(is_assignable, Trivial&, Trivial);
        YES(is_assignable, Trivial&, const Trivial&);
        NO(is_assignable, int, int); // rvalue target
        NO(is_assignable, const int&, int);
        NO(is_assignable, int&, Trivial);
        NO(is_assignable, NonMovable&, NonMovable);
        NO(is_assignable, MoveOnly&, const MoveOnly&);
    }

    VX_SECTION("is_trivially_assignable");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE)
        YES(is_trivially_assignable, int&, int);
        YES(is_trivially_assignable, Trivial&, const Trivial&);
#endif
        NO(is_trivially_assignable, UserCopy&, const UserCopy&);
        NO(is_trivially_assignable, int, int);
        NO(is_trivially_assignable, NonMovable&, NonMovable);
    }

    VX_SECTION("is_nothrow_assignable");
    {
        YES(is_nothrow_assignable, int&, int);
        YES(is_nothrow_assignable, Trivial&, const Trivial&);
        NO(is_nothrow_assignable, UserCopy&, const UserCopy&);
        NO(is_nothrow_assignable, int, int);
        NO(is_nothrow_assignable, NonMovable&, NonMovable);
    }
}

VX_TEST_CASE(traits_copy_assignable)
{
    VX_SECTION("is_copy_assignable");
    {
        YES(is_copy_assignable, int);
        YES(is_copy_assignable, Trivial);
        YES(is_copy_assignable, UserCopy);
        YES(is_copy_assignable, int*);
        NO(is_copy_assignable, MoveOnly);
        NO(is_copy_assignable, NonMovable);
        NO(is_copy_assignable, const int);
        NO(is_copy_assignable, void);
        NO(is_copy_assignable, int[3]);
    }

    VX_SECTION("is_trivially_copy_assignable");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE)
        YES(is_trivially_copy_assignable, int);
        YES(is_trivially_copy_assignable, Trivial);
#endif
        NO(is_trivially_copy_assignable, UserCopy);
        NO(is_trivially_copy_assignable, MoveOnly);
        NO(is_trivially_copy_assignable, const int);
    }

    VX_SECTION("is_nothrow_copy_assignable");
    {
        YES(is_nothrow_copy_assignable, int);
        YES(is_nothrow_copy_assignable, Trivial);
        NO(is_nothrow_copy_assignable, UserCopy);
        NO(is_nothrow_copy_assignable, MoveOnly);
        NO(is_nothrow_copy_assignable, const int);
    }
}

VX_TEST_CASE(traits_move_assignable)
{
    VX_SECTION("is_move_assignable");
    {
        YES(is_move_assignable, int);
        YES(is_move_assignable, Trivial);
        YES(is_move_assignable, MoveOnly);
        YES(is_move_assignable, UserCopy); // falls back to copy
        NO(is_move_assignable, NonMovable);
        NO(is_move_assignable, const int);
        NO(is_move_assignable, void);
    }

    VX_SECTION("is_trivially_move_assignable");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE)
        YES(is_trivially_move_assignable, int);
        YES(is_trivially_move_assignable, Trivial);
        YES(is_trivially_move_assignable, MoveOnly);
#endif
        NO(is_trivially_move_assignable, UserCopy);
        NO(is_trivially_move_assignable, NonMovable);
    }

    VX_SECTION("is_nothrow_move_assignable");
    {
        YES(is_nothrow_move_assignable, int);
        YES(is_nothrow_move_assignable, Trivial);
        YES(is_nothrow_move_assignable, MoveOnly);
        NO(is_nothrow_move_assignable, UserCopy);
        NO(is_nothrow_move_assignable, NonMovable);
    }
}

VX_TEST_CASE(traits_destructible)
{
    VX_SECTION("is_destructible");
    {
        YES(is_destructible, int);
        YES(is_destructible, Trivial);
        YES(is_destructible, UserDtor);
        YES(is_destructible, ThrowingDtor);
        YES(is_destructible, Poly);
        YES(is_destructible, int&);
        YES(is_destructible, int*);
        YES(is_destructible, int[3]);
        NO(is_destructible, DeletedDtor);
        NO(is_destructible, void);
        NO(is_destructible, int[]);
        NO(is_destructible, fn_t);
    }

    VX_SECTION("is_trivially_destructible");
    {
#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE)
        YES(is_trivially_destructible, int);
        YES(is_trivially_destructible, Trivial);
        YES(is_trivially_destructible, Empty);
        YES(is_trivially_destructible, int&);
#endif
        NO(is_trivially_destructible, UserDtor);
        NO(is_trivially_destructible, VirtualDtorBase);
        NO(is_trivially_destructible, DeletedDtor);
        NO(is_trivially_destructible, void);
    }

    VX_SECTION("is_nothrow_destructible");
    {
        YES(is_nothrow_destructible, int);
        YES(is_nothrow_destructible, Trivial);
        YES(is_nothrow_destructible, UserDtor); // destructors are implicitly noexcept
        YES(is_nothrow_destructible, int&);
        NO(is_nothrow_destructible, ThrowingDtor);
        NO(is_nothrow_destructible, DeletedDtor);
        NO(is_nothrow_destructible, void);
    }

    VX_SECTION("has_virtual_destructor");
    {
#if defined(VX_DETAIL_TRAITS_HAS_VIRTUAL_DESTRUCTOR)
        YES(has_virtual_destructor, VirtualDtorBase);
        YES(has_virtual_destructor, const VirtualDtorBase);
#endif
        NO(has_virtual_destructor, Poly);
        NO(has_virtual_destructor, Empty);
        NO(has_virtual_destructor, Trivial);
        NO(has_virtual_destructor, UserDtor);
        NO(has_virtual_destructor, int);
    }
}

VX_TEST_CASE(traits_swappable)
{
    VX_SECTION("is_swappable");
    {
        YES(is_swappable, int);
        YES(is_swappable, Trivial);
        YES(is_swappable, MoveOnly);
        YES(is_swappable, int*);
        NO(is_swappable, NonMovable);
        NO(is_swappable, void);
    }

    VX_SECTION("is_swappable_with");
    {
        YES(is_swappable_with, int&, int&);
        YES(is_swappable_with, Trivial&, Trivial&);
        NO(is_swappable_with, int&, double&);
        NO(is_swappable_with, int, int); // rvalues
        NO(is_swappable_with, NonMovable&, NonMovable&);
        NO(is_swappable_with, Trivial&, Empty&);
    }

    VX_SECTION("is_nothrow_swappable");
    {
        YES(is_nothrow_swappable, int);
        YES(is_nothrow_swappable, Trivial);
        YES(is_nothrow_swappable, MoveOnly);
        NO(is_nothrow_swappable, UserCopy);
        NO(is_nothrow_swappable, NonMovable);
    }

    VX_SECTION("is_nothrow_swappable_with");
    {
        YES(is_nothrow_swappable_with, int&, int&);
        YES(is_nothrow_swappable_with, Trivial&, Trivial&);
        NO(is_nothrow_swappable_with, UserCopy&, UserCopy&);
        NO(is_nothrow_swappable_with, int&, double&);
        NO(is_nothrow_swappable_with, NonMovable&, NonMovable&);
    }
}

//=============================================================================
// Type relationships
//=============================================================================

VX_TEST_CASE(traits_relationships)
{
    VX_SECTION("is_same");
    {
        YES(is_same, int, int);
        YES(is_same, Trivial, Trivial);
        YES(is_same, const int, const int);
        YES(is_same, int*, int*);
        YES(is_same, int&, int&);
        YES(is_same, void, void);
        YES(is_same, int[3], int[3]);
        NO(is_same, int, unsigned);
        NO(is_same, int, const int);
        NO(is_same, int, volatile int);
        NO(is_same, int, int&);
        NO(is_same, int*, const int*);
        NO(is_same, int[3], int[4]);
        NO(is_same, int[3], int*);
        NO(is_same, Base, Derived);
        NO(is_same, signed char, char);
    }

    VX_SECTION("is_base_of");
    {
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_base_of, Base, Derived);
        YES(is_base_of, Base, Base);
        YES(is_base_of, VBase, VDerived);
        YES(is_base_of, const Base, Derived);
        YES(is_base_of, Base, const Derived);
#endif
        NO(is_base_of, Derived, Base);
        NO(is_base_of, Base, Empty);
        NO(is_base_of, Base, Base*);
        NO(is_base_of, int, int);
        NO(is_base_of, Base, int);
    }

    VX_SECTION("is_convertible");
    {
        YES(is_convertible, int, double);
        YES(is_convertible, double, int);
        YES(is_convertible, int, int);
        YES(is_convertible, int*, void*);
        YES(is_convertible, int*, const int*);
        YES(is_convertible, Derived*, Base*);
        YES(is_convertible, Derived&, Base&);
        YES(is_convertible, Derived, Base);
        YES(is_convertible, E, int);
        YES(is_convertible, void, void);
        YES(is_convertible, int[3], int*);
        YES(is_convertible, fn_t, fn_t*);
        NO(is_convertible, void*, int*);
        NO(is_convertible, Base*, Derived*);
        NO(is_convertible, const int*, int*);
        NO(is_convertible, int, int*);
        NO(is_convertible, int, SE);
        NO(is_convertible, SE, int);
        YES(is_convertible, int, NoDefault); // implicit converting ctor
        NO(is_convertible, Trivial, int);
        NO(is_convertible, int, void);
        NO(is_convertible, void, int);
    }

    VX_SECTION("is_nothrow_convertible");
    {
        YES(is_nothrow_convertible, int, double);
        YES(is_nothrow_convertible, int, int);
        YES(is_nothrow_convertible, Derived*, Base*);
        YES(is_nothrow_convertible, void, void);
        NO(is_nothrow_convertible, void*, int*);
        NO(is_nothrow_convertible, Trivial, int);
        NO(is_nothrow_convertible, UserCopy, MoveOnly);
    }

    VX_SECTION("is_invocable");
    {
        YES(is_invocable, fn_t*);
        YES(is_invocable, fn_t&);
        YES(is_invocable, int (*)(int), int);
        YES(is_invocable, int (*)(int), double);
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_invocable, void (HasMembers::*)(), HasMembers&);
        YES(is_invocable, void (HasMembers::*)() const, const HasMembers&);
        YES(is_invocable, int HasMembers::*, HasMembers&);
#endif
        YES(is_invocable, void (HasMembers::*)(), HasMembers*);
        NO(is_invocable, int);
        NO(is_invocable, int (*)(int));
        NO(is_invocable, int (*)(int), Trivial);
        NO(is_invocable, int (*)(int), int, int);
        NO(is_invocable, void (HasMembers::*)(), const HasMembers&);
        NO(is_invocable, void (HasMembers::*)(), int);
    }

    VX_SECTION("is_nothrow_invocable");
    {
        YES(is_nothrow_invocable, fn_ne_t*);
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        YES(is_nothrow_invocable, void (HasMembers::*)() noexcept, HasMembers&);
#endif
        NO(is_nothrow_invocable, fn_t*);
        NO(is_nothrow_invocable, void (HasMembers::*)(), HasMembers&);
        NO(is_nothrow_invocable, int);
        NO(is_nothrow_invocable, fn_ne_t*, int);
    }
}

//=============================================================================
// Evaluation context
//=============================================================================

namespace {

constexpr int evaluation_context() noexcept
{
    return traits::is_constant_evaluated() ? 1 : 2;
}

} // namespace

VX_TEST_CASE(traits_evaluation_context)
{
    VX_STATIC_CHECK(std::is_same<decltype(traits::is_constant_evaluated()), bool>::value);
    VX_STATIC_CHECK(noexcept(traits::is_constant_evaluated()));

#if VX_HAVE_IS_CONSTANT_EVALUATED

    VX_STATIC_CHECK(traits::is_constant_evaluated());
    VX_STATIC_CHECK(evaluation_context() == 1);

    constexpr int constant = evaluation_context();
    VX_CHECK(constant == 1);

#else

    VX_STATIC_CHECK(!traits::is_constant_evaluated());

#endif

    // A plain assignment is not constant evaluated, even with constant arguments
    int runtime = 0;
    runtime = evaluation_context();
    VX_CHECK(runtime == 2);
}

//=============================================================================
// Property queries
//=============================================================================

VX_TEST_CASE(traits_property_queries)
{
    VX_SECTION("alignment_of");
    {
        VX_STATIC_CHECK(traits::alignment_of<char>::value == 1);
        VX_STATIC_CHECK(traits::alignment_of<int>::value == alignof(int));
        VX_STATIC_CHECK(traits::alignment_of<double>::value == alignof(double));
        VX_STATIC_CHECK(traits::alignment_of<void*>::value == alignof(void*));
        VX_STATIC_CHECK(traits::alignment_of<Trivial>::value == alignof(Trivial));
        VX_STATIC_CHECK(traits::alignment_of<Empty>::value == alignof(Empty));
        VX_STATIC_CHECK(traits::alignment_of<int[4]>::value == alignof(int));
    }

    VX_SECTION("rank");
    {
        VX_STATIC_CHECK(traits::rank<int>::value == 0);
        VX_STATIC_CHECK(traits::rank<int*>::value == 0);
        VX_STATIC_CHECK(traits::rank<int[]>::value == 1);
        VX_STATIC_CHECK(traits::rank<int[3]>::value == 1);
        VX_STATIC_CHECK(traits::rank<int[3][4]>::value == 2);
        VX_STATIC_CHECK(traits::rank<int[][4][5]>::value == 3);
        VX_STATIC_CHECK(traits::rank<Trivial[2]>::value == 1);
    }

    VX_SECTION("extent");
    {
        VX_STATIC_CHECK(traits::extent<int>::value == 0);
        VX_STATIC_CHECK(traits::extent<int[]>::value == 0);
        VX_STATIC_CHECK(traits::extent<int[3]>::value == 3);
        VX_STATIC_CHECK(traits::extent<int[3][4], 0>::value == 3);
        VX_STATIC_CHECK(traits::extent<int[3][4], 1>::value == 4);
        VX_STATIC_CHECK(traits::extent<int[3][4], 2>::value == 0);
        VX_STATIC_CHECK(traits::extent<int[][4], 0>::value == 0);
        VX_STATIC_CHECK(traits::extent<int[][4], 1>::value == 4);
    }
}

//=============================================================================
// Transformations: const / volatile
//=============================================================================

VX_TEST_CASE(traits_cv_transformations)
{
    VX_SECTION("remove_const");
    {
        SAME(traits::remove_const_t<int>, int);
        SAME(traits::remove_const_t<const int>, int);
        SAME(traits::remove_const_t<volatile int>, volatile int);
        SAME(traits::remove_const_t<const volatile int>, volatile int);
        SAME(traits::remove_const_t<int* const>, int*);
        SAME(traits::remove_const_t<const int*>, const int*); // pointee const is untouched
        SAME(traits::remove_const_t<const int&>, const int&);
        SAME(traits::remove_const_t<const int[3]>, int[3]);
        SAME(traits::remove_const<const Trivial>::type, Trivial);
    }

    VX_SECTION("remove_volatile");
    {
        SAME(traits::remove_volatile_t<int>, int);
        SAME(traits::remove_volatile_t<volatile int>, int);
        SAME(traits::remove_volatile_t<const int>, const int);
        SAME(traits::remove_volatile_t<const volatile int>, const int);
        SAME(traits::remove_volatile_t<int* volatile>, int*);
        SAME(traits::remove_volatile_t<volatile int*>, volatile int*);
        SAME(traits::remove_volatile_t<volatile int&>, volatile int&);
    }

    VX_SECTION("remove_cv");
    {
        SAME(traits::remove_cv_t<int>, int);
        SAME(traits::remove_cv_t<const int>, int);
        SAME(traits::remove_cv_t<volatile int>, int);
        SAME(traits::remove_cv_t<const volatile int>, int);
        SAME(traits::remove_cv_t<const int*>, const int*);
        SAME(traits::remove_cv_t<const int* const volatile>, const int*);
        SAME(traits::remove_cv_t<const int&>, const int&);
        SAME(traits::remove_cv_t<const volatile int[3]>, int[3]);
        SAME(traits::remove_cv_t<const void>, void);
    }

    VX_SECTION("add_const");
    {
        SAME(traits::add_const_t<int>, const int);
        SAME(traits::add_const_t<const int>, const int);
        SAME(traits::add_const_t<volatile int>, const volatile int);
        SAME(traits::add_const_t<int*>, int* const);
        SAME(traits::add_const_t<int&>, int&); // const on a reference is ignored
        SAME(traits::add_const_t<void>, const void);
        SAME(traits::add_const_t<Trivial>, const Trivial);
    }

    VX_SECTION("add_volatile");
    {
        SAME(traits::add_volatile_t<int>, volatile int);
        SAME(traits::add_volatile_t<volatile int>, volatile int);
        SAME(traits::add_volatile_t<const int>, const volatile int);
        SAME(traits::add_volatile_t<int*>, int* volatile);
        SAME(traits::add_volatile_t<int&>, int&);
        SAME(traits::add_volatile_t<void>, volatile void);
    }

    VX_SECTION("add_cv");
    {
        SAME(traits::add_cv_t<int>, const volatile int);
        SAME(traits::add_cv_t<const int>, const volatile int);
        SAME(traits::add_cv_t<volatile int>, const volatile int);
        SAME(traits::add_cv_t<const volatile int>, const volatile int);
        SAME(traits::add_cv_t<int*>, int* const volatile);
        SAME(traits::add_cv_t<int&>, int&);
        SAME(traits::add_cv_t<void>, const volatile void);
    }

    VX_SECTION("copy_cv");
    {
        SAME(traits::copy_cv_t<int, double>, double);
        SAME(traits::copy_cv_t<const int, double>, const double);
        SAME(traits::copy_cv_t<volatile int, double>, volatile double);
        SAME(traits::copy_cv_t<const volatile int, double>, const volatile double);
        SAME(traits::copy_cv_t<const int, const volatile double>, const volatile double);
        SAME(traits::copy_cv_t<const int, volatile double>, const volatile double);
        SAME(traits::copy_cv_t<int, const double>, const double); // existing cv is preserved
    }
}

//=============================================================================
// Transformations: references
//=============================================================================

VX_TEST_CASE(traits_reference_transformations)
{
    VX_SECTION("remove_reference");
    {
        SAME(traits::remove_reference_t<int>, int);
        SAME(traits::remove_reference_t<int&>, int);
        SAME(traits::remove_reference_t<int&&>, int);
        SAME(traits::remove_reference_t<const int&>, const int);
        SAME(traits::remove_reference_t<int*>, int*);
        SAME(traits::remove_reference_t<int (&)[3]>, int[3]);
        SAME(traits::remove_reference_t<fn_t&>, fn_t);
        SAME(traits::remove_reference_t<void>, void);
    }

    VX_SECTION("remove_cv_ref");
    {
        SAME(traits::remove_cv_ref_t<int>, int);
        SAME(traits::remove_cv_ref_t<const int>, int);
        SAME(traits::remove_cv_ref_t<const int&>, int);
        SAME(traits::remove_cv_ref_t<volatile int&&>, int);
        SAME(traits::remove_cv_ref_t<const volatile int&>, int);
        SAME(traits::remove_cv_ref_t<const int*>, const int*);
        SAME(traits::remove_cv_ref_t<const int (&)[3]>, int[3]);
        SAME(traits::remove_cv_ref_t<const void>, void);
    }

    VX_SECTION("add_lvalue_reference");
    {
        SAME(traits::add_lvalue_reference_t<int>, int&);
        SAME(traits::add_lvalue_reference_t<int&>, int&);
        SAME(traits::add_lvalue_reference_t<int&&>, int&); // reference collapsing
        SAME(traits::add_lvalue_reference_t<const int>, const int&);
        SAME(traits::add_lvalue_reference_t<int*>, int*&);
        SAME(traits::add_lvalue_reference_t<void>, void);
        SAME(traits::add_lvalue_reference_t<const void>, const void);
        SAME(traits::add_lvalue_reference_t<fn_t>, fn_t&);
    }

    VX_SECTION("add_rvalue_reference");
    {
        SAME(traits::add_rvalue_reference_t<int>, int&&);
        SAME(traits::add_rvalue_reference_t<int&>, int&); // reference collapsing
        SAME(traits::add_rvalue_reference_t<int&&>, int&&);
        SAME(traits::add_rvalue_reference_t<const int>, const int&&);
        SAME(traits::add_rvalue_reference_t<void>, void);
        SAME(traits::add_rvalue_reference_t<const void>, const void);
    }

    // NOTE: assumes add_reference<T> behaves like add_lvalue_reference<T>.
    VX_SECTION("add_reference");
    {
        SAME(traits::add_reference_t<int>, int&);
        SAME(traits::add_reference_t<int&>, int&);
        SAME(traits::add_reference_t<void>, void);
    }

    // NOTE: assumes copy_reference<From, To> applies From's reference kind to To.
    VX_SECTION("copy_reference");
    {
        SAME(traits::copy_reference_t<int, double>, double);
        SAME(traits::copy_reference_t<int&, double>, double&);
        SAME(traits::copy_reference_t<int&&, double>, double&&);
        SAME(traits::copy_reference_t<int&, const double>, const double&);
    }

    // NOTE: assumes copy_cv_ref<From, To> = copy_reference(From, copy_cv(From, To)).
    VX_SECTION("copy_cv_ref");
    {
        SAME(traits::copy_cv_ref_t<int, double>, double);
        SAME(traits::copy_cv_ref_t<const int, double>, const double);
        SAME(traits::copy_cv_ref_t<int&, double>, double&);
        SAME(traits::copy_cv_ref_t<const int&, double>, const double&);
        SAME(traits::copy_cv_ref_t<volatile int&&, double>, volatile double&&);
        SAME(traits::copy_cv_ref_t<const volatile int&, double>, const volatile double&);
        SAME(traits::copy_cv_ref_t<const int&, volatile double>, const volatile double&);
    }
}

//=============================================================================
// Transformations: pointers and arrays
//=============================================================================

VX_TEST_CASE(traits_pointer_array_transformations)
{
    VX_SECTION("remove_pointer");
    {
        SAME(traits::remove_pointer_t<int>, int);
        SAME(traits::remove_pointer_t<int*>, int);
        SAME(traits::remove_pointer_t<int* const>, int);
        SAME(traits::remove_pointer_t<int* volatile>, int);
        SAME(traits::remove_pointer_t<int* const volatile>, int);
        SAME(traits::remove_pointer_t<const int*>, const int);
        SAME(traits::remove_pointer_t<int**>, int*);
        SAME(traits::remove_pointer_t<int&>, int&);
        SAME(traits::remove_pointer_t<void*>, void);
        SAME(traits::remove_pointer_t<fn_t*>, fn_t);
    }

    VX_SECTION("add_pointer");
    {
        SAME(traits::add_pointer_t<int>, int*);
        SAME(traits::add_pointer_t<int*>, int**);
        SAME(traits::add_pointer_t<int&>, int*);
        SAME(traits::add_pointer_t<int&&>, int*);
        SAME(traits::add_pointer_t<const int>, const int*);
        SAME(traits::add_pointer_t<const int&>, const int*);
        SAME(traits::add_pointer_t<void>, void*);
        SAME(traits::add_pointer_t<const void>, const void*);
        SAME(traits::add_pointer_t<fn_t>, fn_t*);
        SAME(traits::add_pointer_t<int[3]>, int (*)[3]);
    }

    VX_SECTION("remove_extent");
    {
        SAME(traits::remove_extent_t<int>, int);
        SAME(traits::remove_extent_t<int*>, int*);
        SAME(traits::remove_extent_t<int[]>, int);
        SAME(traits::remove_extent_t<int[3]>, int);
        SAME(traits::remove_extent_t<int[3][4]>, int[4]);
        SAME(traits::remove_extent_t<int[][4]>, int[4]);
        SAME(traits::remove_extent_t<const int[3]>, const int);
        SAME(traits::remove_extent_t<int (&)[3]>, int (&)[3]);
    }

    VX_SECTION("remove_all_extents");
    {
        SAME(traits::remove_all_extents_t<int>, int);
        SAME(traits::remove_all_extents_t<int*>, int*);
        SAME(traits::remove_all_extents_t<int[]>, int);
        SAME(traits::remove_all_extents_t<int[3]>, int);
        SAME(traits::remove_all_extents_t<int[3][4]>, int);
        SAME(traits::remove_all_extents_t<int[2][3][4]>, int);
        SAME(traits::remove_all_extents_t<const int[3][4]>, const int);
        SAME(traits::remove_all_extents_t<Trivial[2]>, Trivial);
    }
}

//=============================================================================
// Transformations: sign and size
//=============================================================================

VX_TEST_CASE(traits_sign_and_size)
{
    // integer_by_size is not tested: its template signature isn't visible to me.

    VX_SECTION("make_signed");
    {
        SAME(traits::make_signed_t<signed char>, signed char);
        SAME(traits::make_signed_t<unsigned char>, signed char);
        SAME(traits::make_signed_t<short>, short);
        SAME(traits::make_signed_t<unsigned short>, short);
        SAME(traits::make_signed_t<int>, int);
        SAME(traits::make_signed_t<unsigned int>, int);
        SAME(traits::make_signed_t<long>, long);
        SAME(traits::make_signed_t<unsigned long>, long);
        SAME(traits::make_signed_t<long long>, long long);
        SAME(traits::make_signed_t<unsigned long long>, long long);
        SAME(traits::make_signed_t<const unsigned>, const int);
        SAME(traits::make_signed_t<volatile unsigned>, volatile int);
        SAME(traits::make_signed_t<const volatile unsigned>, const volatile int);
        // char types: signed counterpart of the same size
        VX_STATIC_CHECK(sizeof(traits::make_signed_t<char>) == sizeof(char));
        VX_STATIC_CHECK(traits::is_signed<traits::make_signed_t<char>>::value);
        VX_STATIC_CHECK(sizeof(traits::make_signed_t<wchar_t>) == sizeof(wchar_t));
        VX_STATIC_CHECK(traits::is_signed<traits::make_signed_t<wchar_t>>::value);
        VX_STATIC_CHECK(sizeof(traits::make_signed_t<char16_t>) == sizeof(char16_t));
        VX_STATIC_CHECK(sizeof(traits::make_signed_t<char32_t>) == sizeof(char32_t));
        // enums: same size as the enum
        VX_STATIC_CHECK(sizeof(traits::make_signed_t<E>) == sizeof(E));
        VX_STATIC_CHECK(traits::is_signed<traits::make_signed_t<E>>::value);
    }

    VX_SECTION("make_unsigned");
    {
        SAME(traits::make_unsigned_t<signed char>, unsigned char);
        SAME(traits::make_unsigned_t<unsigned char>, unsigned char);
        SAME(traits::make_unsigned_t<short>, unsigned short);
        SAME(traits::make_unsigned_t<unsigned short>, unsigned short);
        SAME(traits::make_unsigned_t<int>, unsigned int);
        SAME(traits::make_unsigned_t<unsigned int>, unsigned int);
        SAME(traits::make_unsigned_t<long>, unsigned long);
        SAME(traits::make_unsigned_t<unsigned long>, unsigned long);
        SAME(traits::make_unsigned_t<long long>, unsigned long long);
        SAME(traits::make_unsigned_t<unsigned long long>, unsigned long long);
        SAME(traits::make_unsigned_t<const int>, const unsigned int);
        SAME(traits::make_unsigned_t<volatile int>, volatile unsigned int);
        SAME(traits::make_unsigned_t<const volatile int>, const volatile unsigned int);
        VX_STATIC_CHECK(sizeof(traits::make_unsigned_t<char>) == sizeof(char));
        VX_STATIC_CHECK(traits::is_unsigned<traits::make_unsigned_t<char>>::value);
        VX_STATIC_CHECK(sizeof(traits::make_unsigned_t<wchar_t>) == sizeof(wchar_t));
        VX_STATIC_CHECK(traits::is_unsigned<traits::make_unsigned_t<wchar_t>>::value);
        VX_STATIC_CHECK(sizeof(traits::make_unsigned_t<E>) == sizeof(E));
        VX_STATIC_CHECK(traits::is_unsigned<traits::make_unsigned_t<E>>::value);
    }
}

//=============================================================================
// Transformations: other
//=============================================================================

VX_TEST_CASE(traits_other_transformations)
{
    VX_SECTION("decay");
    {
        SAME(traits::decay_t<int>, int);
        SAME(traits::decay_t<const int>, int);
        SAME(traits::decay_t<volatile int>, int);
        SAME(traits::decay_t<int&>, int);
        SAME(traits::decay_t<const int&>, int);
        SAME(traits::decay_t<int&&>, int);
        SAME(traits::decay_t<int[3]>, int*);
        SAME(traits::decay_t<int[]>, int*);
        SAME(traits::decay_t<const int[3]>, const int*);
        SAME(traits::decay_t<int (&)[3]>, int*);
        SAME(traits::decay_t<int[2][3]>, int (*)[3]);
        SAME(traits::decay_t<fn_t>, fn_t*);
        SAME(traits::decay_t<fn_t&>, fn_t*);
        SAME(traits::decay_t<fn_t*>, fn_t*);
        SAME(traits::decay_t<int* const>, int*);
        SAME(traits::decay_t<const int*>, const int*);
        SAME(traits::decay_t<void>, void);
        SAME(traits::decay_t<Trivial>, Trivial);
    }

    VX_SECTION("common_type");
    {
        SAME(traits::common_type_t<int>, int);
        SAME(traits::common_type_t<const int>, int); // decays
        SAME(traits::common_type_t<int, int>, int);
        SAME(traits::common_type_t<int, double>, double);
        SAME(traits::common_type_t<double, int>, double);
        SAME(traits::common_type_t<int, long>, long);
        SAME(traits::common_type_t<char, short>, int); // promotion
        SAME(traits::common_type_t<float, double>, double);
        SAME(traits::common_type_t<int, double, float>, double);
        SAME(traits::common_type_t<int, long, long long>, long long);
        SAME(traits::common_type_t<Derived*, Base*>, Base*);
        SAME(traits::common_type_t<int&, int&>, int);
        SAME(traits::common_type_t<const int&, int>, int);
    }

    VX_SECTION("underlying_type");
    {
#if defined(VX_DETAIL_TRAITS_UNDERLYING_TYPE)
        SAME(traits::underlying_type_t<E>, unsigned char);
        SAME(traits::underlying_type_t<SE>, int); // default for scoped enums
        SAME(traits::underlying_type<E>::type, unsigned char);
#endif
    }

    VX_SECTION("invoke_result");
    {
        SAME(traits::invoke_result_t<int (*)(double), double>, int);
        SAME(traits::invoke_result_t<void (*)()>, void);
        SAME(traits::invoke_result_t<fn_t&>, void);
        SAME(traits::invoke_result_t<const int& (*)(int), int>, const int&);
        SAME(traits::invoke_result_t<void (HasMembers::*)() const, const HasMembers*>, void);
#if defined(VX_DETAIL_TRAITS_IS_CLASS)
        SAME(traits::invoke_result_t<void (HasMembers::*)(), HasMembers&>, void);
        SAME(traits::invoke_result_t<int HasMembers::*, HasMembers&>, int&);
        SAME(traits::invoke_result_t<int HasMembers::*, const HasMembers&>, const int&);
        SAME(traits::invoke_result_t<int HasMembers::*, HasMembers&&>, int&&);
#endif
        SAME(traits::invoke_result<int (*)(double), double>::type, int);
    }
}

//=============================================================================
// value_type
//=============================================================================

VX_TEST_CASE(traits_value_type)
{
    VX_SECTION("nested value_type");
    {
        SAME(traits::value_type_t<std::vector<int>>, int);
        SAME(traits::value_type_t<std::list<double>>, double);
        SAME(traits::value_type_t<std::array<char, 4>>, char);
        SAME(traits::value_type_t<std::string>, char);
        SAME(traits::value_type_t<WithValueType>, long);
        SAME(traits::value_type_t<WithConstValueType>, const int); // taken verbatim
        SAME(traits::value_type<std::vector<int>>::type, int);
    }

    VX_SECTION("pointers");
    {
        SAME(traits::value_type_t<int*>, int);
        SAME(traits::value_type_t<const int*>, int); // pointee cv stripped
        SAME(traits::value_type_t<volatile int*>, int);
        SAME(traits::value_type_t<int* const>, int);
        SAME(traits::value_type_t<const int* const volatile>, int);
        SAME(traits::value_type_t<int**>, int*);
        SAME(traits::value_type_t<Trivial*>, Trivial);
        SAME(traits::value_type_t<void*>, void);
    }

    VX_SECTION("arrays");
    {
        SAME(traits::value_type_t<int[3]>, int);
        SAME(traits::value_type_t<int[]>, int);
        SAME(traits::value_type_t<const int[3]>, int);
        SAME(traits::value_type_t<volatile int[3]>, int);
        SAME(traits::value_type_t<int[2][3]>, int[3]); // one level only
        SAME(traits::value_type_t<Trivial[4]>, Trivial);
    }

    VX_SECTION("cv and reference are ignored");
    {
        SAME(traits::value_type_t<std::vector<int>&>, int);
        SAME(traits::value_type_t<const std::vector<int>&>, int);
        SAME(traits::value_type_t<std::vector<int>&&>, int);
        SAME(traits::value_type_t<const volatile WithValueType>, long);
        SAME(traits::value_type_t<int (&)[3]>, int);
        SAME(traits::value_type_t<const int (&)[3]>, int);
        SAME(traits::value_type_t<int* const&>, int);
    }

    VX_SECTION("has_value_type");
    {
        YES(has_value_type, std::vector<int>);
        YES(has_value_type, const std::vector<int>&);
        YES(has_value_type, WithValueType);
        YES(has_value_type, int*);
        YES(has_value_type, const int*);
        YES(has_value_type, int[3]);
        YES(has_value_type, int[]);
        YES(has_value_type, int (&)[3]);
        NO(has_value_type, int);
        NO(has_value_type, void);
        NO(has_value_type, decltype(nullptr));
        NO(has_value_type, Trivial);
        NO(has_value_type, Empty);
        NO(has_value_type, E);
        NO(has_value_type, fn_t);
        NO(has_value_type, MemberRange); // begin()/end() alone is not a value_type
    }

    VX_SECTION("SFINAE-friendly");
    {
        YES(is_detected, value_type_alias_t, std::vector<int>);
        YES(is_detected, value_type_alias_t, int*);
        NO(is_detected, value_type_alias_t, int);
        NO(is_detected, value_type_alias_t, Trivial);
        NO(is_detected, value_type_alias_t, void);
    }
}

//=============================================================================
// strip, unwrap_enum, character and iterator traits
//=============================================================================

namespace {

enum class small_enum : short
{
};

} // namespace

VX_STATIC_CHECK(std::is_same<VX_TRAITS_STRIP_T(const int&), int>::value);
VX_STATIC_CHECK(std::is_same<VX_TRAITS_STRIP_T(volatile int&&), int>::value);

VX_STATIC_CHECK(std::is_same<traits::unwrap_enum<small_enum>::type, short>::value);
VX_STATIC_CHECK(std::is_same<traits::unwrap_enum<long>::type, long>::value);

VX_STATIC_CHECK(traits::is_character_iterator<const char*>::value);
VX_STATIC_CHECK(traits::is_char_iter<std::wstring::iterator>::value);
VX_STATIC_CHECK(!traits::is_character_iterator<int*>::value);
VX_STATIC_CHECK(!traits::is_character_iterator<int>::value);
VX_STATIC_CHECK(traits::is_character_forward_iterator<std::list<char>::iterator>::value);
VX_STATIC_CHECK(traits::is_char_forward_iter<char16_t*>::value);
VX_STATIC_CHECK(traits::is_character_iterator<std::istreambuf_iterator<char>>::value);
VX_STATIC_CHECK(!traits::is_character_forward_iterator<std::istreambuf_iterator<char>>::value);

VX_STATIC_CHECK(traits::iterators_are_contiguous<int*, const char*>::value);
VX_STATIC_CHECK(!traits::iterators_are_contiguous<int*, std::list<int>::iterator>::value);
VX_STATIC_CHECK(traits::iterator_is_volatile<volatile int*>::value);
VX_STATIC_CHECK(!traits::iterator_is_volatile<const int*>::value);

//=============================================================================
// Entry point
//=============================================================================

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
