// Compares vx::list and vx::forward_list with std::list and std::forward_list.
// Build in Release.

#include <cstddef>
#include <forward_list>
#include <iostream>
#include <list>
#include <string>
#include <vector>

#include "vertex/core/container/forward_list.hpp"
#include "vertex/core/container/list.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;

template <typename T>
using std_list = std::list<T>;
template <typename T>
using std_flist = std::forward_list<T>;
template <typename T>
using vx_list = vx::list<T>;
template <typename T>
using vx_flist = vx::forward_list<T>;

// runs the same generic body once with the std list and once with the vx list
template <template <typename> class L>
struct tag
{
    template <typename T>
    using list = L<T>;
};

#define LIST(T) typename decltype(impl)::template list<T>

template <typename Body>
void both(vx::test::profiler& prof, const std::string& name, size_t count, Body body)
{
    prof.compare(name, count,
        "std", [&](size_t) { body(tag<std_list>{}); },
        "vx",  [&](size_t) { body(tag<vx_list>{}); });
}

template <typename Body>
void both_forward(vx::test::profiler& prof, const std::string& name, size_t count, Body body)
{
    prof.compare("fwd " + name, count,
        "std", [&](size_t) { body(tag<std_flist>{}); },
        "vx",  [&](size_t) { body(tag<vx_flist>{}); });
}

// the same values for both sides
std::vector<int> random_values(size_t n, unsigned int state)
{
    std::vector<int> values(n);
    for (int& v : values)
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        v = static_cast<int>(state % 1000);
    }
    return values;
}

// Cases that only read or relink a list that is built once, so allocation is not timed
template <typename StdList, typename VxList>
void profile_in_place(vx::test::profiler& prof, const std::string& prefix, size_t n, size_t count)
{
    const std::vector<int> values = random_values(n, 7);
    StdList std_a(values.begin(), values.end());
    StdList std_b(std_a);
    VxList vx_a(values.begin(), values.end());
    VxList vx_b(vx_a);

    const std::string size = " " + std::to_string(n);

    const auto run = [&](const std::string& name, auto body) {
        prof.compare(prefix + name + size, count,
            "std", [&](size_t) { body(std_a, std_b); },
            "vx",  [&](size_t) { body(vx_a, vx_b); });
    };

    run("iterate", [](auto& a, auto&) {
        do_not_optimize(a);
        long long sum = 0;
        for (const int v : a) { sum += v; }
        do_not_optimize(sum);
    });

    run("==", [](auto& a, auto& b) {
        do_not_optimize(a);
        do_not_optimize(b);
        const bool r = a == b;
        do_not_optimize(r);
    });

    run("<", [](auto& a, auto& b) {
        do_not_optimize(a);
        do_not_optimize(b);
        const bool r = a < b;
        do_not_optimize(r);
    });

    run("reverse", [](auto& a, auto&) {
        a.reverse();
        do_not_optimize(a);
    });

    // overwrites the existing nodes
    run("assign same size", [](auto& a, auto& b) {
        b = a;
        do_not_optimize(b);
    });

    // nothing matches, so this is only the walk
    run("remove_if none", [](auto& a, auto&) {
        a.remove_if([](int v) { return v < 0; });
        do_not_optimize(a);
    });

    run("unique", [](auto& a, auto&) {
        a.unique([](int x, int y) { return x + 2000 == y; });
        do_not_optimize(a);
    });
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_list.csv"))
    {
        std::cerr << "could not open profile_list.csv\n";
        return 1;
    }

    static const std::vector<int> small = random_values(1000, 1);
    static const std::vector<int> large = random_values(100000, 2);

    //=========================================================================
    // building and destroying: mostly the allocator
    //=========================================================================

    both(prof, "push_back x1000", 200, [](auto impl) {
        LIST(int) l;
        for (int i = 0; i < 1000; ++i) { l.push_back(i); }
        do_not_optimize(l);
    });

    both(prof, "push_front x1000", 200, [](auto impl) {
        LIST(int) l;
        for (int i = 0; i < 1000; ++i) { l.push_front(i); }
        do_not_optimize(l);
    });

    both_forward(prof, "push_front x1000", 200, [](auto impl) {
        LIST(int) l;
        for (int i = 0; i < 1000; ++i) { l.push_front(i); }
        do_not_optimize(l);
    });

    both(prof, "range construct 1000", 200, [](auto impl) {
        LIST(int) l(small.begin(), small.end());
        do_not_optimize(l);
    });

    both_forward(prof, "range construct 1000", 200, [](auto impl) {
        LIST(int) l(small.begin(), small.end());
        do_not_optimize(l);
    });

    both(prof, "push string x1000", 100, [](auto impl) {
        LIST(std::string) l;
        for (int i = 0; i < 1000; ++i) { l.emplace_back("abc"); }
        do_not_optimize(l);
    });

    both_forward(prof, "push string x1000", 100, [](auto impl) {
        LIST(std::string) l;
        for (int i = 0; i < 1000; ++i) { l.emplace_front("abc"); }
        do_not_optimize(l);
    });

    // a queue: one node is freed and one allocated each step
    both(prof, "push back pop front x1000", 200, [](auto impl) {
        LIST(int) l(10, 1);
        for (int i = 0; i < 1000; ++i)
        {
            l.push_back(i);
            l.pop_front();
        }
        do_not_optimize(l);
    });

    both(prof, "erase every other 1000", 200, [](auto impl) {
        LIST(int) l(small.begin(), small.end());
        for (auto it = l.begin(); it != l.end();)
        {
            it = l.erase(it);
            if (it != l.end()) { ++it; }
        }
        do_not_optimize(l);
    });

    both_forward(prof, "erase every other 1000", 200, [](auto impl) {
        LIST(int) l(small.begin(), small.end());
        for (auto it = l.begin(); it != l.end(); ++it)
        {
            l.erase_after(it);
            // the last element has nothing after it to skip to
            auto next = it;
            if (++next == l.end()) { break; }
        }
        do_not_optimize(l);
    });

    //=========================================================================
    // sorting and merging
    //=========================================================================

    // construction is included: subtract "range construct"
    both(prof, "construct + sort 1000", 200, [](auto impl) {
        LIST(int) l(small.begin(), small.end());
        l.sort();
        do_not_optimize(l);
    });

    both_forward(prof, "construct + sort 1000", 200, [](auto impl) {
        LIST(int) l(small.begin(), small.end());
        l.sort();
        do_not_optimize(l);
    });

    both(prof, "construct + sort 100k", 1, [](auto impl) {
        LIST(int) l(large.begin(), large.end());
        l.sort();
        do_not_optimize(l);
    });

    both_forward(prof, "construct + sort 100k", 1, [](auto impl) {
        LIST(int) l(large.begin(), large.end());
        l.sort();
        do_not_optimize(l);
    });

    both(prof, "construct + merge 2x500", 200, [](auto impl) {
        LIST(int) a;
        LIST(int) b;
        for (int i = 0; i < 500; ++i)
        {
            a.push_back(i * 2);
            b.push_back(i * 2 + 1);
        }
        a.merge(b);
        do_not_optimize(a);
    });

    both_forward(prof, "construct + merge 2x500", 200, [](auto impl) {
        LIST(int) a;
        LIST(int) b;
        for (int i = 499; i >= 0; --i)
        {
            a.push_front(i * 2);
            b.push_front(i * 2 + 1);
        }
        a.merge(b);
        do_not_optimize(a);
    });

    //=========================================================================
    // no allocation
    //=========================================================================

    profile_in_place<std::list<int>, vx::list<int>>(prof, "", 1000, 2000);
    profile_in_place<std::forward_list<int>, vx::forward_list<int>>(prof, "fwd ", 1000, 2000);

    // moves the front node to the back, one at a time
    std::list<int> std_ring(small.begin(), small.end());
    vx::list<int> vx_ring(small.begin(), small.end());
    prof.compare("splice front to back x1000", 500,
        "std", [&](size_t) { for (int i = 0; i < 1000; ++i) { std_ring.splice(std_ring.end(), std_ring, std_ring.begin()); } do_not_optimize(std_ring); },
        "vx",  [&](size_t) { for (int i = 0; i < 1000; ++i) { vx_ring.splice(vx_ring.end(), vx_ring, vx_ring.begin()); } do_not_optimize(vx_ring); });

    // moves the front node to second place, one at a time
    std::forward_list<int> std_fring(small.begin(), small.end());
    vx::forward_list<int> vx_fring(small.begin(), small.end());
    prof.compare("fwd splice_after x1000", 500,
        "std", [&](size_t) { for (int i = 0; i < 1000; ++i) { std_fring.splice_after(++std_fring.begin(), std_fring, std_fring.before_begin()); } do_not_optimize(std_fring); },
        "vx",  [&](size_t) { for (int i = 0; i < 1000; ++i) { auto pos = vx_fring.begin(); ++pos; vx_fring.splice_after(pos, vx_fring, vx_fring.before_begin()); } do_not_optimize(vx_fring); });

    prof.summary();
    return 0;
}
