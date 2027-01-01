// Profiles vx::fmt::scan against sscanf. See profile_format.cpp for format.
// Build in release. Writes profile_scan.csv and prints a summary.
//
// To compare with a commit: python test/speed.py <this file> <commit>

#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "vertex/core/format/scan.hpp"
#include "vertex_test/profiler.hpp"

using namespace vx;

namespace {

constexpr size_t value_count = 10000;

struct inputs
{
    std::vector<std::string> ints;
    std::vector<std::string> small;
    std::vector<std::string> padded; // ints, right aligned to 12
    std::vector<std::string> hex;
    std::vector<std::string> prefixed; // hex with 0x
    std::vector<std::string> prices;   // two decimals
    std::vector<std::string> doubles;  // 17 significant digits
    std::vector<std::string> triples;
    std::vector<std::string> words;
    std::vector<std::string> pairs;
    std::vector<std::string> flags;
    std::vector<std::string> log;

    inputs()
    {
        std::mt19937 rng(1234);
        char text[128];
        const auto price = [&]() { return static_cast<double>(static_cast<int>(rng() % 2000000) - 1000000) / 100.0; };

        for (size_t i = 0; i < value_count; ++i)
        {
            const int n = static_cast<int>(rng());
            const int s = static_cast<int>(rng() % 1000);
            const unsigned u = static_cast<unsigned>(rng());
            const double p = price();

            ints.push_back(std::to_string(n));
            small.push_back(std::to_string(s));
            std::snprintf(text, sizeof(text), "%12d", n);
            padded.emplace_back(text);
            std::snprintf(text, sizeof(text), "%x", u);
            hex.emplace_back(text);
            prefixed.push_back("0x" + hex.back());
            std::snprintf(text, sizeof(text), "%.2f", p);
            prices.emplace_back(text);
            std::snprintf(text, sizeof(text), "%.16e", p / 3.0);
            doubles.emplace_back(text);
            std::snprintf(text, sizeof(text), "%.2f, %.2f, %.2f", p, price(), price());
            triples.emplace_back(text);
            words.emplace_back(3 + rng() % 10, static_cast<char>('a' + rng() % 26));
            pairs.push_back(words.back() + " = " + small.back());
            flags.emplace_back(rng() % 2 ? "true" : "false");
            log.push_back("[" + small.back() + "] " + words.back() + ": loaded " + std::to_string(u) + " bytes in " + prices.back() + " ms");
        }
    }
};

template <typename T>
T vx_scan(const std::string& in, string_view fmt)
{
    T v{};
    fmt::scan_string(in, fmt, v);
    return v;
}

// One value of type T. std_fn(text, &value) calls sscanf itself, so that the
// compiler can check its format string.
template <typename T, typename StdFn>
void profile_value(vx::test::profiler& prof, const char* name, const std::vector<std::string>& in, StdFn std_fn, const char* vx_fmt)
{
    prof.compare(name, value_count,
        "std", [&](size_t i) { T v{}; std_fn(in[i].c_str(), &v); return v; },
        "vx", [&](size_t i) { return vx_scan<T>(in[i], vx_fmt); });
}

void profile_scan(vx::test::profiler& prof, const inputs& in)
{
    profile_value<int>(prof, "scan int", in.ints, [](const char* s, int* v) { return std::sscanf(s, "%d", v); }, "{}");
    profile_value<int>(prof, "scan int small", in.small, [](const char* s, int* v) { return std::sscanf(s, "%d", v); }, "{}");
    profile_value<int>(prof, "scan int width", in.padded, [](const char* s, int* v) { return std::sscanf(s, "%12d", v); }, "{:12}");
    profile_value<unsigned>(prof, "scan hex", in.hex, [](const char* s, unsigned* v) { return std::sscanf(s, "%x", v); }, "{:x}");
    profile_value<unsigned>(prof, "scan hex 0x", in.prefixed, [](const char* s, unsigned* v) { return std::sscanf(s, "%x", v); }, "{:x}");
    profile_value<double>(prof, "scan double", in.prices, [](const char* s, double* v) { return std::sscanf(s, "%lf", v); }, "{}");
    profile_value<double>(prof, "scan double 17 digits", in.doubles, [](const char* s, double* v) { return std::sscanf(s, "%lf", v); }, "{}");
    profile_value<float>(prof, "scan float", in.prices, [](const char* s, float* v) { return std::sscanf(s, "%f", v); }, "{}");
    profile_value<char>(prof, "scan char", in.words, [](const char* s, char* v) { return std::sscanf(s, "%c", v); }, "{}");

    // no std for these, sscanf has no bool and has to copy strings
    prof.run("scan bool", value_count, [&](size_t i) { return vx_scan<bool>(in.flags[i], "{}"); });
    prof.run("scan bool 0/1", value_count, [&](size_t i) { return vx_scan<bool>(in.small[i], "{}"); });
    prof.run("scan string", value_count, [&](size_t i) { return vx_scan<string_view>(in.words[i], "{}").size(); });

    prof.compare("scan 3 doubles", value_count,
        "std", [&](size_t i) {
            double x = 0, y = 0, z = 0;
            std::sscanf(in.triples[i].c_str(), "%lf, %lf, %lf", &x, &y, &z);
            return x + y + z;
        },
        "vx", [&](size_t i) {
            double x = 0, y = 0, z = 0;
            fmt::scan_string(in.triples[i], "{}, {}, {}", x, y, z);
            return x + y + z;
        });

    // sscanf copies the word, scan returns a view
    prof.compare("scan key = value", value_count,
        "std", [&](size_t i) {
            char word[32];
            int v = 0;
            std::sscanf(in.pairs[i].c_str(), "%31s = %d", word, &v);
            return v + word[0];
        },
        "vx", [&](size_t i) {
            string_view word;
            int v = 0;
            fmt::scan_string(in.pairs[i], "{} = {}", word, v);
            return v + word[0];
        });

    prof.compare("scan mixed", value_count,
        "std", [&](size_t i) {
            char word[32];
            int id = 0;
            unsigned bytes = 0;
            double ms = 0;
            std::sscanf(in.log[i].c_str(), "[%d] %31s loaded %u bytes in %lf ms", &id, word, &bytes, &ms);
            return static_cast<double>(id) + static_cast<double>(bytes) + ms;
        },
        "vx", [&](size_t i) {
            string_view word;
            int id = 0;
            unsigned bytes = 0;
            double ms = 0;
            fmt::scan_string(in.log[i], "[{}] {} loaded {} bytes in {} ms", id, word, bytes, ms);
            return static_cast<double>(id) + static_cast<double>(bytes) + ms;
        });
}

} // namespace

int main()
{
    vx::test::profiler prof;

    if (!prof.start("profile_scan.csv"))
    {
        return 1;
    }

    const inputs in;
    profile_scan(prof, in);

    prof.summary();
    return 0;
}
