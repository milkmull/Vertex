// Profiles vx::strconv against std::to_chars / std::from_chars.
// Build in release. Writes profile_string_convert.csv and prints a summary.

#include <charconv>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "vertex_test/core/string_convert/test_base.hpp"
#include "vertex_test/profiler.hpp"

namespace {

constexpr size_t value_count = 10000;
constexpr size_t buf_size = 512;

// the same seed gives std and vx identical inputs
constexpr unsigned seed = 1234;

template <typename T, typename Generate>
void profile_integer(vx::test::profiler& prof, const std::string& name, int base, const Generate& generate)
{
    std::mt19937_64 rng(seed);
    std::vector<T> values(value_count);
    std::vector<std::string> strings(value_count);
    char buf[buf_size];

    for (size_t i = 0; i < value_count; ++i)
    {
        values[i] = generate(rng);
        strings[i].assign(buf, std::to_chars(buf, buf + buf_size, values[i], base).ptr);
    }

    const strconv::integer_to_string_format_options fmt{ base };

    prof.compare("to_string " + name, value_count,
        "std", [&](size_t i) { return std::to_chars(buf, buf + buf_size, values[i], base).ptr - buf; },
        "vx", [&](size_t i) { return strconv::to_string(values[i], buf, buf_size, fmt).count; });

    prof.compare("from_string " + name, value_count,
        "std", [&](size_t i) {
            T v{};
            std::from_chars(strings[i].data(), strings[i].data() + strings[i].size(), v, base);
            return v;
        },
        "vx", [&](size_t i) {
            T v{};
            strconv::from_string(strings[i].data(), strings[i].size(), v, base);
            return v;
        });
}

// the result is consumed through its bits, casting a huge value to size_t is UB
template <typename F>
auto bits_of(F v)
{
    typename float_traits<F>::uint_type bits;
    std::memcpy(&bits, &v, sizeof(bits));
    return bits;
}

template <typename F>
void profile_parse(
    vx::test::profiler& prof,
    const std::string& name,
    const std::vector<std::string>& strings,
    std::chars_format std_format,
    strconv::float_format vx_format)
{
    const strconv::float_from_string_format_options<char> fmt{ vx_format };

    prof.compare("from_string " + name, value_count,
        "std", [&](size_t i) {
            F v{};
            std::from_chars(strings[i].data(), strings[i].data() + strings[i].size(), v, std_format);
            return bits_of(v);
        },
        "vx", [&](size_t i) {
            F v{};
            strconv::from_string(strings[i].data(), strings[i].size(), v, fmt);
            return bits_of(v);
        });
}

template <typename F, typename Generate>
void profile_float(
    vx::test::profiler& prof,
    const std::string& name,
    std::chars_format std_format,
    strconv::float_format vx_format,
    int precision,
    const Generate& generate)
{
    std::mt19937_64 rng(seed);
    std::vector<F> values(value_count);
    std::vector<std::string> strings(value_count);
    char buf[buf_size];

    for (size_t i = 0; i < value_count; ++i)
    {
        values[i] = generate(rng);
        strings[i].assign(buf, std::to_chars(buf, buf + buf_size, values[i], std_format, precision).ptr);
    }

    const strconv::float_to_string_format_options<char> fmt{ vx_format, static_cast<uint32_t>(precision) };

    prof.compare("to_string " + name, value_count,
        "std", [&](size_t i) { return std::to_chars(buf, buf + buf_size, values[i], std_format, precision).ptr - buf; },
        "vx", [&](size_t i) { return strconv::to_string(values[i], buf, buf_size, fmt).count; });

    profile_parse<F>(prof, name, strings, std_format, vx_format);
}

template <typename F>
void profile_float_type(vx::test::profiler& prof, const std::string& type, int hex_precision)
{
    const auto any = [](std::mt19937_64& rng) { return random_float_typical<F>(rng); };
    // values like positions, sizes and prices
    const auto simple = [](std::mt19937_64& rng) { return static_cast<F>(static_cast<int>(rng() % 2000000) - 1000000) / static_cast<F>(100); };

    profile_float<F>(prof, type + " fixed", std::chars_format::fixed, strconv::float_format::fixed, 6, any);
    profile_float<F>(prof, type + " fixed simple", std::chars_format::fixed, strconv::float_format::fixed, 2, simple);
    profile_float<F>(prof, type + " scientific", std::chars_format::scientific, strconv::float_format::scientific, 6, any);
    profile_float<F>(prof, type + " hex", std::chars_format::hex, strconv::float_format::hex, hex_precision, any);

    // parsing the shortest round trip form, which is what most writers produce
    std::mt19937_64 rng(seed);
    std::vector<std::string> strings(value_count);
    char buf[buf_size];
    for (size_t i = 0; i < value_count; ++i)
    {
        strings[i].assign(buf, std::to_chars(buf, buf + buf_size, any(rng)).ptr);
    }
    profile_parse<F>(prof, type + " shortest", strings, std::chars_format::general, strconv::float_format::general);
}

} // namespace

int main()
{
    vx::test::profiler prof;

    if (!prof.start("profile_string_convert.csv"))
    {
        return 1;
    }

    profile_integer<int>(prof, "int", 10, [](std::mt19937_64& rng) { return static_cast<int>(rng()); });
    profile_integer<int>(prof, "int small", 10, [](std::mt19937_64& rng) { return static_cast<int>(rng() % 1000); });
    profile_integer<unsigned long long>(prof, "uint64", 10, [](std::mt19937_64& rng) { return static_cast<unsigned long long>(rng()); });
    profile_integer<long long>(prof, "int64 mixed", 10, [](std::mt19937_64& rng) { return static_cast<long long>(rng() >> (rng() % 63)); });
    profile_integer<unsigned int>(prof, "uint32 hex", 16, [](std::mt19937_64& rng) { return static_cast<unsigned int>(rng()); });

    profile_float_type<float>(prof, "float", 6);
    profile_float_type<double>(prof, "double", 13);

    prof.summary();
    return 0;
}
