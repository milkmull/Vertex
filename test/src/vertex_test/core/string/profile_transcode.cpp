// Speed of transcode_size, transcode and string_cast. Build in Release.
//
//     loop  decode and encode one character after the other, with no limit on the output
//     vx    vx::str
//
// "result" is string_cast to a std string and to a vx string. The vx string doesn't fill
// the new characters first. "cast" makes std strings.
//
// The texts have the mix of lengths that real text has. They are long because the branch
// predictor learns short ones by heart. "short" is the opposite: many strings of 12
// characters, where the cost of getting started matters.

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vertex/config/attributes.hpp"
#include "vertex/core/string/string.hpp"
#include "vertex/core/string/string_cast.hpp"
#include "vertex/core/string/transcode.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;
using vx::utf::code_point;

//=============================================================================
// text
//=============================================================================

constexpr size_t CHARS = 128 * 1024;

uint32_t next_random(uint32_t& s)
{
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

struct text
{
    std::string name;
    size_t pieces; // the text is converted in this many equal parts
    std::u32string s;
};

// percent of the characters that take 1, 2, 3 and 4 bytes in utf8, and how many are broken
text make_text(const std::string& name, size_t pieces, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t broken = 0)
{
    text t;
    t.name = name;
    t.pieces = pieces;
    uint32_t s = 0x9E3779B9u;

    for (size_t i = 0; i < CHARS; ++i)
    {
        const uint32_t r = next_random(s) % 100;
        const uint32_t x = next_random(s);
        code_point c = r < p1 ? 0x20 + x % 0x5F : r < p1 + p2 ? 0x80 + x % 0x780
            : r < p1 + p2 + p3                                ? 0x4E00 + x % 0x5000
                                                              : 0x1F300 + x % 0x300;
        if (next_random(s) % 100 < broken)
        {
            c = 0xD800;
        }
        t.s.push_back(static_cast<char32_t>(c));
    }

    return t;
}

// the parts of the text in one encoding. A broken character stays broken.
template <typename C>
std::vector<std::basic_string<C>> encode_text(const text& t)
{
    const size_t n = t.s.size() / t.pieces;
    std::vector<std::basic_string<C>> r(t.pieces);

    for (size_t i = 0; i < n * t.pieces; ++i)
    {
        C b[4];
        const C bad = static_cast<C>(sizeof(C) == 1 ? 0xFF : 0xD800);
        const C* const end = vx::utf::utf_traits<C>::encode(static_cast<code_point>(t.s[i]), b, bad);
        r[i / n].append(b, static_cast<size_t>(end - b));
    }

    return r;
}

//=============================================================================
// kernels
//=============================================================================

// Every loop is its own function, so that they do not change what gets inlined in others.

template <typename To, typename From>
VX_NO_INLINE size_t loop_size(const From* p, const From* last)
{
    size_t n = 0;
    while (p != last)
    {
        code_point c;
        p = vx::utf::utf_traits<From>::decode(p, last, c);
        n += vx::utf::is_valid_codepoint(c) ? vx::utf::utf_traits<To>::width(c) : 1;
    }
    return n;
}

template <typename To, typename From>
VX_NO_INLINE To* loop_transcode(const From* p, const From* last, To* out)
{
    while (p != last)
    {
        code_point c;
        p = vx::utf::utf_traits<From>::decode(p, last, c);
        out = vx::utf::utf_traits<To>::encode(c, out, To('?'));
    }
    return out;
}

template <typename To, typename From>
VX_NO_INLINE size_t vx_size(const From* p, size_t n)
{
    return vx::str::transcode_size<To>(p, n);
}

template <typename To, typename From>
VX_NO_INLINE To* vx_transcode(const From* p, size_t n, To* out, size_t size)
{
    return vx::str::transcode(p, n, out, size).dst_end;
}

template <typename To, typename From>
VX_NO_INLINE std::basic_string<To> loop_cast(const std::basic_string<From>& s)
{
    const From* const last = s.data() + s.size();
    std::basic_string<To> r;
    r.resize(loop_size<To>(s.data(), last));
    loop_transcode(s.data(), last, &r[0]);
    return r;
}

template <typename To, typename From>
VX_NO_INLINE std::basic_string<To> vx_cast(const std::basic_string<From>& s)
{
    return vx::str::string_cast<std::basic_string<To>>(s).value();
}

template <typename To>
using vx_string = vx::str::basic_string<To, vx::mem::default_allocator<To>>;

template <typename To, typename From>
VX_NO_INLINE vx_string<To> vx_string_cast(const std::basic_string<From>& s)
{
    return vx::str::string_cast<vx_string<To>>(s).value();
}

//=============================================================================

template <typename From, typename To>
bool profile(vx::test::profiler& prof, const std::string& pair, const text& t)
{
    const std::vector<std::basic_string<From>> in = encode_text<From>(t);
    std::vector<To> out(CHARS * 4 + 4096);
    const std::string name = pair + ", " + t.name;
    constexpr size_t n = 5;

    for (const auto& s : in)
    {
        const std::basic_string<To> expected = loop_cast<To>(s);
        const vx_string<To> result = vx_string_cast<To>(s);
        if (expected != vx_cast<To>(s) || expected.compare(0, expected.npos, result.data(), result.size()) != 0 || loop_size<To>(s.data(), s.data() + s.size()) != vx_size<To>(s.data(), s.size()))
        {
            std::cerr << "loop and vx disagree on: " << name << '\n';
            return false;
        }
    }

    // half a page away from the input, see profile_utf.cpp
    const uintptr_t distance = reinterpret_cast<uintptr_t>(in[0].data()) + 2048 - reinterpret_cast<uintptr_t>(out.data());
    To* const dst = out.data() + (distance % 4096) / sizeof(To);

    const auto all = [&](auto fn)
    {
        return [&in, fn](size_t)
        {
            size_t sum = 0;
            for (const auto& s : in)
            {
                sum += fn(s);
            }
            return sum;
        };
    };

    using string = std::basic_string<From>;

    prof.compare(name + ", size", n,
        "loop", all([](const string& s)
                    { return loop_size<To>(s.data(), s.data() + s.size()); }),
        "vx", all([](const string& s)
                  { return vx_size<To>(s.data(), s.size()); }));

    prof.compare(name + ", convert", n,
        "loop", all([dst](const string& s)
                    { return static_cast<size_t>(loop_transcode(s.data(), s.data() + s.size(), dst) - dst); }),
        "vx", all([dst](const string& s)
                  { return static_cast<size_t>(vx_transcode(s.data(), s.size(), dst, CHARS * 4) - dst); }));

    prof.compare(name + ", cast", n,
        "loop", all([](const string& s)
                    { return loop_cast<To>(s).size(); }),
        "vx", all([](const string& s)
                  { return vx_cast<To>(s).size(); }));

    prof.compare(name + ", result", n,
        "std", all([](const string& s)
                   { return vx_cast<To>(s).size(); }),
        "vx", all([](const string& s)
                  { return vx_string_cast<To>(s).size(); }));

    return true;
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_transcode.csv"))
    {
        std::cerr << "could not open profile_transcode.csv\n";
        return 1;
    }

    const text texts[] = {
        make_text("ascii", 1, 100, 0, 0),
        make_text("short", CHARS / 12, 100, 0, 0),
        make_text("french", 1, 92, 8, 0),
        make_text("russian", 1, 18, 82, 0),
        make_text("chinese", 1, 15, 0, 85),
        make_text("emoji", 1, 97, 0, 0),
        make_text("broken", 1, 92, 4, 2, 5),
    };

    for (const text& t : texts)
    {
        if (!profile<char, char16_t>(prof, "8 to 16", t) ||
            !profile<char16_t, char>(prof, "16 to 8", t) ||
            !profile<char, char32_t>(prof, "8 to 32", t) ||
            !profile<char32_t, char>(prof, "32 to 8", t))
        {
            return 1;
        }
    }

    prof.summary();
    std::cout << "Each text is " << CHARS << " characters.\n";
    return 0;
}
