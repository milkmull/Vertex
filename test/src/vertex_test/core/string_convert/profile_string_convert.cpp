// Profiles vx::strconv against std::to_chars / std::from_chars.
// Build in release. Writes profile_to_string.csv and profile_from_string.csv.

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

template <typename T>
void profile_integer(vx::test::profiler& to, vx::test::profiler& from, const std::string& type)
{
    std::mt19937_64 rng(seed);
    std::vector<T> values(value_count);
    std::vector<std::string> strings(value_count);
    char buf[buf_size];

    for (size_t i = 0; i < value_count; ++i)
    {
        values[i] = static_cast<T>(rng());
        strings[i].assign(buf, std::to_chars(buf, buf + buf_size, values[i]).ptr);
    }

    to.run("(" + type + ") std::to_chars", value_count, [&](size_t i) {
        return std::to_chars(buf, buf + buf_size, values[i]).ptr - buf;
    });
    to.run("(" + type + ") vx::to_string", value_count, [&](size_t i) {
        return strconv::to_string(values[i], buf, buf_size).count;
    });

    from.run("(" + type + ") std::from_chars", value_count, [&](size_t i) {
        T v{};
        std::from_chars(strings[i].data(), strings[i].data() + strings[i].size(), v);
        return v;
    });
    from.run("(" + type + ") vx::from_string", value_count, [&](size_t i) {
        T v{};
        strconv::parse_integer(strings[i].data(), strings[i].size(), v);
        return v;
    });
}

template <typename F>
void profile_float(
    vx::test::profiler& to,
    vx::test::profiler& from,
    const std::string& type,
    const char* format_name,
    std::chars_format std_format,
    strconv::float_format vx_format,
    int precision)
{
    std::mt19937_64 rng(seed);
    std::vector<F> values(value_count);
    std::vector<std::string> strings(value_count);
    char buf[buf_size];

    for (size_t i = 0; i < value_count; ++i)
    {
        values[i] = random_float_typical<F>(rng);
        strings[i].assign(buf, std::to_chars(buf, buf + buf_size, values[i], std_format, precision).ptr);
    }

    const std::string prefix = "(" + type + ". " + format_name + ") ";
    const strconv::float_to_string_format_options<char> to_fmt{ vx_format, static_cast<uint32_t>(precision) };
    const strconv::float_from_string_format_options<char> from_fmt{ vx_format };

    to.run(prefix + "std::to_chars", value_count, [&](size_t i) {
        return std::to_chars(buf, buf + buf_size, values[i], std_format, precision).ptr - buf;
    });
    to.run(prefix + "vx::to_string", value_count, [&](size_t i) {
        return strconv::to_string(values[i], buf, buf_size, to_fmt).count;
    });

    // the result is consumed through its bits, casting a huge value to size_t is UB
    const auto bits_of = [](F v) {
        typename float_traits<F>::uint_type bits;
        std::memcpy(&bits, &v, sizeof(bits));
        return bits;
    };

    from.run(prefix + "std::from_chars", value_count, [&](size_t i) {
        F v{};
        std::from_chars(strings[i].data(), strings[i].data() + strings[i].size(), v, std_format);
        return bits_of(v);
    });
    from.run(prefix + "vx::from_string", value_count, [&](size_t i) {
        F v{};
        strconv::parse_float(strings[i].data(), strings[i].size(), v, from_fmt);
        return bits_of(v);
    });
}

template <typename F>
void profile_float_formats(vx::test::profiler& to, vx::test::profiler& from, const std::string& type, int hex_precision)
{
    profile_float<F>(to, from, type, "fixed", std::chars_format::fixed, strconv::float_format::fixed, 6);
    profile_float<F>(to, from, type, "scientific", std::chars_format::scientific, strconv::float_format::scientific, 6);
    profile_float<F>(to, from, type, "hex", std::chars_format::hex, strconv::float_format::hex, hex_precision);
}

} // namespace

int main()
{
    vx::test::profiler to;
    vx::test::profiler from;

    if (!to.start("profile_to_string.csv") || !from.start("profile_from_string.csv"))
    {
        return 1;
    }

    profile_integer<int>(to, from, "int");
    profile_integer<unsigned int>(to, from, "unsigned int");
    profile_integer<long long>(to, from, "long long");
    profile_integer<unsigned long long>(to, from, "unsigned long long");

    profile_float_formats<float>(to, from, "float", 6);
    profile_float_formats<double>(to, from, "double", 13);

    return 0;
}
