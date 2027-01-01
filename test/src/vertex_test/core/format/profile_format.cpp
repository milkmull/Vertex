// Profiles vx::fmt::format against snprintf and vx::fmt::scan against sscanf.
// Build in release. Writes profile_format.csv and prints a summary.
//
// To compare with a commit: python test/speed.py <this file> <commit>

#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "vertex/core/format/format.hpp"
#include "vertex/core/format/scan.hpp"
#include "vertex_test/profiler.hpp"

using namespace vx;

namespace {

constexpr size_t value_count = 10000;
constexpr size_t output_size = 256;

char g_output[output_size];

struct inputs
{
    std::vector<int> ints;
    std::vector<int> small;
    std::vector<unsigned> bits;
    std::vector<double> prices; // two decimals
    std::vector<std::string> words;

    inputs()
    {
        std::mt19937 rng(1234);
        for (size_t i = 0; i < value_count; ++i)
        {
            ints.push_back(static_cast<int>(rng()));
            small.push_back(static_cast<int>(rng() % 1000));
            bits.push_back(static_cast<unsigned>(rng()));
            prices.push_back(static_cast<double>(static_cast<int>(rng() % 2000000) - 1000000) / 100.0);
            words.emplace_back(3 + rng() % 10, static_cast<char>('a' + rng() % 26));
        }
    }
};

// Opaque, so that the format strings of both sides are equally unknown.
template <typename... Args>
size_t vx_format(string_view fmt, const Args&... args)
{
    return fmt::format(g_output, fmt, args...).count;
}

void profile_format(vx::test::profiler& prof, const inputs& in)
{
    // no std here, compilers turn that snprintf into a copy
    prof.run("format literal", value_count, [&](size_t) { return vx_format("nothing to replace in here"); });

    prof.compare("format int", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%d", in.ints[i]); },
        "vx", [&](size_t i) { return vx_format("{}", in.ints[i]); });

    prof.compare("format int small", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%d", in.small[i]); },
        "vx", [&](size_t i) { return vx_format("{}", in.small[i]); });

    prof.compare("format int width", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%12d", in.ints[i]); },
        "vx", [&](size_t i) { return vx_format("{:12}", in.ints[i]); });

    prof.compare("format hex", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%08x", in.bits[i]); },
        "vx", [&](size_t i) { return vx_format("{:08x}", in.bits[i]); });

    prof.compare("format string", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%s", in.words[i].c_str()); },
        "vx", [&](size_t i) { return vx_format("{}", in.words[i]); });

    prof.compare("format string width", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%-16s", in.words[i].c_str()); },
        "vx", [&](size_t i) { return vx_format("{:16}", in.words[i]); });

    prof.compare("format double", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%f", in.prices[i]); },
        "vx", [&](size_t i) { return vx_format("{}", in.prices[i]); });

    prof.compare("format double .2f", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%.2f", in.prices[i]); },
        "vx", [&](size_t i) { return vx_format("{:.2f}", in.prices[i]); });

    prof.compare("format double width", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "%12.2f", in.prices[i]); },
        "vx", [&](size_t i) { return vx_format("{:12.2f}", in.prices[i]); });

    // a typical log line
    prof.compare("format mixed", value_count,
        "std", [&](size_t i) { return std::snprintf(g_output, output_size, "[%d] %s: loaded %u bytes in %.2f ms", in.small[i], in.words[i].c_str(), in.bits[i], in.prices[i]); },
        "vx", [&](size_t i) { return vx_format("[{}] {}: loaded {} bytes in {:.2f} ms", in.small[i], in.words[i], in.bits[i], in.prices[i]); });

    // allocates the result
    prof.compare("format to new string", value_count,
        "std", [&](size_t i) {
            const int n = std::snprintf(g_output, output_size, "%s has %d items", in.words[i].c_str(), in.small[i]);
            return std::string(g_output, static_cast<size_t>(n)).size();
        },
        "vx", [&](size_t i) { return fmt::format("{} has {} items", in.words[i], in.small[i]).size(); });

    std::string long_word(600, 'x');
    prof.run("format to string, long", 1000, [&](size_t i) { return fmt::format("{} {}", long_word, in.small[i]).size(); });
}

void profile_scan(vx::test::profiler& prof, const inputs& in)
{
    std::vector<std::string> ints;
    std::vector<std::string> hex;
    std::vector<std::string> triples;
    std::vector<std::string> pairs;
    std::vector<std::string> flags;

    for (size_t i = 0; i < value_count; ++i)
    {
        ints.push_back(std::to_string(in.ints[i]));
        std::snprintf(g_output, output_size, "%x", in.bits[i]);
        hex.emplace_back(g_output);
        std::snprintf(g_output, output_size, "%.2f, %.2f, %.2f", in.prices[i], in.prices[value_count - 1 - i], in.prices[i / 2]);
        triples.emplace_back(g_output);
        pairs.push_back(in.words[i] + " = " + std::to_string(in.small[i]));
        flags.emplace_back(i % 3 ? "true" : "false");
    }

    prof.compare("scan int", value_count,
        "std", [&](size_t i) { int v = 0; std::sscanf(ints[i].c_str(), "%d", &v); return v; },
        "vx", [&](size_t i) { int v = 0; fmt::scan_string(ints[i], "{}", v); return v; });

    prof.compare("scan hex", value_count,
        "std", [&](size_t i) { unsigned v = 0; std::sscanf(hex[i].c_str(), "%x", &v); return v; },
        "vx", [&](size_t i) { unsigned v = 0; fmt::scan_string(hex[i], "{:x}", v); return v; });

    prof.compare("scan 3 doubles", value_count,
        "std", [&](size_t i) {
            double x = 0, y = 0, z = 0;
            std::sscanf(triples[i].c_str(), "%lf, %lf, %lf", &x, &y, &z);
            return x + y + z;
        },
        "vx", [&](size_t i) {
            double x = 0, y = 0, z = 0;
            fmt::scan_string(triples[i], "{}, {}, {}", x, y, z);
            return x + y + z;
        });

    // sscanf has to copy the word, scan returns a view
    prof.compare("scan key = value", value_count,
        "std", [&](size_t i) {
            char word[32];
            int v = 0;
            std::sscanf(pairs[i].c_str(), "%31s = %d", word, &v);
            return v + word[0];
        },
        "vx", [&](size_t i) {
            string_view word;
            int v = 0;
            fmt::scan_string(pairs[i], "{} = {}", word, v);
            return v + word[0];
        });

    prof.run("scan bool", value_count, [&](size_t i) { bool v = false; fmt::scan_string(flags[i], "{}", v); return v; });
}

} // namespace

int main()
{
    vx::test::profiler prof;

    if (!prof.start("profile_format.csv"))
    {
        return 1;
    }

    const inputs in;
    profile_format(prof, in);
    profile_scan(prof, in);

    prof.summary();
    return 0;
}
