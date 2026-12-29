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
// Return the result of the work from fn (any type) so that it cannot be
// optimized away. For work with no result, call do_not_optimize on what it
// modified. Not thread safe.

#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <string>
#include <type_traits>
#include <utility>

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

private:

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

        m_file << quoted << ','
               << std::chrono::duration_cast<std::chrono::nanoseconds>(begin - m_epoch).count() << ','
               << std::fixed << std::setprecision(3)
               << std::chrono::duration<double, std::nano>(end - begin).count() / static_cast<double>(count ? count : 1) << '\n';
        m_file.flush();
    }

    std::ofstream m_file;
    clock::time_point m_epoch{};
};

} // namespace test
} // namespace vx
