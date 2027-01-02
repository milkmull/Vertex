#pragma once

#include <list>
#include <string>

#include "vertex_test/base/string/test_common.hpp"

namespace vx {
namespace test {

// Every function that takes a range, compared with std::string. The range comes from a
// pointer, our iterators, or a list, and from the string itself.
template <typename S, typename IT>
static void check_range_functions(const char* text, IT first, IT last)
{
    const std::string in(first, last);
    const std::string base(text);
    const auto same = [](const S& s, const std::string& expected)
    { return std::string(s.data(), s.size()) == expected && s.data()[s.size()] == '\0'; };
    VX_CHECK(same(S(first, last), in));

    S s(text);
    VX_CHECK(s.assign(first, last));
    VX_CHECK(same(s, in));

    s = S(text);
    VX_CHECK(s.append(first, last));
    VX_CHECK(same(s, base + in));

    for (size_t off = 0; off <= base.size(); ++off)
    {
        const auto at = static_cast<ptrdiff_t>(off);

        s = S(text);
        VX_CHECK(s.insert(off, first, last));
        VX_CHECK(same(s, std::string(base).insert(off, in)));

        s = S(text);
        const auto it = s.insert(s.cbegin() + at, first, last);
        VX_CHECK(it - s.begin() == at);
        VX_CHECK(same(s, std::string(base).insert(off, in)));

        for (size_t n = 0; off + n <= base.size(); ++n)
        {
            s = S(text);
            VX_CHECK(s.replace(off, n, first, last));
            VX_CHECK(same(s, std::string(base).replace(off, n, in)));

            s = S(text);
            VX_CHECK(s.replace(s.cbegin() + at, s.cbegin() + at + static_cast<ptrdiff_t>(n), first, last));
            VX_CHECK(same(s, std::string(base).replace(off, n, in)));
        }
    }
}

template <typename S>
static void check_ranges()
{
    for (const char* text : { "", "abcd", "a longer text than before" })
    {
        for (const char* source : { "", "x", "xyz", "the source is longer" })
        {
            const std::string in(source);
            const S own(source);
            S own_mutable(source);
            const std::list<char> list(in.begin(), in.end());

            check_range_functions<S>(text, in.data(), in.data() + in.size());
            check_range_functions<S>(text, own_mutable.data(), own_mutable.data() + in.size());
            check_range_functions<S>(text, own.begin(), own.end());
            check_range_functions<S>(text, own_mutable.begin(), own_mutable.end());
            check_range_functions<S>(text, own.rbegin(), own.rend());
            check_range_functions<S>(text, in.begin(), in.end());
            check_range_functions<S>(text, list.begin(), list.end());
        }
    }

    // from the string itself
    const std::string base("abcdefgh");
    for (size_t i = 0; i <= base.size(); ++i)
    {
        for (size_t n = 0; i + n <= base.size(); ++n)
        {
            const auto a = static_cast<ptrdiff_t>(i);
            const auto b = static_cast<ptrdiff_t>(i + n);
            const std::string part = base.substr(i, n);

            for (size_t off = 0; off <= base.size(); ++off)
            {
                const std::string inserted = std::string(base).insert(off, part);
                const std::string replaced = std::string(base).replace(off, 2, part);

                S s("abcdefgh");
                VX_CHECK(s.insert(off, s.data() + a, s.data() + b));
                VX_CHECK(std::string(s.data(), s.size()) == inserted);

                s = S("abcdefgh");
                VX_CHECK(s.insert(off, s.begin() + a, s.begin() + b));
                VX_CHECK(std::string(s.data(), s.size()) == inserted);

                s = S("abcdefgh");
                VX_CHECK(s.replace(off, 2, s.data() + a, s.data() + b));
                VX_CHECK(std::string(s.data(), s.size()) == replaced);

                s = S("abcdefgh");
                VX_CHECK(s.replace(off, 2, s.begin() + a, s.begin() + b));
                VX_CHECK(std::string(s.data(), s.size()) == replaced);
            }

            S s("abcdefgh");
            VX_CHECK(s.append(s.data() + a, s.data() + b));
            VX_CHECK(std::string(s.data(), s.size()) == base + part);

            s = S("abcdefgh");
            VX_CHECK(s.assign(s.data() + a, s.data() + b));
            VX_CHECK(std::string(s.data(), s.size()) == part);
        }
    }
}

} // namespace test
} // namespace vx
