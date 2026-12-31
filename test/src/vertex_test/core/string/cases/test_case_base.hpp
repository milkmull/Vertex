#pragma once

#include <string>
#include <vector>

#include "vertex_test/core/string/test_common.hpp"

namespace vx {
namespace test {

// A literal that remembers its length, so cases may contain nulls.
struct lit
{
    const char* data;
    size_t size;

    template <size_t N>
    constexpr lit(const char (&s)[N]) noexcept
        : data(s), size(N - 1)
    {}

    bool has_null() const noexcept
    {
        for (size_t i = 0; i < size; ++i)
        {
            if (data[i] == '\0')
            {
                return true;
            }
        }
        return false;
    }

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

// Copies into an exactly sized, unterminated buffer so that a sanitizer can
// catch reads past the end.
template <typename C>
std::vector<C> exact(const std::basic_string<C>& s)
{
    return std::vector<C>(s.begin(), s.end());
}

} // namespace test
} // namespace vx

// Reports the table index of a failing case. cond is evaluated once.
#define VX_CHECK_CASE(cond, i) \
    do \
    { \
        const bool case_passed = (cond); \
        if (!case_passed) \
        { \
            VX_MESSAGE("  case %d: %s", static_cast<int>(i), #cond); \
        } \
        VX_CHECK(case_passed); \
    } while (0)
