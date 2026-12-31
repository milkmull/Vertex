#include <cstddef>
#include <type_traits>
#include <utility>

#include "vertex/config/feature_detection.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

#define VX_TEST_CHK(id, ...) \
    do \
    { \
        if (!(__VA_ARGS__)) \
        { \
            return id; \
        } \
    } while (0)

template <typename C>
constexpr C ch(const int c)
{
    return static_cast<C>(c);
}

// Unsigned code of c, computed independently of str::detail::code.
template <typename C>
constexpr unsigned long long uval(const C c)
{
    return static_cast<unsigned long long>(static_cast<typename std::make_unsigned<C>::type>(c));
}

// The first 256 values are 0..255. The extras are wide values; several have
// 'A', 'a' or '0' in the low byte, so a truncating implementation would
// misclassify them. For narrow types they truncate, and the reference works on
// the truncated value, so expectations stay consistent.
constexpr unsigned long long k_extras[] = {
    0x100,
    0x141,
    0x161,
    0x17F,
    0x1000,
    0xFF41,
    0xFFFF,
    0x10041,
    0x10061,
    0xFFFFFFFFull,
};
constexpr size_t k_extra_count = sizeof(k_extras) / sizeof(k_extras[0]);
constexpr size_t k_value_count = 256 + k_extra_count;

template <typename C>
constexpr C value_at(const size_t i)
{
    return static_cast<C>(i < 256 ? static_cast<unsigned long long>(i) : k_extras[i - 256]);
}

// reference model (ASCII only), over unsigned codes
constexpr bool r_upper(const unsigned long long u)
{ return u >= 65 && u <= 90; }
constexpr bool r_lower(const unsigned long long u)
{ return u >= 97 && u <= 122; }
constexpr bool r_digit(const unsigned long long u)
{ return u >= 48 && u <= 57; }
constexpr bool r_alpha(const unsigned long long u)
{ return r_upper(u) || r_lower(u); }
constexpr bool r_alnum(const unsigned long long u)
{ return r_alpha(u) || r_digit(u); }
constexpr bool r_ascii(const unsigned long long u)
{ return u < 128; }
constexpr bool r_space(const unsigned long long u)
{ return u == 32 || (u >= 9 && u <= 13); }
constexpr bool r_blank(const unsigned long long u)
{ return u == 32 || u == 9; }
constexpr bool r_ctrl(const unsigned long long u)
{ return u < 32 || u == 127; }
constexpr bool r_graph(const unsigned long long u)
{ return u >= 33 && u <= 126; }
constexpr bool r_print(const unsigned long long u)
{ return r_graph(u) || u == 32; }

constexpr bool r_punct(const unsigned long long u)
{
    const char* p = "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";
    for (; *p; ++p)
    {
        if (static_cast<unsigned long long>(*p) == u)
        {
            return true;
        }
    }
    return false;
}

constexpr bool r_hex(const unsigned long long u)
{
    return r_digit(u) || (u >= 65 && u <= 70) || (u >= 97 && u <= 102);
}

constexpr int r_hex_value(const unsigned long long u)
{
    return r_digit(u)           ? static_cast<int>(u - 48)
        : (u >= 65 && u <= 70)  ? static_cast<int>(u - 65) + 10
        : (u >= 97 && u <= 102) ? static_cast<int>(u - 97) + 10
                                : -1;
}

constexpr unsigned long long r_to_lower(const unsigned long long u)
{ return r_upper(u) ? u + 32 : u; }
constexpr unsigned long long r_to_upper(const unsigned long long u)
{ return r_lower(u) ? u - 32 : u; }

constexpr int r_cmp(const unsigned long long a, const unsigned long long b)
{
    return a < b ? -1 : a > b ? 1
                              : 0;
}

const char* type_name(char)
{ return "char"; }
const char* type_name(wchar_t)
{ return "wchar_t"; }
const char* type_name(char16_t)
{ return "char16_t"; }
const char* type_name(char32_t)
{ return "char32_t"; }
#if VX_HAVE_STD_CHAR8_T
const char* type_name(char8_t)
{ return "char8_t"; }
#endif

// A failing id is `check + 1000 * (value_index + 1)` for the per-value loops.
template <typename C>
void run_scenario(const char* name, int (*fn)())
{
    const int r = fn();
    if (r != 0)
    {
        VX_MESSAGE("  %s<%s> failed at check %d, value index %d (-1 = not per-value)",
            name,
            type_name(C{}),
            r % 1000,
            r / 1000 - 1);
    }
    VX_CHECK(r == 0);
}

#if VX_HAVE_STD_CHAR8_T
    #define VX_TEST_RUN_CHAR8(fn)    run_scenario<char8_t>(#fn, fn<char8_t>);
    #define VX_TEST_STATIC_CHAR8(fn) VX_STATIC_CHECK(fn<char8_t>() == 0);
#else
    #define VX_TEST_RUN_CHAR8(fn)
    #define VX_TEST_STATIC_CHAR8(fn)
#endif

#define VX_TEST_RUN_ALL(fn) \
    do \
    { \
        run_scenario<char>(#fn, fn<char>); \
        run_scenario<wchar_t>(#fn, fn<wchar_t>); \
        run_scenario<char16_t>(#fn, fn<char16_t>); \
        run_scenario<char32_t>(#fn, fn<char32_t>); \
        VX_TEST_RUN_CHAR8(fn) \
    } while (0)

#define VX_TEST_STATIC_ALL(fn) \
    VX_TEST_STATIC_CHAR8(fn) \
    VX_STATIC_CHECK(fn<char>() == 0); \
    VX_STATIC_CHECK(fn<wchar_t>() == 0); \
    VX_STATIC_CHECK(fn<char16_t>() == 0); \
    VX_STATIC_CHECK(fn<char32_t>() == 0)

//=========================================================================
// overload constraints (VX_REQUIRES): detection traits
//=========================================================================

// Lets one detector macro see both str and str::ascii
namespace probe {
using namespace str;
using namespace str::ascii;
} // namespace probe

#define VX_TEST_DETECT1(fn) \
    template <typename T, typename = void> \
    struct can_##fn : std::false_type \
    {}; \
    template <typename T> \
    struct can_##fn<T, decltype(void(probe::fn(std::declval<T>())))> : std::true_type \
    {}

#define VX_TEST_DETECT2(fn) \
    template <typename T, typename U, typename = void> \
    struct can_##fn : std::false_type \
    {}; \
    template <typename T, typename U> \
    struct can_##fn<T, U, decltype(void(probe::fn(std::declval<T>(), std::declval<U>())))> : std::true_type \
    {}

VX_TEST_DETECT1(is_upper);
VX_TEST_DETECT1(is_lower);
VX_TEST_DETECT1(is_alpha);
VX_TEST_DETECT1(is_digit);
VX_TEST_DETECT1(is_alnum);
VX_TEST_DETECT1(is_ascii);
VX_TEST_DETECT1(is_space);
VX_TEST_DETECT1(is_blank);
VX_TEST_DETECT1(is_ctrl);
VX_TEST_DETECT1(is_print);
VX_TEST_DETECT1(is_graph);
VX_TEST_DETECT1(is_punct);
VX_TEST_DETECT1(is_hex_digit);
VX_TEST_DETECT1(hex_value);
VX_TEST_DETECT2(compare);

// str and str::ascii share names, so each namespace needs its own detector
#define VX_TEST_DETECT_CASE(name, ns) \
    template <typename T, typename = void> \
    struct can_##name##to_lower : std::false_type \
    {}; \
    template <typename T> \
    struct can_##name##to_lower<T, decltype(void(ns::to_lower(std::declval<T>())))> : std::true_type \
    {}; \
    template <typename T, typename = void> \
    struct can_##name##to_upper : std::false_type \
    {}; \
    template <typename T> \
    struct can_##name##to_upper<T, decltype(void(ns::to_upper(std::declval<T>())))> : std::true_type \
    {}; \
    template <typename T, typename U, typename = void> \
    struct can_##name##case_compare : std::false_type \
    {}; \
    template <typename T, typename U> \
    struct can_##name##case_compare<T, U, decltype(void(ns::case_compare(std::declval<T>(), std::declval<U>())))> : std::true_type \
    {}

VX_TEST_DETECT_CASE(, str);
VX_TEST_DETECT_CASE(ascii_, str::ascii);

#define VX_TEST_CONSTRAINED1(fn) \
    VX_STATIC_CHECK((can_##fn<char>::value)); \
    VX_STATIC_CHECK((can_##fn<wchar_t>::value)); \
    VX_STATIC_CHECK((can_##fn<char16_t>::value)); \
    VX_STATIC_CHECK((can_##fn<char32_t>::value)); \
    VX_STATIC_CHECK((!can_##fn<int>::value)); \
    VX_STATIC_CHECK((!can_##fn<double>::value)); \
    VX_STATIC_CHECK((!can_##fn<const char*>::value))

#define VX_TEST_CONSTRAINED2(fn) \
    VX_STATIC_CHECK((can_##fn<char, char>::value)); \
    VX_STATIC_CHECK((can_##fn<char32_t, char32_t>::value)); \
    VX_STATIC_CHECK((!can_##fn<int, int>::value)); \
    VX_STATIC_CHECK((!can_##fn<double, double>::value)); \
    VX_STATIC_CHECK((!can_##fn<char, char32_t>::value)) /* C must deduce to one type */

VX_TEST_CONSTRAINED1(is_upper);
VX_TEST_CONSTRAINED1(is_lower);
VX_TEST_CONSTRAINED1(is_alpha);
VX_TEST_CONSTRAINED1(is_digit);
VX_TEST_CONSTRAINED1(is_alnum);
VX_TEST_CONSTRAINED1(is_ascii);
VX_TEST_CONSTRAINED1(is_space);
VX_TEST_CONSTRAINED1(is_blank);
VX_TEST_CONSTRAINED1(is_ctrl);
VX_TEST_CONSTRAINED1(is_print);
VX_TEST_CONSTRAINED1(is_graph);
VX_TEST_CONSTRAINED1(is_punct);
VX_TEST_CONSTRAINED1(is_hex_digit);
VX_TEST_CONSTRAINED1(hex_value);
VX_TEST_CONSTRAINED1(to_lower);
VX_TEST_CONSTRAINED1(to_upper);
VX_TEST_CONSTRAINED1(ascii_to_lower);
VX_TEST_CONSTRAINED1(ascii_to_upper);
VX_TEST_CONSTRAINED2(compare);
VX_TEST_CONSTRAINED2(case_compare);
VX_TEST_CONSTRAINED2(ascii_case_compare);

#if VX_HAVE_STD_CHAR8_T
VX_STATIC_CHECK((can_is_upper<char8_t>::value));
VX_STATIC_CHECK((can_to_lower<char8_t>::value));
VX_STATIC_CHECK((can_compare<char8_t, char8_t>::value));
#endif

//=========================================================================
// signatures
//=========================================================================

template <typename C>
constexpr int signatures_scenario()
{
    using std::declval;

    VX_TEST_CHK(1, (std::is_same<decltype(str::is_upper(declval<C>())), bool>::value));
    VX_TEST_CHK(2, (std::is_same<decltype(str::is_lower(declval<C>())), bool>::value));
    VX_TEST_CHK(3, (std::is_same<decltype(str::is_alpha(declval<C>())), bool>::value));
    VX_TEST_CHK(4, (std::is_same<decltype(str::is_digit(declval<C>())), bool>::value));
    VX_TEST_CHK(5, (std::is_same<decltype(str::is_alnum(declval<C>())), bool>::value));
    VX_TEST_CHK(6, (std::is_same<decltype(str::is_ascii(declval<C>())), bool>::value));
    VX_TEST_CHK(7, (std::is_same<decltype(str::is_space(declval<C>())), bool>::value));
    VX_TEST_CHK(8, (std::is_same<decltype(str::is_blank(declval<C>())), bool>::value));
    VX_TEST_CHK(9, (std::is_same<decltype(str::is_ctrl(declval<C>())), bool>::value));
    VX_TEST_CHK(10, (std::is_same<decltype(str::is_print(declval<C>())), bool>::value));
    VX_TEST_CHK(11, (std::is_same<decltype(str::is_graph(declval<C>())), bool>::value));
    VX_TEST_CHK(12, (std::is_same<decltype(str::is_punct(declval<C>())), bool>::value));
    VX_TEST_CHK(13, (std::is_same<decltype(str::is_hex_digit(declval<C>())), bool>::value));
    VX_TEST_CHK(14, (std::is_same<decltype(str::hex_value(declval<C>())), int>::value));
    VX_TEST_CHK(15, (std::is_same<decltype(str::to_lower(declval<C>())), C>::value));
    VX_TEST_CHK(16, (std::is_same<decltype(str::to_upper(declval<C>())), C>::value));
    VX_TEST_CHK(17, (std::is_same<decltype(str::ascii::to_lower(declval<C>())), C>::value));
    VX_TEST_CHK(18, (std::is_same<decltype(str::ascii::to_upper(declval<C>())), C>::value));
    VX_TEST_CHK(19, (std::is_same<decltype(str::compare(declval<C>(), declval<C>())), int>::value));
    VX_TEST_CHK(20, (std::is_same<decltype(str::case_compare(declval<C>(), declval<C>())), int>::value));
    VX_TEST_CHK(21, (std::is_same<decltype(str::ascii::case_compare(declval<C>(), declval<C>())), int>::value));

    VX_TEST_CHK(31, noexcept(str::is_upper(declval<C>())));
    VX_TEST_CHK(32, noexcept(str::is_lower(declval<C>())));
    VX_TEST_CHK(33, noexcept(str::is_alpha(declval<C>())));
    VX_TEST_CHK(34, noexcept(str::is_digit(declval<C>())));
    VX_TEST_CHK(35, noexcept(str::is_alnum(declval<C>())));
    VX_TEST_CHK(36, noexcept(str::is_ascii(declval<C>())));
    VX_TEST_CHK(37, noexcept(str::is_space(declval<C>())));
    VX_TEST_CHK(38, noexcept(str::is_blank(declval<C>())));
    VX_TEST_CHK(39, noexcept(str::is_ctrl(declval<C>())));
    VX_TEST_CHK(40, noexcept(str::is_print(declval<C>())));
    VX_TEST_CHK(41, noexcept(str::is_graph(declval<C>())));
    VX_TEST_CHK(42, noexcept(str::is_punct(declval<C>())));
    VX_TEST_CHK(43, noexcept(str::is_hex_digit(declval<C>())));
    VX_TEST_CHK(44, noexcept(str::hex_value(declval<C>())));
    VX_TEST_CHK(45, noexcept(str::to_lower(declval<C>())));
    VX_TEST_CHK(46, noexcept(str::to_upper(declval<C>())));
    VX_TEST_CHK(47, noexcept(str::ascii::to_lower(declval<C>())));
    VX_TEST_CHK(48, noexcept(str::ascii::to_upper(declval<C>())));
    VX_TEST_CHK(49, noexcept(str::compare(declval<C>(), declval<C>())));
    VX_TEST_CHK(50, noexcept(str::case_compare(declval<C>(), declval<C>())));
    VX_TEST_CHK(51, noexcept(str::ascii::case_compare(declval<C>(), declval<C>())));
    return 0;
}

VX_TEST_STATIC_ALL(signatures_scenario);

//=========================================================================
// classification against the reference model
//=========================================================================

template <typename C>
constexpr int classify_scenario()
{
    for (size_t i = 0; i < k_value_count; ++i)
    {
        const C c = value_at<C>(i);
        const unsigned long long u = uval(c);
        const int tag = 1000 * (static_cast<int>(i) + 1);

        VX_TEST_CHK(tag + 1, str::is_upper(c) == r_upper(u));
        VX_TEST_CHK(tag + 2, str::is_lower(c) == r_lower(u));
        VX_TEST_CHK(tag + 3, str::is_alpha(c) == r_alpha(u));
        VX_TEST_CHK(tag + 4, str::is_digit(c) == r_digit(u));
        VX_TEST_CHK(tag + 5, str::is_alnum(c) == r_alnum(u));
        VX_TEST_CHK(tag + 6, str::is_ascii(c) == r_ascii(u));
        VX_TEST_CHK(tag + 7, str::is_space(c) == r_space(u));
        VX_TEST_CHK(tag + 8, str::is_blank(c) == r_blank(u));
        VX_TEST_CHK(tag + 9, str::is_ctrl(c) == r_ctrl(u));
        VX_TEST_CHK(tag + 10, str::is_print(c) == r_print(u));
        VX_TEST_CHK(tag + 11, str::is_graph(c) == r_graph(u));
        VX_TEST_CHK(tag + 12, str::is_punct(c) == r_punct(u));
        VX_TEST_CHK(tag + 13, str::is_hex_digit(c) == r_hex(u));
        VX_TEST_CHK(tag + 14, str::hex_value(c) == r_hex_value(u));
    }
    return 0;
}

// Relationships that must hold for every character, independent of the reference.
template <typename C>
constexpr int relations_scenario()
{
    for (size_t i = 0; i < k_value_count; ++i)
    {
        const C c = value_at<C>(i);
        const int tag = 1000 * (static_cast<int>(i) + 1);

        VX_TEST_CHK(tag + 1, !(str::is_upper(c) && str::is_lower(c)));
        VX_TEST_CHK(tag + 2, !(str::is_alpha(c) && str::is_digit(c)));
        VX_TEST_CHK(tag + 3, !(str::is_punct(c) && str::is_alnum(c)));
        VX_TEST_CHK(tag + 4, !(str::is_graph(c) && str::is_space(c)));
        VX_TEST_CHK(tag + 5, str::is_print(c) == (str::is_graph(c) || c == ch<C>(' ')));
        VX_TEST_CHK(tag + 6, !(str::is_print(c) && str::is_ctrl(c)));
        VX_TEST_CHK(tag + 7, !str::is_ctrl(c) || str::is_ascii(c));
        VX_TEST_CHK(tag + 8, !str::is_print(c) || str::is_ascii(c));
        VX_TEST_CHK(tag + 9, !str::is_space(c) || str::is_ascii(c));
        VX_TEST_CHK(tag + 10, !str::is_blank(c) || str::is_space(c));
        VX_TEST_CHK(tag + 11, str::is_hex_digit(c) == (str::hex_value(c) >= 0));
        VX_TEST_CHK(tag + 12, !str::is_hex_digit(c) || str::is_alnum(c));
        VX_TEST_CHK(tag + 13, str::hex_value(c) <= 15);

        // ASCII graph characters split exactly into alnum and punct
        VX_TEST_CHK(tag + 14, str::is_graph(c) == (str::is_alnum(c) || str::is_punct(c)));
    }
    return 0;
}

VX_TEST_STATIC_ALL(classify_scenario);
VX_TEST_STATIC_ALL(relations_scenario);

//=========================================================================
// readable spot checks (boundaries), so a mistake in the reference model
// above cannot hide a header bug
//=========================================================================

template <typename C>
constexpr int spot_scenario()
{
    // letters: the characters just outside each range
    VX_TEST_CHK(1, str::is_upper(ch<C>('A')) && str::is_upper(ch<C>('Z')));
    VX_TEST_CHK(2, !str::is_upper(ch<C>('@')) && !str::is_upper(ch<C>('[')));
    VX_TEST_CHK(3, str::is_lower(ch<C>('a')) && str::is_lower(ch<C>('z')));
    VX_TEST_CHK(4, !str::is_lower(ch<C>('`')) && !str::is_lower(ch<C>('{')));
    VX_TEST_CHK(5, !str::is_upper(ch<C>('a')) && !str::is_lower(ch<C>('A')));

    // digits
    VX_TEST_CHK(6, str::is_digit(ch<C>('0')) && str::is_digit(ch<C>('9')));
    VX_TEST_CHK(7, !str::is_digit(ch<C>('/')) && !str::is_digit(ch<C>(':')));

    // alpha / alnum
    VX_TEST_CHK(8, str::is_alpha(ch<C>('m')) && str::is_alpha(ch<C>('M')));
    VX_TEST_CHK(9, !str::is_alpha(ch<C>('5')) && !str::is_alpha(ch<C>('_')));
    VX_TEST_CHK(10, str::is_alnum(ch<C>('5')) && str::is_alnum(ch<C>('q')) && !str::is_alnum(ch<C>('-')));

    // ascii
    VX_TEST_CHK(11, str::is_ascii(ch<C>(0)) && str::is_ascii(ch<C>(0x7F)));
    VX_TEST_CHK(12, !str::is_ascii(ch<C>(0x80)) && !str::is_ascii(ch<C>(0xFF)));

    // whitespace
    VX_TEST_CHK(13, str::is_space(ch<C>(' ')) && str::is_space(ch<C>('\t')) && str::is_space(ch<C>('\n')));
    VX_TEST_CHK(14, str::is_space(ch<C>('\v')) && str::is_space(ch<C>('\f')) && str::is_space(ch<C>('\r')));
    VX_TEST_CHK(15, !str::is_space(ch<C>('a')) && !str::is_space(ch<C>(0)) && !str::is_space(ch<C>(0xA0)));
    VX_TEST_CHK(16, str::is_blank(ch<C>(' ')) && str::is_blank(ch<C>('\t')));
    VX_TEST_CHK(17, !str::is_blank(ch<C>('\n')) && !str::is_blank(ch<C>('\r')) && !str::is_blank(ch<C>('\v')));

    // control / print / graph
    VX_TEST_CHK(18, str::is_ctrl(ch<C>(0)) && str::is_ctrl(ch<C>(0x1F)) && str::is_ctrl(ch<C>(0x7F)));
    VX_TEST_CHK(19, !str::is_ctrl(ch<C>(' ')) && !str::is_ctrl(ch<C>('~')) && !str::is_ctrl(ch<C>(0x80)));
    VX_TEST_CHK(20, str::is_print(ch<C>(' ')) && str::is_print(ch<C>('~')));
    VX_TEST_CHK(21, !str::is_print(ch<C>(0x1F)) && !str::is_print(ch<C>(0x7F)));
    VX_TEST_CHK(22, !str::is_graph(ch<C>(' ')) && str::is_graph(ch<C>('!')) && str::is_graph(ch<C>('~')));
    VX_TEST_CHK(23, !str::is_graph(ch<C>(0x7F)));

    // punct
    VX_TEST_CHK(24, str::is_punct(ch<C>('!')) && str::is_punct(ch<C>('/')) && str::is_punct(ch<C>(':')));
    VX_TEST_CHK(25, str::is_punct(ch<C>('@')) && str::is_punct(ch<C>('[')) && str::is_punct(ch<C>('`')));
    VX_TEST_CHK(26, str::is_punct(ch<C>('{')) && str::is_punct(ch<C>('~')));
    VX_TEST_CHK(27, !str::is_punct(ch<C>(' ')) && !str::is_punct(ch<C>('a')) && !str::is_punct(ch<C>('0')));

    // hex
    VX_TEST_CHK(28, str::is_hex_digit(ch<C>('0')) && str::is_hex_digit(ch<C>('9')));
    VX_TEST_CHK(29, str::is_hex_digit(ch<C>('a')) && str::is_hex_digit(ch<C>('f')));
    VX_TEST_CHK(30, str::is_hex_digit(ch<C>('A')) && str::is_hex_digit(ch<C>('F')));
    VX_TEST_CHK(31, !str::is_hex_digit(ch<C>('g')) && !str::is_hex_digit(ch<C>('G')));
    VX_TEST_CHK(32, !str::is_hex_digit(ch<C>('/')) && !str::is_hex_digit(ch<C>(':')));
    VX_TEST_CHK(33, !str::is_hex_digit(ch<C>('@')) && !str::is_hex_digit(ch<C>('`')));

    VX_TEST_CHK(34, str::hex_value(ch<C>('0')) == 0);
    VX_TEST_CHK(35, str::hex_value(ch<C>('9')) == 9);
    VX_TEST_CHK(36, str::hex_value(ch<C>('a')) == 10);
    VX_TEST_CHK(37, str::hex_value(ch<C>('f')) == 15);
    VX_TEST_CHK(38, str::hex_value(ch<C>('A')) == 10);
    VX_TEST_CHK(39, str::hex_value(ch<C>('F')) == 15);
    VX_TEST_CHK(40, str::hex_value(ch<C>('g')) == -1);
    VX_TEST_CHK(41, str::hex_value(ch<C>('G')) == -1);
    VX_TEST_CHK(42, str::hex_value(ch<C>('/')) == -1);
    VX_TEST_CHK(43, str::hex_value(ch<C>(':')) == -1);
    VX_TEST_CHK(44, str::hex_value(ch<C>('@')) == -1);
    VX_TEST_CHK(45, str::hex_value(ch<C>('`')) == -1);
    VX_TEST_CHK(46, str::hex_value(ch<C>(0)) == -1);
    return 0;
}

VX_TEST_STATIC_ALL(spot_scenario);

//=========================================================================
// to_lower / to_upper
//=========================================================================

template <typename C>
constexpr int convert_scenario()
{
    for (size_t i = 0; i < k_value_count; ++i)
    {
        const C c = value_at<C>(i);
        const unsigned long long u = uval(c);
        const int tag = 1000 * (static_cast<int>(i) + 1);

        VX_TEST_CHK(tag + 1, str::to_lower(c) == static_cast<C>(r_to_lower(u)));
        VX_TEST_CHK(tag + 2, str::to_upper(c) == static_cast<C>(r_to_upper(u)));

        // idempotent
        VX_TEST_CHK(tag + 3, str::to_lower(str::to_lower(c)) == str::to_lower(c));
        VX_TEST_CHK(tag + 4, str::to_upper(str::to_upper(c)) == str::to_upper(c));

        // letters round-trip through the other case; everything else is untouched
        if (r_alpha(u))
        {
            VX_TEST_CHK(tag + 5, str::is_lower(str::to_lower(c)));
            VX_TEST_CHK(tag + 6, str::is_upper(str::to_upper(c)));
        }
        else
        {
            VX_TEST_CHK(tag + 7, str::to_lower(c) == c);
            VX_TEST_CHK(tag + 8, str::to_upper(c) == c);
        }
    }

    VX_TEST_CHK(1, str::to_lower(ch<C>('A')) == ch<C>('a'));
    VX_TEST_CHK(2, str::to_lower(ch<C>('Z')) == ch<C>('z'));
    VX_TEST_CHK(3, str::to_lower(ch<C>('a')) == ch<C>('a'));
    VX_TEST_CHK(4, str::to_lower(ch<C>('@')) == ch<C>('@'));
    VX_TEST_CHK(5, str::to_lower(ch<C>('[')) == ch<C>('['));
    VX_TEST_CHK(6, str::to_upper(ch<C>('a')) == ch<C>('A'));
    VX_TEST_CHK(7, str::to_upper(ch<C>('z')) == ch<C>('Z'));
    VX_TEST_CHK(8, str::to_upper(ch<C>('A')) == ch<C>('A'));
    VX_TEST_CHK(9, str::to_upper(ch<C>('`')) == ch<C>('`'));
    VX_TEST_CHK(10, str::to_upper(ch<C>('{')) == ch<C>('{'));
    VX_TEST_CHK(11, str::to_lower(ch<C>('5')) == ch<C>('5'));
    VX_TEST_CHK(12, str::to_upper(ch<C>(0)) == C{});
    return 0;
}

VX_TEST_STATIC_ALL(convert_scenario);

//=========================================================================
// *_ascii (valid for letters; documented behavior otherwise)
//=========================================================================

template <typename C>
constexpr int unchecked_scenario()
{
    for (int l = 'a'; l <= 'z'; ++l)
    {
        const int up = l - ('a' - 'A');

        VX_TEST_CHK(1, str::ascii::to_lower(ch<C>(l)) == ch<C>(l));
        VX_TEST_CHK(2, str::ascii::to_lower(ch<C>(up)) == ch<C>(l));
        VX_TEST_CHK(3, str::ascii::to_upper(ch<C>(l)) == ch<C>(up));
        VX_TEST_CHK(4, str::ascii::to_upper(ch<C>(up)) == ch<C>(up));
        VX_TEST_CHK(5, str::ascii::case_compare(ch<C>(l), ch<C>(up)) == 0);
    }

    // agrees with the checked versions on every pair of letters
    for (int a = 'A'; a <= 'z'; ++a)
    {
        if (a > 'Z' && a < 'a')
        {
            continue;
        }
        VX_TEST_CHK(6, str::ascii::to_lower(ch<C>(a)) == str::to_lower(ch<C>(a)));
        VX_TEST_CHK(7, str::ascii::to_upper(ch<C>(a)) == str::to_upper(ch<C>(a)));

        for (int b = 'A'; b <= 'z'; ++b)
        {
            if (b > 'Z' && b < 'a')
            {
                continue;
            }
            VX_TEST_CHK(8, str::ascii::case_compare(ch<C>(a), ch<C>(b)) == str::case_compare(ch<C>(a), ch<C>(b)));
        }
    }

    // the documented non-letter behavior: these pin the contract so a change is noticed
    VX_TEST_CHK(10, str::ascii::to_lower(ch<C>('@')) == ch<C>('`'));
    VX_TEST_CHK(11, str::ascii::to_upper(ch<C>('`')) == ch<C>('@'));
    VX_TEST_CHK(12, str::ascii::to_upper(ch<C>(' ')) == C{});
    VX_TEST_CHK(13, str::ascii::case_compare(ch<C>('@'), ch<C>('`')) == 0);
    VX_TEST_CHK(14, str::case_compare(ch<C>('@'), ch<C>('`')) < 0); // the checked one gets it right
    return 0;
}

static_assert((unchecked_scenario<char>() == 0),
    "Static check failed: "
    "unchecked_scenario<char>() == 0");
static_assert((unchecked_scenario<wchar_t>() == 0),
    "Static check failed: "
    "unchecked_scenario<wchar_t>() == 0");
static_assert((unchecked_scenario<char16_t>() == 0),
    "Static check failed: "
    "unchecked_scenario<char16_t>() == 0");
static_assert((unchecked_scenario<char32_t>() == 0),
    "Static check failed: "
    "unchecked_scenario<char32_t>() == 0");

//=========================================================================
// compare / case_compare
//=========================================================================

template <typename C>
constexpr int compare_scenario()
{
    VX_TEST_CHK(1, str::compare(ch<C>('a'), ch<C>('b')) == -1);
    VX_TEST_CHK(2, str::compare(ch<C>('b'), ch<C>('a')) == 1);
    VX_TEST_CHK(3, str::compare(ch<C>('a'), ch<C>('a')) == 0);
    VX_TEST_CHK(4, str::compare(C{}, C{}) == 0);
    VX_TEST_CHK(5, str::compare(C{}, ch<C>('a')) == -1);

    // exactly -1, 0, 1 (not just the sign), across the ASCII range
    for (int i = 0; i < 127; ++i)
    {
        VX_TEST_CHK(6, str::compare(ch<C>(i), ch<C>(i + 1)) == -1);
        VX_TEST_CHK(7, str::compare(ch<C>(i + 1), ch<C>(i)) == 1);
        VX_TEST_CHK(8, str::compare(ch<C>(i), ch<C>(i)) == 0);
    }

    // the largest positive value of the type vs 1
    const C high = static_cast<C>(sizeof(C) >= 4 ? 0x7FFFFFFF : sizeof(C) == 2 ? 0x7FFF
                                                                               : 0x7F);
    VX_TEST_CHK(9, str::compare(high, ch<C>(1)) == 1);
    VX_TEST_CHK(10, str::compare(ch<C>(1), high) == -1);
    VX_TEST_CHK(11, str::compare(high, high) == 0);

    // values that differ only above the low byte (wide types)
    if (sizeof(C) >= 2)
    {
        VX_TEST_CHK(12, str::compare(ch<C>(0x0141), ch<C>(0x0041)) == 1);
        VX_TEST_CHK(13, str::compare(ch<C>(0x0100), C{}) == 1);
    }
    return 0;
}

template <typename C>
constexpr int case_compare_scenario()
{
    VX_TEST_CHK(1, str::case_compare(ch<C>('a'), ch<C>('A')) == 0);
    VX_TEST_CHK(2, str::case_compare(ch<C>('A'), ch<C>('a')) == 0);
    VX_TEST_CHK(3, str::case_compare(ch<C>('a'), ch<C>('b')) == -1);
    VX_TEST_CHK(4, str::case_compare(ch<C>('B'), ch<C>('a')) == 1);
    VX_TEST_CHK(5, str::case_compare(ch<C>('A'), ch<C>('b')) == -1);
    VX_TEST_CHK(6, str::case_compare(ch<C>('Z'), ch<C>('a')) == 1);
    VX_TEST_CHK(7, str::case_compare(ch<C>('z'), ch<C>('Z')) == 0);

    // folding happens before comparing: '_' (0x5F) sorts before 'a' after folding,
    // but between 'Z' and 'a' unfolded
    VX_TEST_CHK(8, str::case_compare(ch<C>('_'), ch<C>('A')) == -1);
    VX_TEST_CHK(9, str::compare(ch<C>('_'), ch<C>('A')) == 1);

    // against the reference over a set of pivots
    const int pivots[] = { 0, 1, '0', '9', '@', 'A', 'M', 'Z', '[', '`', 'a', 'm', 'z', '{', 126, 127 };
    for (const int a : pivots)
    {
        for (const int b : pivots)
        {
            const int expected = r_cmp(r_to_lower(static_cast<unsigned long long>(a)), r_to_lower(static_cast<unsigned long long>(b)));
            VX_TEST_CHK(10, str::case_compare(ch<C>(a), ch<C>(b)) == expected);
        }
    }

    // every value (including wide ones) vs 'a' and 'A'
    for (size_t i = 0; i < k_value_count; ++i)
    {
        const C c = value_at<C>(i);
        const int tag = 1000 * (static_cast<int>(i) + 1);
        const int expected = r_cmp(r_to_lower(uval(c)), 97);

        VX_TEST_CHK(tag + 11, str::case_compare(c, ch<C>('a')) == expected);
        VX_TEST_CHK(tag + 12, str::case_compare(c, ch<C>('A')) == expected);
        VX_TEST_CHK(tag + 13, str::case_compare(ch<C>('a'), c) == -expected);
        VX_TEST_CHK(tag + 14, str::case_compare(c, c) == 0);
    }
    return 0;
}

VX_TEST_STATIC_ALL(compare_scenario);
VX_TEST_STATIC_ALL(case_compare_scenario);

// Full 128 x 128 grid. Runtime only: too many steps for a constexpr evaluation.
template <typename C>
int full_case_compare_grid()
{
    for (int a = 0; a < 128; ++a)
    {
        for (int b = 0; b < 128; ++b)
        {
            const int expected = r_cmp(r_to_lower(static_cast<unsigned long long>(a)), r_to_lower(static_cast<unsigned long long>(b)));
            if (str::case_compare(ch<C>(a), ch<C>(b)) != expected)
            {
                VX_MESSAGE("  case_compare mismatch for a=%d b=%d", a, b);
                return 1;
            }
        }
    }
    return 0;
}

} // namespace

//=========================================================================
// tests
//=========================================================================

VX_TEST_CASE(str_char_signatures)
{
    VX_TEST_RUN_ALL(signatures_scenario);
}

VX_TEST_CASE(str_char_classify)
{
    VX_SECTION("against the reference model");
    VX_TEST_RUN_ALL(classify_scenario);

    VX_SECTION("relations between predicates");
    VX_TEST_RUN_ALL(relations_scenario);

    VX_SECTION("boundary spot checks");
    VX_TEST_RUN_ALL(spot_scenario);
}

VX_TEST_CASE(str_char_convert)
{
    VX_SECTION("to_lower / to_upper");
    VX_TEST_RUN_ALL(convert_scenario);

    VX_SECTION("ascii variants");
    VX_TEST_RUN_ALL(unchecked_scenario);
}

VX_TEST_CASE(str_char_compare)
{
    VX_SECTION("compare");
    VX_TEST_RUN_ALL(compare_scenario);

    VX_SECTION("case_compare");
    VX_TEST_RUN_ALL(case_compare_scenario);

    VX_SECTION("case_compare, every ASCII pair");
    VX_CHECK(full_case_compare_grid<char>() == 0);
    VX_CHECK(full_case_compare_grid<wchar_t>() == 0);
    VX_CHECK(full_case_compare_grid<char16_t>() == 0);
    VX_CHECK(full_case_compare_grid<char32_t>() == 0);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
