#pragma once

// Header only micro benchmark profiler for tests. Standard library only.
//
// Writes a csv with the columns: name,start_time,elapsed_time (nanoseconds).
// Each row is one sample. A sample times a whole batch of calls, and
// elapsed_time is the average time per call, so the cost of reading the clock
// does not swamp functions that only take a few nanoseconds.
//
//     vx::test::profiler prof;
//     prof.start("profile.csv");
//
//     // repeatable work: fn(i) is called for i in [0, count)
//     prof.run("name", count, [&](size_t i) { return work(values[i]); });
//
//     // work that consumes its input: setup() runs untimed before each sample
//     prof.run_with_setup("sort", 1, [&] { data = source; }, [&](size_t) { sort(data); });
//
//     // a one off region, written when the scope ends
//     {
//         auto t = prof.scope("load");
//         load();
//     }
//
//     // two implementations of the same work, sampled alternately so that drift
//     // (cpu frequency, background load) hits both about equally
//     prof.compare("push_back", count, "std", std_fn, "vx", vx_fn);
//
//     // per name table on stdout. Names of the form "case [label]" are grouped
//     // by case, and each is compared with the first label of that case.
//     prof.summary();
//
// Return the result of the work from fn (any type) so that it cannot be
// optimized away. For work with no result, call do_not_optimize on what it
// modified. Not thread safe.

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(_MSC_VER)
    #include <intrin.h>
#endif

namespace vx {
namespace test {

// forces the compiler to treat value as used
template <typename T>
inline void do_not_optimize(const T& value)
{
#if defined(_MSC_VER)
    static const void* volatile sink;
    sink = &value;
    _ReadWriteBarrier();
#else
    asm volatile("" : : "r"(&value) : "memory");
#endif
}

class profiler
{
public:

    using clock = std::chrono::steady_clock;

    // times its own lifetime
    class scoped_sample
    {
    public:

        scoped_sample(profiler& owner, std::string name)
            : m_owner(owner)
            , m_name(std::move(name))
            , m_begin(clock::now())
        {}

        ~scoped_sample()
        {
            m_owner.write(m_name, m_begin, clock::now(), 1);
        }

        scoped_sample(const scoped_sample&) = delete;
        scoped_sample& operator=(const scoped_sample&) = delete;

    private:

        profiler& m_owner;
        std::string m_name;
        clock::time_point m_begin;
    };

    bool start(const char* output_file, bool clear_file = true)
    {
        m_file.close();
        m_file.clear();

        const bool write_header = clear_file || !std::ifstream(output_file).good();
        m_file.open(output_file, clear_file ? std::ios::trunc : std::ios::app);

        if (m_file && write_header)
        {
            m_file << "name,start_time,elapsed_time\n";
        }

        m_results.clear();
        m_epoch = clock::now();
        return m_file.good();
    }

    void stop()
    {
        m_file.close();
    }

    scoped_sample scope(std::string name)
    {
        return scoped_sample(*this, std::move(name)); // constructed in place (C++17)
    }

    template <typename Fn>
    void run(const std::string& name, size_t count, Fn fn, size_t samples = 20)
    {
        pass(count, fn); // warmup

        for (size_t s = 0; s < samples; ++s)
        {
            sample(name, count, fn);
        }
    }

    template <typename Setup, typename Fn>
    void run_with_setup(const std::string& name, size_t count, Setup setup, Fn fn, size_t samples = 20)
    {
        setup();
        pass(count, fn); // warmup

        for (size_t s = 0; s < samples; ++s)
        {
            setup();
            sample(name, count, fn);
        }
    }

    template <typename FnA, typename FnB>
    void compare(const std::string& name, size_t count,
        const std::string& label_a, FnA fn_a,
        const std::string& label_b, FnB fn_b,
        size_t samples = 15)
    {
        const std::string name_a = name + " [" + label_a + "]";
        const std::string name_b = name + " [" + label_b + "]";

        pass(count, fn_a); // warmup
        pass(count, fn_b);

        for (size_t s = 0; s < samples; ++s)
        {
            // swap who goes first, so neither always inherits the other's heap and cache
            if (s % 2 == 0)
            {
                sample(name_a, count, fn_a);
                sample(name_b, count, fn_b);
            }
            else
            {
                sample(name_b, count, fn_b);
                sample(name_a, count, fn_a);
            }
        }
    }

    // fastest sample recorded for name, or 0 if there is none
    double best(const std::string& name) const
    {
        for (const result& r : m_results)
        {
            if (r.name == name)
            {
                return minimum(r.samples);
            }
        }

        return 0.0;
    }

    // min is the run with the least interference. A median far above the min
    // means the machine was noisy, so run again before believing a small gap.
    void summary(std::ostream& out = std::cout) const
    {
        std::ostringstream os;
        os << std::fixed << '\n'
           << std::left << std::setw(34) << "case" << std::setw(8) << "impl" << std::right
           << std::setw(16) << "min ns" << std::setw(16) << "median ns" << std::setw(10) << "ratio" << '\n';

        std::vector<bool> done(m_results.size(), false);

        for (size_t i = 0; i < m_results.size(); ++i)
        {
            if (done[i])
            {
                continue;
            }

            const std::string group = case_of(m_results[i].name);
            const double base = minimum(m_results[i].samples);

            for (size_t j = i; j < m_results.size(); ++j)
            {
                if (done[j] || case_of(m_results[j].name) != group)
                {
                    continue;
                }

                done[j] = true;
                const double low = minimum(m_results[j].samples);

                os << std::left << std::setw(34) << (j == i ? group : std::string()) << std::setw(8) << label_of(m_results[j].name)
                   << std::right << std::setprecision(1) << std::setw(16) << low << std::setw(16) << median(m_results[j].samples)
                   << std::setprecision(2) << std::setw(10) << (base > 0.0 ? low / base : 0.0) << '\n';
            }
        }

        os << "ratio is min / min of the first impl in the case. Below 1.00 is faster.\n";
        out << os.str() << std::flush;
    }

private:

    struct result
    {
        std::string name;
        std::vector<double> samples;
    };

    static std::string case_of(const std::string& name)
    {
        const size_t at = name.rfind(" [");
        return (at == std::string::npos || name.back() != ']') ? name : name.substr(0, at);
    }

    static std::string label_of(const std::string& name)
    {
        const std::string group = case_of(name);
        return group.size() == name.size() ? std::string() : name.substr(group.size() + 2, name.size() - group.size() - 3);
    }

    static double minimum(const std::vector<double>& v)
    {
        return *std::min_element(v.begin(), v.end());
    }

    static double median(std::vector<double> v)
    {
        std::sort(v.begin(), v.end());
        const size_t mid = v.size() / 2;
        return (v.size() % 2) ? v[mid] : (v[mid - 1] + v[mid]) / 2.0;
    }

    void record(const std::string& name, double elapsed)
    {
        for (result& r : m_results)
        {
            if (r.name == name)
            {
                r.samples.push_back(elapsed);
                return;
            }
        }

        m_results.push_back({ name, { elapsed } });
    }

    template <typename Fn>
    static void call(Fn& fn, size_t i, std::true_type /* returns void */)
    {
        fn(i);
    }

    template <typename Fn>
    static void call(Fn& fn, size_t i, std::false_type)
    {
        do_not_optimize(fn(i));
    }

    template <typename Fn>
    static void pass(size_t count, Fn& fn)
    {
        for (size_t i = 0; i < count; ++i)
        {
            call(fn, i, std::is_void<decltype(fn(i))>{});
        }
    }

    template <typename Fn>
    void sample(const std::string& name, size_t count, Fn& fn)
    {
        const clock::time_point begin = clock::now();
        pass(count, fn);
        const clock::time_point end = clock::now();

        write(name, begin, end, count);
    }

    // the name is quoted so that it may contain commas
    void write(const std::string& name, clock::time_point begin, clock::time_point end, size_t count)
    {
        std::string quoted = "\"";
        for (const char c : name)
        {
            quoted += c;
            if (c == '"')
            {
                quoted += c;
            }
        }
        quoted += '"';

        const double elapsed = std::chrono::duration<double, std::nano>(end - begin).count() / static_cast<double>(count ? count : 1);
        record(name, elapsed);

        m_file << quoted << ','
               << std::chrono::duration_cast<std::chrono::nanoseconds>(begin - m_epoch).count() << ','
               << std::fixed << std::setprecision(3)
               << elapsed << '\n';
        m_file.flush();
    }

    std::ofstream m_file;
    std::vector<result> m_results;
    clock::time_point m_epoch{};
};

} // namespace test
} // namespace vx
