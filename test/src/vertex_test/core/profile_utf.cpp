// Speed of vx::utf decode and encode. Build in Release.
//
// Compares them with a hand-written version for plain pointers that does the same checks
// and consumes the same units:
//
//     ref  one straight branch per length, nothing shared
//     vx   vx::utf::utf_traits
//
// on text where every character has the same length, on text with the mix of lengths that
// real text has, on a random mix, and on broken input.
//
// The texts with mixed lengths are long on purpose. The branch predictor learns a few
// thousand random lengths by heart when they repeat, and the result then depends on how well
// it did that and not on the code.

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "vertex/config/attributes.hpp"
#include "vertex/core/utf.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;
using vx::utf::code_point;
using vx::utf::invalid_code_point;

using u8 = vx::utf::utf_traits<char>;
using u16 = vx::utf::utf_traits<char16_t>;

//=============================================================================
// reference
//=============================================================================

namespace ref {

inline bool is_cont(const char* p, const char* last)
{
    return p != last && (static_cast<unsigned char>(*p) & 0xC0) == 0x80;
}

inline code_point bits(const char* p)
{
    return static_cast<unsigned char>(*p) & 0x3Fu;
}

inline const char* decode(const char* p, const char* last, code_point& c)
{
    const code_point b0 = static_cast<unsigned char>(*p++);

    if (b0 < 0x80)
    {
        c = b0;
        return p;
    }

    c = invalid_code_point;

    if (b0 < 0xC0 || b0 > 0xF7 || !is_cont(p, last))
    {
        return p;
    }

    const code_point b1 = bits(p++);

    if (b0 < 0xE0)
    {
        const code_point r = ((b0 & 0x1F) << 6) | b1;
        c = r >= 0x80 ? r : invalid_code_point;
        return p;
    }

    if (!is_cont(p, last))
    {
        return p;
    }

    const code_point b2 = bits(p++);

    if (b0 < 0xF0)
    {
        const code_point r = ((b0 & 0x0F) << 12) | (b1 << 6) | b2;
        c = (r >= 0x800 && (r - 0xD800) >= 0x800) ? r : invalid_code_point;
        return p;
    }

    if (!is_cont(p, last))
    {
        return p;
    }

    const code_point b3 = bits(p++);
    const code_point r = ((b0 & 0x07) << 18) | (b1 << 12) | (b2 << 6) | b3;
    c = (r - 0x10000) < 0x100000 ? r : invalid_code_point;
    return p;
}

inline const char16_t* decode(const char16_t* p, const char16_t* last, code_point& c)
{
    const code_point w1 = *p++;

    if ((w1 - 0xD800) >= 0x800)
    {
        c = w1;
        return p;
    }

    c = invalid_code_point;
    if (w1 < 0xDC00 && p != last && (*p & 0xFC00) == 0xDC00)
    {
        c = (((w1 & 0x3FF) << 10) | (*p++ & 0x3FFu)) + 0x10000;
    }
    return p;
}

inline char* encode(code_point c, char* out)
{
    if (c < 0x80)
    {
        *out = static_cast<char>(c);
        return out + 1;
    }

    if (c < 0x800)
    {
        out[0] = static_cast<char>(0xC0 | (c >> 6));
        out[1] = static_cast<char>(0x80 | (c & 0x3F));
        return out + 2;
    }

    if (c < 0x10000)
    {
        if ((c - 0xD800) < 0x800)
        {
            *out = '?';
            return out + 1;
        }

        out[0] = static_cast<char>(0xE0 | (c >> 12));
        out[1] = static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        out[2] = static_cast<char>(0x80 | (c & 0x3F));
        return out + 3;
    }

    if (c > 0x10FFFF)
    {
        *out = '?';
        return out + 1;
    }

    out[0] = static_cast<char>(0xF0 | (c >> 18));
    out[1] = static_cast<char>(0x80 | ((c >> 12) & 0x3F));
    out[2] = static_cast<char>(0x80 | ((c >> 6) & 0x3F));
    out[3] = static_cast<char>(0x80 | (c & 0x3F));
    return out + 4;
}

inline char16_t* encode(code_point c, char16_t* out)
{
    if (c < 0x10000)
    {
        *out = (c - 0xD800) < 0x800 ? u'?' : static_cast<char16_t>(c);
        return out + 1;
    }

    if (c > 0x10FFFF)
    {
        *out = u'?';
        return out + 1;
    }

    c -= 0x10000;
    const code_point w1 = 0xD800 | (c >> 10);
    const code_point w2 = 0xDC00 | (c & 0x3FF);
    out[0] = static_cast<char16_t>(w1);
    out[1] = static_cast<char16_t>(w2);
    return out + 2;
}

} // namespace ref

//=============================================================================
// text
//=============================================================================

constexpr size_t CHARS = 4096;             // all the same length
constexpr size_t CHARS_MIXED = 256 * 1024; // anything else

struct text
{
    std::string name;
    std::vector<code_point> points;
    std::string s8;
    std::u16string s16;
};

uint32_t next_random(uint32_t& s)
{
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

code_point pick(uint32_t& s, int width)
{
    switch (width)
    {
        case 1: return 0x20 + next_random(s) % 0x5F;
        case 2: return 0x80 + next_random(s) % 0x780;
        case 3: return 0x4E00 + next_random(s) % 0x5000;  // cjk
        default: return 0x1F300 + next_random(s) % 0x300; // emoji
    }
}

// percent of the characters that take 1, 2, 3 and 4 bytes in utf8
text make_text(const std::string& name, size_t count, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4)
{
    (void)p4; // the rest
    text t;
    t.name = name;
    uint32_t s = 0x9E3779B9u;

    for (size_t i = 0; i < count; ++i)
    {
        const uint32_t r = next_random(s) % 100;
        const code_point c = pick(s, r < p1 ? 1 : r < p1 + p2 ? 2
                : r < p1 + p2 + p3                            ? 3
                                                              : 4);
        char b8[4];
        char16_t b16[2];
        t.points.push_back(c);
        t.s8.append(b8, ref::encode(c, b8));
        t.s16.append(b16, ref::encode(c, b16));
    }

    return t;
}

// the mix, with 1 unit in 8 replaced by a random one
text make_broken()
{
    text t = make_text("broken", CHARS_MIXED, 25, 25, 25, 25);
    uint32_t s = 0x1234567u;

    for (char& c : t.s8)
    {
        if (next_random(s) % 8 == 0)
        {
            c = static_cast<char>(next_random(s));
        }
    }

    for (char16_t& c : t.s16)
    {
        if (next_random(s) % 8 == 0)
        {
            c = static_cast<char16_t>(0xD800 + next_random(s) % 0x800);
        }
    }

    for (code_point& c : t.points)
    {
        if (next_random(s) % 8 == 0)
        {
            c = next_random(s) % 2 ? 0xD800 + next_random(s) % 0x800 : 0x110000 + next_random(s) % 0x1000;
        }
    }

    return t;
}

//=============================================================================
// kernels
//=============================================================================

// Every loop is its own function. Otherwise they all end up in a few big ones, and a change
// in one case changes what the compiler still inlines in the others.

template <typename S, typename Fn>
VX_NO_INLINE uint64_t decode_all(const S& s, Fn fn)
{
    const auto* p = s.data();
    const auto* const last = p + s.size();
    uint64_t sum = 0;

    while (p != last)
    {
        code_point c;
        p = fn(p, last, c);
        sum += c;
    }

    return sum;
}

template <typename C, typename Fn>
VX_NO_INLINE size_t encode_all(const std::vector<code_point>& points, std::vector<C>& buffer, Fn fn)
{
    // Half a page away from the input. If both are at the same offset in a page and advance
    // at the same speed, the cpu mistakes every load for the store before it (4K aliasing).
    const uintptr_t distance = reinterpret_cast<uintptr_t>(points.data()) + 2048 - reinterpret_cast<uintptr_t>(buffer.data());
    C* const begin = buffer.data() + (distance % 4096) / sizeof(C);

    C* out = begin;
    for (const code_point c : points)
    {
        out = fn(c, out);
    }

    do_not_optimize(buffer);
    return static_cast<size_t>(out - begin);
}

void profile(vx::test::profiler& prof, const text& t)
{
    const size_t n = t.points.size() == CHARS ? 200 : 5;
    static std::vector<char> b8(CHARS_MIXED * 4 + 4096);
    static std::vector<char16_t> b16(CHARS_MIXED * 2 + 4096);

    prof.compare("utf8 decode, " + t.name, n, "ref", [&](size_t)
        { return decode_all(t.s8, [](const char* p, const char* l, code_point& c)
              { return ref::decode(p, l, c); }); }, "vx", [&](size_t)
        { return decode_all(t.s8, [](const char* p, const char* l, code_point& c)
              { return u8::decode(p, l, c); }); });

    prof.compare("utf8 encode, " + t.name, n, "ref", [&](size_t)
        { return encode_all(t.points, b8, [](code_point c, char* out)
              { return ref::encode(c, out); }); }, "vx", [&](size_t)
        { return encode_all(t.points, b8, [](code_point c, char* out)
              { return u8::encode(c, out, '?'); }); });

    prof.compare("utf16 decode, " + t.name, n, "ref", [&](size_t)
        { return decode_all(t.s16, [](const char16_t* p, const char16_t* l, code_point& c)
              { return ref::decode(p, l, c); }); }, "vx", [&](size_t)
        { return decode_all(t.s16, [](const char16_t* p, const char16_t* l, code_point& c)
              { return u16::decode(p, l, c); }); });

    prof.compare("utf16 encode, " + t.name, n, "ref", [&](size_t)
        { return encode_all(t.points, b16, [](code_point c, char16_t* out)
              { return ref::encode(c, out); }); }, "vx", [&](size_t)
        { return encode_all(t.points, b16, [](code_point c, char16_t* out)
              { return u16::encode(c, out, u'?'); }); });
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_utf.csv"))
    {
        std::cerr << "could not open profile_utf.csv\n";
        return 1;
    }

    const text texts[] = {
        make_text("ascii", CHARS, 100, 0, 0, 0),
        make_text("2 byte", CHARS, 0, 100, 0, 0),
        make_text("3 byte", CHARS, 0, 0, 100, 0),
        make_text("4 byte", CHARS, 0, 0, 0, 100),
        make_text("french", CHARS_MIXED, 92, 8, 0, 0),
        make_text("russian", CHARS_MIXED, 18, 82, 0, 0),
        make_text("chinese", CHARS_MIXED, 15, 0, 85, 0),
        make_text("emoji", CHARS_MIXED, 97, 0, 0, 3),
        make_text("random", CHARS_MIXED, 25, 25, 25, 25),
        make_broken(),
    };

    for (const text& t : texts)
    {
        // both have to agree before their speed means anything
        const auto same = [](const auto& s, auto a, auto b)
        {
            const auto* p = s.data();
            const auto* const last = p + s.size();
            while (p != last)
            {
                code_point ca, cb;
                const auto* const pa = a(p, last, ca);
                if (pa != b(p, last, cb) || ca != cb)
                {
                    return false;
                }
                p = pa;
            }
            return true;
        };

        if (!same(t.s8, [](const char* p, const char* l, code_point& c)
                { return ref::decode(p, l, c); }, [](const char* p, const char* l, code_point& c)
                { return u8::decode(p, l, c); }) ||
            !same(t.s16, [](const char16_t* p, const char16_t* l, code_point& c)
                { return ref::decode(p, l, c); }, [](const char16_t* p, const char16_t* l, code_point& c)
                { return u16::decode(p, l, c); }))
        {
            std::cerr << "ref and vx disagree on: " << t.name << '\n';
            return 1;
        }

        profile(prof, t);
    }

    prof.summary();
    std::cout << "ascii to 4 byte are " << CHARS << " characters, the others " << CHARS_MIXED << ".\n";
    return 0;
}
