#pragma once

#include <string>

#include "vertex/config/feature_detection.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/string/char_traits.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex_test/test.hpp"

namespace vx {
namespace test {

// Widens a narrow literal (embedded nulls kept) to any character type.
template <typename C, size_t N>
std::basic_string<C> widen(const char (&s)[N])
{
    std::basic_string<C> r;
    for (size_t i = 0; i + 1 < N; ++i)
    {
        r.push_back(static_cast<C>(static_cast<unsigned char>(s[i])));
    }
    return r;
}

// Every string over `alphabet` with length [0, max_len].
template <typename C>
std::basic_string<C> nth_string(size_t n, const std::basic_string<C>& alphabet)
{
    // bijective base-k numbering: 0 is "", then all of length 1, 2, ...
    std::basic_string<C> r;
    while (n != 0)
    {
        --n;
        r.push_back(alphabet[n % alphabet.size()]);
        n /= alphabet.size();
    }
    return r;
}

// Case-insensitive traits, to prove the traits parameter is honored.
struct nocase_traits : str::char_traits<char>
{
    static constexpr bool eq(char a, char b) noexcept { return str::to_lower(a) == str::to_lower(b); }
    static constexpr bool lt(char a, char b) noexcept { return str::to_lower(a) < str::to_lower(b); }

    static constexpr int compare(const char* a, const char* b, size_t n) noexcept
    {
        for (size_t i = 0; i < n; ++i)
        {
            if (!eq(a[i], b[i]))
            {
                return lt(a[i], b[i]) ? -1 : 1;
            }
        }
        return 0;
    }
};

// Fixed capacity of 4; resize() reports failure with an err::code.
struct small_string
{
    using value_type = char;
    using traits_type = str::char_traits<char>;

    char buf[5]{};
    size_t len = 0;

    const char* data() const noexcept { return buf; }
    char* data() noexcept { return buf; }
    size_t size() const noexcept { return len; }
    char& operator[](size_t i) noexcept { return buf[i]; }

    err::code resize(size_t n) noexcept
    {
        if (n > 4)
        {
            return err::out_of_memory;
        }
        len = n;
        return err::none;
    }
};

} // namespace test
} // namespace vx

#if VX_HAVE_STD_CHAR8_T
    #define VX_TEST_CHAR8(fn) fn<char8_t>();
#else
    #define VX_TEST_CHAR8(fn)
#endif

#define VX_TEST_FOR_ALL_CHARS(fn) \
    do \
    { \
        VX_SECTION("char"); \
        fn<char>(); \
        VX_SECTION("wchar_t"); \
        fn<wchar_t>(); \
        VX_SECTION("char16_t"); \
        fn<char16_t>(); \
        VX_SECTION("char32_t"); \
        fn<char32_t>(); \
        VX_TEST_CHAR8(fn) \
    } while (0)
