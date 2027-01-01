#pragma once

// Shared by the format and scan tests.
//
// Every case is one line, written with narrow literals, and runs for whichever
// character type the test is instantiated with. A failure prints the line of the
// case, its strings, and both results.
//
// Format strings and inputs are copied to heap blocks of exactly their size, with
// no terminator, so that AddressSanitizer catches reads past the end.

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <vector>

#include "vertex/config/feature_detection.hpp"
#include "vertex/core/string/string_view.hpp"
#include "vertex_test/core/string/test_common.hpp"
#include "vertex_test/test.hpp"

// The line of the caller, when used as a default argument.
#if VX_HAS_BUILTIN(__builtin_LINE) || (defined(__GNUC__) && !defined(__clang__)) || \
    (defined(_MSC_VER) && !defined(__clang__) && (_MSC_VER >= 1926))
    #define CASE_LINE __builtin_LINE()
#else
    #define CASE_LINE 0
#endif

namespace vx {
namespace test {

// A literal and the line it was written on. Embedded nulls are kept.
struct text
{
    const char* data;
    size_t size;
    int line;

    template <size_t N>
    constexpr text(const char (&s)[N], int line_ = CASE_LINE) noexcept
        : data(s), size(N - 1), line(line_)
    {}

    template <typename C>
    std::basic_string<C> as() const
    {
        std::basic_string<C> r;
        for (size_t i = 0; i < size; ++i)
        {
            r.push_back(static_cast<C>(static_cast<unsigned char>(data[i])));
        }
        return r;
    }
};

// An exactly sized, unterminated copy.
template <typename C>
class exact_copy
{
public:

    explicit exact_copy(const std::basic_string<C>& s)
        : m_data(new C[s.size()]), m_size(s.size())
    {
        std::char_traits<C>::copy(m_data.get(), s.data(), m_size);
    }

    const C* data() const
    {
        return m_data.get();
    }

    size_t size() const
    {
        return m_size;
    }

private:

    std::unique_ptr<C[]> m_data;
    size_t m_size;
};

// Printable ascii as it is, everything else as \{hex}. Long strings are shortened.
template <typename C>
std::string show(const C* s, size_t size)
{
    std::string r = "\"";
    for (size_t i = 0; i < size; ++i)
    {
        if (size > 100 && i == 50)
        {
            r += "...";
            i = size - 30;
        }

        const auto u = static_cast<uint32_t>(static_cast<typename std::make_unsigned<C>::type>(s[i]));
        if (u >= 0x20 && u < 0x7F)
        {
            r += static_cast<char>(u);
        }
        else
        {
            char tmp[16];
            std::snprintf(tmp, sizeof(tmp), "\\{%x}", static_cast<unsigned>(u));
            r += tmp;
        }
    }
    return r + "\"" + (size > 100 ? " (" + std::to_string(size) + " chars)" : "");
}

template <typename S>
std::string show(const S& s)
{
    return show(s.data(), s.size());
}

// The file with the cases. Each test defines it as __FILE__.
extern const char* const case_file;

inline void report(int line, const std::string& what, const std::string& expected, const std::string& got)
{
    const std::string msg = what + "\n    expected: " + expected + "\n    got:      " + got;
    detail::check_failed(case_file, line, msg.c_str());
}

// Used by the custom formatter and the custom scanner.
struct point
{
    int x;
    int y;
};

inline bool operator==(const point& a, const point& b) noexcept
{
    return a.x == b.x && a.y == b.y;
}

inline void* ptr(uintptr_t address) noexcept
{
    return reinterpret_cast<void*>(address);
}

} // namespace test
} // namespace vx
