// Speed of searching in strings. Build in Release.
//
//     std   std::basic_string_view
//     vx    vx::str
//
// In a text of 4096 characters, and "short": 1000 calls in texts of 0 to 31 characters. An
// argument runs only the cases with that text in their name:
//
//     test_core_profile_search rfind

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

#include "vertex/config/attributes.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;
namespace str = vx::str;

vx::test::profiler prof;
std::string filter;

// its own function, so that the cases don't change what gets inlined in each other
template <typename Fn>
VX_NO_INLINE void once(Fn& fn)
{
    fn();
}

// calls fn with sizes, and keeps the results
template <typename Fn>
void run(const std::string& name, const char* label, bool is_short, size_t length, Fn fn)
{
    auto loop = [&]
    {
        if (is_short)
        {
            for (size_t i = 0; i < 1000; ++i)
            {
                do_not_optimize(fn(i * 7 % 32));
            }
        }
        else
        {
            do_not_optimize(fn(length));
        }
    };

    prof.run(name + " [" + label + "]", is_short ? 20 : 300, [&](size_t)
        { once(loop); });
}

// not a constant, which the compiler could use
volatile size_t length_of_text = 4096;

template <typename C>
std::basic_string<C> widen(const char* s)
{
    std::basic_string<C> r;
    for (; *s; ++s)
    {
        r.push_back(static_cast<C>(*s));
    }
    return r;
}

template <typename C>
void profile(const std::string& type)
{
    using view = std::basic_string_view<C>;
    const size_t length = length_of_text;

    // words with the letters a to p
    std::basic_string<C> text;
    uint32_t r = 0x9E3779B9u;
    while (text.size() < length)
    {
        r ^= r << 13;
        r ^= r >> 17;
        r ^= r << 5;
        text.push_back(static_cast<C>(r % 6 == 0 ? ' ' : 'a' + (r >> 8) % 16));
    }

    const std::basic_string<C> same = text;
    const C* const t = text.data();

    const auto missing = static_cast<C>('z');
    const std::basic_string<C> word = widen<C>("abcz");             // starts often, never there
    const std::basic_string<C> ending = widen<C>("zabc");           // never starts
    const std::basic_string<C> set = widen<C>("xyz.,");             // none of them
    const std::basic_string<C> all = widen<C>(" ponmlkjihgfedcba"); // all of them

    for (const bool is_short : { false, true })
    {
        const auto compare = [&](const char* function, auto a, auto b)
        {
            const std::string name = std::string(is_short ? "short " : "") + function + ", " + type;
            if (name.find(filter) != std::string::npos)
            {
                run(name, "std", is_short, length, a);
                run(name, "vx", is_short, length, b);
            }
        };

        compare("find char", [&](size_t n)
            { return view(t, n).find(missing); }, [&](size_t n)
            { return str::find(t, n, missing); });
        compare("find abcz", [&](size_t n)
            { return view(t, n).find(word); }, [&](size_t n)
            { return str::find(t, n, word.data(), word.size()); });
        compare("find zabc", [&](size_t n)
            { return view(t, n).find(ending); }, [&](size_t n)
            { return str::find(t, n, ending.data(), ending.size()); });
        compare("rfind char", [&](size_t n)
            { return view(t, n).rfind(missing); }, [&](size_t n)
            { return str::rfind(t, n, missing); });
        compare("rfind abcz", [&](size_t n)
            { return view(t, n).rfind(word); }, [&](size_t n)
            { return str::rfind(t, n, word.data(), word.size()); });
        compare("find_first_of", [&](size_t n)
            { return view(t, n).find_first_of(set); }, [&](size_t n)
            { return str::find_first_of(t, n, set.data(), set.size()); });
        compare("find_last_of", [&](size_t n)
            { return view(t, n).find_last_of(set); }, [&](size_t n)
            { return str::find_last_of(t, n, set.data(), set.size()); });
        compare("find_first_not_of", [&](size_t n)
            { return view(t, n).find_first_not_of(all); }, [&](size_t n)
            { return str::find_first_not_of(t, n, all.data(), all.size()); });
        compare("find_last_not_of", [&](size_t n)
            { return view(t, n).find_last_not_of(all); }, [&](size_t n)
            { return str::find_last_not_of(t, n, all.data(), all.size()); });
        compare("equal", [&](size_t n)
            { return view(t, n) == view(same.data(), n); }, [&](size_t n)
            { return str::equal(t, n, same.data(), n); });
        compare("compare", [&](size_t n)
            { return view(t, n).compare(view(same.data(), n)); }, [&](size_t n)
            { return str::compare(t, n, same.data(), n); });
    }
}

} // namespace

int main(int argc, char** argv)
{
    filter = argc > 1 ? argv[1] : "";

    if (!prof.start("profile_search.csv"))
    {
        std::cerr << "could not open profile_search.csv\n";
        return 1;
    }

    profile<char>("char");
    profile<wchar_t>("wchar_t");
    profile<char16_t>("char16_t");

    prof.summary();
    return 0;
}
