// What hash_set and hash_map share and the other two files don't cover: sizing, control
// byte groups, options, and the cases that used to go wrong.

#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <type_traits>

#include "vertex/core/container/hash_map.hpp"
#include "vertex/core/container/hash_set.hpp"
#include "vertex_test/test.hpp"
#include "vertex_test/test_util.hpp"

namespace {

using namespace vx;
using test::allocator_stats;
using test::tracking_allocator;

struct string_hash
{
    size_t operator()(const std::string& s) const noexcept
    {
        return std::hash<std::string>()(s);
    }
};

// only four different hashes
struct weak_hash
{
    using is_avalanching = void;

    size_t operator()(int k) const noexcept
    {
        return static_cast<size_t>(k & 3);
    }
};

// too long for the small string optimization, so that a dangling reference shows up
std::string text(int i)
{
    return "a string that does not fit into the object " + std::to_string(i);
}

//=========================================================================
// sizing
//=========================================================================

using flat = detail::flat_sizing<flat_hash_options>;
using node = detail::node_sizing<node_hash_options>;
constexpr size_t no_limit = static_cast<size_t>(PTRDIFF_MAX);

static_assert(flat::load(0) == 0);
static_assert(flat::load(3) == 2);
static_assert(flat::load(7) == 6);
static_assert(flat::load(15) == 14);
static_assert(flat::load(31) == 28);
static_assert(node::load(0) == 0);
static_assert(node::load(3) == 4);
static_assert(node::load(7) == 8);

static_assert(detail::floor_mask(0) == 0);
static_assert(detail::floor_mask(6) == 3);
static_assert(detail::floor_mask(7) == 7);

static_assert(detail::next_mask<flat>(0, 1, no_limit) == 3);
static_assert(detail::next_mask<flat>(0, 3, no_limit) == 7);
static_assert(detail::next_mask<flat>(0, 29, no_limit) == 63);
static_assert(detail::next_mask<flat>(7, 1, no_limit) == 15);
static_assert(detail::next_mask<flat>(3, 0, no_limit) == 7);
static_assert(detail::next_mask<flat>(7, 100, no_limit) == 127);
static_assert(detail::next_mask<flat>(7, 7, 7) == 0);
static_assert(detail::next_mask<flat>(0, 1, 0) == 0);
static_assert(detail::next_mask<flat>(0, no_limit, no_limit) == 0);
static_assert(detail::next_mask<node>(0, 4, no_limit) == 3);
static_assert(detail::next_mask<node>(0, 5, no_limit) == 7);

struct grow_by_8 : flat_hash_options
{
    static constexpr size_t growth_shift = 3;
};
static_assert(detail::next_mask<detail::flat_sizing<grow_by_8>>(3, 1, no_limit) == 31);
static_assert(detail::next_mask<detail::flat_sizing<grow_by_8>>(3, 1, 15) == 15); // a smaller step is better than failing

// full from 15 slots on: a lookup would never end
struct becomes_full : flat_hash_options
{
    static constexpr size_t max_load(size_t slots) noexcept
    {
        return slots < 15 ? slots - 1 : slots;
    }
};

struct bad_min : flat_hash_options
{
    static constexpr size_t min_slots = 8;
};

static_assert(detail::is_valid_sizing<flat>(1));
static_assert(detail::is_valid_sizing<node>(0));
static_assert(!detail::is_valid_sizing<detail::flat_sizing<becomes_full>>(1));
static_assert(!detail::is_valid_sizing<detail::flat_sizing<bad_min>>(1));

//=========================================================================
// types
//=========================================================================

// keys can't be changed through an iterator
static_assert(std::is_same_v<decltype((flat_map<int, int>::iterator()->key)), const int&>);
static_assert(std::is_same_v<decltype((node_map<int, int>::iterator()->key)), const int&>);
static_assert(std::is_same_v<decltype((flat_map<int, int>::iterator()->value)), int&>);
static_assert(std::is_same_v<decltype((flat_map<int, int>::const_iterator()->value)), const int&>);
static_assert(std::is_same_v<decltype(*flat_set<int>::iterator()), const int&>);

static_assert(std::is_same_v<hash_set<int>, flat_set<int>>);
static_assert(std::is_same_v<hash_map<int, int>, flat_map<int, int>>);

// stateless members take no space
static_assert(sizeof(flat_set<int>) == 5 * sizeof(void*));
static_assert(sizeof(node_set<int>) == 3 * sizeof(void*));

//=========================================================================
// control bytes
//=========================================================================

VX_TEST_CASE(ctrl_group_matches)
{
    using detail::ctrl_group;
    const detail::ctrl_t values[] = { 0, 1, 2, 64, 127, detail::ctrl_empty, detail::ctrl_deleted, detail::ctrl_sentinel };
    constexpr size_t width = ctrl_group::width;

    // the mask of every byte for which pred is true
    const auto check = [](auto mask, const detail::ctrl_t* bytes, auto pred)
    {
        size_t last = width;
        for (size_t i = 0; i < width; ++i)
        {
            if (pred(bytes[i]))
            {
                if (!mask || mask.first() != i)
                {
                    return false;
                }
                last = i;
                if (mask.after_last() > width - 1 - i)
                {
                    return false;
                }
                const auto current = mask;
                mask.remove_first();
                if (!mask && current.after_last() != width - 1 - last)
                {
                    return false;
                }
            }
        }
        return !mask;
    };

    std::minstd_rand rng(1);
    for (int round = 0; round < 20000; ++round)
    {
        detail::ctrl_t bytes[width];
        for (detail::ctrl_t& b : bytes)
        {
            b = values[rng() % 8];
        }

        const ctrl_group g(bytes);
        VX_CHECK(check(g.match_empty(), bytes, [](detail::ctrl_t c)
            { return c == detail::ctrl_empty; }));
        VX_CHECK(check(g.match_free(), bytes, [](detail::ctrl_t c)
            { return detail::ctrl_is_free(c); }));
        VX_CHECK(check(g.match_full_or_sentinel(), bytes, [](detail::ctrl_t c)
            { return !detail::ctrl_is_free(c); }));

        // match can report too much, but never too little, and only full slots
        const detail::ctrl_t wanted = values[rng() % 5];
        bool found[width] = {};
        for (auto m = g.match(wanted); m; m.remove_first())
        {
            found[m.first()] = true;
        }
        for (size_t i = 0; i < width; ++i)
        {
            VX_CHECK(bytes[i] != wanted || found[i]);
            VX_CHECK(!found[i] || detail::ctrl_is_full(bytes[i]));
        }
    }
}

//=========================================================================
// arguments that refer to an element of the table
//=========================================================================

template <typename M>
void test_aliased_arguments()
{
    VX_SECTION("value");
    {
        M m;
        m.try_emplace(text(0), text(0));
        for (int i = 1; i < 200; ++i)
        {
            m.try_emplace(text(i), *m.get(text(0)));
            m.insert_or_assign(text(1000 + i), *m.get(text(0)));
        }
        for (const auto& e : m)
        {
            VX_CHECK(e.value == text(0));
        }
    }

    VX_SECTION("key");
    {
        M m;
        m[text(0)] = text(1);
        for (int i = 1; i < 200; ++i)
        {
            const std::string& next = *m.get(text(i - 1));
            m[next] = text(i + 1);
        }
        VX_CHECK(m.size() == 200);
        for (int i = 0; i < 200; ++i)
        {
            const std::string* value = m.get(text(i));
            VX_CHECK(value && *value == text(i + 1));
        }
    }

    VX_SECTION("moved value");
    {
        M m;
        m[text(0)] = text(0);
        for (int i = 1; i < 200; ++i)
        {
            m.try_emplace(text(i), std::move(*m.get(text(i - 1))));
        }
        VX_CHECK(*m.get(text(199)) == text(0));
    }
}

// a flat table moves its elements when it grows, so there this is only fine if nothing
// is inserted, or if there is room
VX_TEST_CASE(aliased_arguments_flat)
{
    flat_map<std::string, std::string, string_hash> m;
    m[text(0)] = text(0);
    VX_CHECK(!m.insert(*m.begin()).inserted);
    VX_CHECK(!m.try_emplace(m.begin()->key, m.begin()->value).inserted);

    VX_CHECK(m.reserve(100));
    for (int i = 1; i < 100; ++i)
    {
        m.try_emplace_assume_unique_and_capacity(text(i), m.find(text(0))->value);
    }
    VX_CHECK(m.size() == 100 && m.find(text(99))->value == text(0));
}

VX_TEST_CASE(aliased_arguments_node)
{
    test_aliased_arguments<node_map<std::string, std::string, string_hash>>();
}

//=========================================================================
// number of allocations
//=========================================================================

using tracked_flat_set = flat_set<size_t, hash<size_t>, equal_to<size_t>, tracking_allocator<size_t>>;

VX_TEST_CASE(flat_small_table_reuses_slots)
{
    // a table that fits into one group needs no markers for erased elements
    for (size_t live = 1; live <= 6; ++live)
    {
        allocator_stats stats;
        tracked_flat_set s({}, {}, tracking_allocator<size_t>(1, &stats));
        for (size_t i = 0; i < live; ++i)
        {
            s.insert(i);
        }

        const size_t before = stats.allocate_calls;
        for (size_t i = live; i < 10000; ++i)
        {
            VX_CHECK(s.erase(i - live));
            VX_CHECK(s.insert(i).inserted);
        }
        VX_CHECK(s.size() == live);
        VX_CHECK(stats.allocate_calls == before);
    }
}

VX_TEST_CASE(flat_range_insert_does_not_rebuild_every_time)
{
    allocator_stats stats;
    tracked_flat_set s({}, {}, tracking_allocator<size_t>(1, &stats));
    VX_CHECK(s.reserve(1000));

    size_t next = 0;
    while (next + 1 < s.capacity())
    {
        s.insert(next++);
    }

    const size_t before = stats.allocate_calls;
    for (int i = 0; i < 1000; ++i, ++next)
    {
        s.insert(&next, &next + 1);
        VX_CHECK(s.erase(next - 1));
    }
    VX_CHECK(stats.allocate_calls - before <= 2);
}

//=========================================================================
// max size
//=========================================================================

// An allocator with a small max_size. It never fails below that.
template <typename T>
struct limited_allocator : mem::default_allocator<T>
{
    using value_type = T;

    template <typename U>
    struct rebind
    {
        using other = limited_allocator<U>;
    };

    limited_allocator() noexcept = default;

    template <typename U>
    limited_allocator(const limited_allocator<U>&) noexcept
    {}

    static constexpr size_t max_size() noexcept
    {
        return 4000 / sizeof(T);
    }
};

template <typename S>
void test_max_size(bool exact)
{
    S s;
    const size_t max = s.max_size();
    VX_CHECK(max > 10 && max < 4000);

    VX_CHECK(s.reserve(max));
    VX_CHECK(!s.reserve(max * 2 + 2));

    S grown;
    for (size_t i = 0; i < max; ++i)
    {
        VX_CHECK(grown.insert_checked(static_cast<int>(i)));
    }
    VX_CHECK(grown.size() == max);

    if (exact)
    {
        VX_CHECK(!s.reserve(max + 1));
        const auto r = grown.insert_checked(-1);
        VX_CHECK(!r && r.error() == err::size_error);
        VX_CHECK(grown.size() == max);
    }
}

struct at_most_10_flat : flat_hash_options
{
    static constexpr size_t max_elements = 10;
};

struct at_most_10_node : node_hash_options
{
    static constexpr size_t max_elements = 10;
};

VX_TEST_CASE(max_size_from_allocator)
{
    test_max_size<flat_set<int, hash<int>, equal_to<int>, limited_allocator<int>>>(true);
    // every node is an allocation of its own, so for node_set it is only an estimate
    test_max_size<node_set<int, hash<int>, equal_to<int>, limited_allocator<int>>>(false);
}

template <typename S>
void test_max_elements()
{
    S s;
    VX_CHECK(s.max_size() == 10);
    VX_CHECK(!s.reserve(11));
    for (int round = 0; round < 100; ++round)
    {
        for (int i = 0; i < 10; ++i)
        {
            VX_CHECK(s.insert_checked(round * 10 + i));
        }
        VX_CHECK(!s.insert_checked(-1));
        VX_CHECK(s.insert_checked(round * 10)); // already there

        // only duplicates, so this fits
        const int again[] = { round * 10, round * 10 + 1 };
        VX_CHECK(s.insert_checked(again, again + 2));

        for (int i = 0; i < 10; ++i)
        {
            VX_CHECK(s.erase(round * 10 + i));
        }
    }
    VX_CHECK(s.capacity() < 100);
}

VX_TEST_CASE(max_elements_option)
{
    test_max_elements<flat_set<int, hash<int>, equal_to<int>, mem::default_allocator<int>, at_most_10_flat>>();
    test_max_elements<node_set<int, hash<int>, equal_to<int>, mem::default_allocator<int>, at_most_10_node>>();
}

//=========================================================================
// options
//=========================================================================

size_t g_hash_calls = 0;

struct counting_hash
{
    size_t operator()(const std::string& s) const noexcept
    {
        ++g_hash_calls;
        return string_hash()(s);
    }
};

struct cached : node_hash_options
{
    static constexpr bool cache_hash = true;
};

VX_TEST_CASE(node_cached_hash)
{
    using map = node_map<std::string, int, counting_hash, equal_to<std::string>, mem::default_allocator<map_pair<const std::string, int>>, cached>;

    map m;
    g_hash_calls = 0;
    for (int i = 0; i < 1000; ++i)
    {
        m.try_emplace(text(i), i);
    }
    VX_CHECK(g_hash_calls == 1000); // growing does not hash again

    const map copy(m);
    VX_CHECK(g_hash_calls == 1000);
    for (int i = 0; i < 1000; ++i)
    {
        const int* value = copy.get(text(i));
        VX_CHECK(value && *value == i);
        VX_CHECK(!copy.contains(text(1000 + i)));
    }
}

struct large_first : flat_hash_options
{
    static constexpr size_t min_slots = 63;
};

struct half_full : flat_hash_options
{
    static constexpr size_t growth_shift = 2;

    static constexpr size_t max_load(size_t slots) noexcept
    {
        return (slots + 1) / 2;
    }
};

struct three_per_bucket : node_hash_options
{
    static constexpr size_t min_buckets = 2;

    static constexpr size_t max_load(size_t buckets) noexcept
    {
        return buckets * 3;
    }
};

//=========================================================================
// comparison with std::set
//=========================================================================

template <typename S>
void test_random(int range)
{
    std::minstd_rand rng(static_cast<unsigned int>(range));
    for (int round = 0; round < 20; ++round)
    {
        S s;
        std::set<int> expected;
        for (int i = 0; i < 2000; ++i)
        {
            const int k = static_cast<int>(rng() % static_cast<unsigned int>(range));
            switch (rng() % 8)
            {
                case 0:
                case 1:
                case 2:
                case 3: VX_CHECK(s.insert(k).inserted == expected.insert(k).second); break;
                case 4:
                case 5:
                case 6: VX_CHECK(s.erase(k) == (expected.erase(k) == 1)); break;
                case 7:
                {
                    switch (rng() % 16)
                    {
                        case 0: VX_CHECK(s.reserve(s.size() + rng() % 8)); break;
                        case 1: VX_CHECK(s.shrink_to_fit()); break;
                        case 2: s = S(s); break;
                        default:
                            s.insert(&k, &k + 1);
                            expected.insert(k);
                            break;
                    }
                    break;
                }
            }

            VX_CHECK(s.size() == expected.size());
            VX_CHECK(s.contains(k) == (expected.count(k) == 1));
        }

        size_t count = 0;
        for (const int k : s)
        {
            VX_CHECK(expected.count(k) == 1);
            ++count;
        }
        VX_CHECK(count == expected.size());
        for (int k = 0; k < range; ++k)
        {
            VX_CHECK(s.contains(k) == (expected.count(k) == 1));
        }
    }
}

template <typename Hash, typename Options>
using fset = flat_set<int, Hash, equal_to<int>, mem::default_allocator<int>, Options>;
template <typename Hash, typename Options>
using nset = node_set<int, Hash, equal_to<int>, mem::default_allocator<int>, Options>;

// few keys keep the table in one group, more keys make probes cross groups
template <typename S>
void test_random_ranges()
{
    for (const int range : { 3, 6, 7, 12, 15, 30, 300 })
    {
        test_random<S>(range);
    }
}

VX_TEST_CASE(random_flat)
{
    test_random_ranges<fset<hash<int>, flat_hash_options>>();
    test_random_ranges<fset<weak_hash, flat_hash_options>>();
    test_random_ranges<fset<hash<int>, large_first>>();
    test_random_ranges<fset<weak_hash, half_full>>();
    test_random_ranges<fset<hash<int>, grow_by_8>>();
}

VX_TEST_CASE(random_node)
{
    test_random_ranges<nset<hash<int>, node_hash_options>>();
    test_random_ranges<nset<weak_hash, three_per_bucket>>();
    test_random_ranges<nset<weak_hash, cached>>();
}

//=========================================================================
// precondition ops
//=========================================================================

template <typename S>
void test_assume_set()
{
    VX_SECTION("capacity");
    {
        S s;
        VX_CHECK(s.reserve(200));
        const size_t capacity = s.capacity();
        for (int i = 0; i < 100; ++i)
        {
            VX_CHECK(s.insert_assume_capacity(text(i)).inserted);
            VX_CHECK(!s.insert_assume_capacity(text(i)).inserted);
            VX_CHECK(s.emplace_assume_capacity(text(100 + i)).inserted);
        }
        VX_CHECK(s.size() == 200 && s.capacity() == capacity);
        for (int i = 0; i < 200; ++i)
        {
            VX_CHECK(s.contains(text(i)));
        }
    }

    VX_SECTION("unique");
    {
        S s;
        const std::string first = text(0);
        VX_CHECK(*s.insert_assume_unique(first) == first);
        for (int i = 1; i < 200; ++i)
        {
            VX_CHECK(*s.emplace_assume_unique(text(i)) == text(i));
        }
        const auto r = s.insert_assume_unique_checked(text(200));
        VX_CHECK(r && r.value().inserted);
        VX_CHECK(s.reserve(300));
        VX_CHECK(*s.insert_assume_unique_and_capacity(text(201)) == text(201));
        VX_CHECK(*s.emplace_assume_unique_and_capacity(text(202)) == text(202));
        VX_CHECK(*s.insert_assume_unique("converted") == "converted");
        VX_CHECK(s.size() == 204);

        S copy;
        copy.insert(text(1000));
        copy.insert_assume_unique(s.begin(), s.end());
        VX_CHECK(copy.size() == 205);
        for (const std::string& k : s)
        {
            VX_CHECK(copy.contains(k));
        }
    }

    VX_SECTION("present");
    {
        S s;
        for (int i = 0; i < 200; ++i)
        {
            s.insert(text(i));
        }
        for (int i = 0; i < 200; ++i)
        {
            VX_CHECK(s.find_assume_present(text(i)) == s.find(text(i)));
            s.erase_assume_present(text(i));
            VX_CHECK(!s.contains(text(i)));
        }
        VX_CHECK(s.empty());
    }
}

template <typename M>
void test_assume_map()
{
    M m;
    VX_CHECK(m.reserve(100));
    const std::string key = text(0);
    VX_CHECK(m.try_emplace_assume_capacity(key, "a").inserted);
    VX_CHECK(!m.try_emplace_assume_capacity(text(0), "b").inserted);
    VX_CHECK(m.try_emplace_assume_unique(text(1), size_t(3), 'x')->value == "xxx");
    VX_CHECK(m.try_emplace_assume_unique_and_capacity(text(2))->value.empty());
    VX_CHECK(m.insert_assume_unique({ text(3), "c" })->value == "c");
    VX_CHECK(m.emplace_assume_unique(text(4), "d")->value == "d");

    VX_CHECK(m.get_assume_present(key) == "a");
    m.get_assume_present(key) = "z";
    const M& cm = m;
    VX_CHECK(cm.get_assume_present(key) == "z");

    M copy;
    for (const auto& e : m)
    {
        copy.insert_assume_unique(e);
    }
    VX_CHECK(copy == m);
}

VX_TEST_CASE(assume_ops_flat)
{
    test_assume_set<flat_set<std::string, string_hash>>();
    test_assume_map<flat_map<std::string, std::string, string_hash>>();
}

VX_TEST_CASE(assume_ops_node)
{
    test_assume_set<node_set<std::string, string_hash>>();
    test_assume_map<node_map<std::string, std::string, string_hash>>();
}

//=========================================================================
// elements that can't be moved, or are built from several arguments
//=========================================================================

struct pinned
{
    int sum;

    pinned(int a, int b) noexcept
        : sum(a + b)
    {}

    pinned(const pinned&) = delete;
    pinned& operator=(const pinned&) = delete;
};

VX_TEST_CASE(node_map_of_immovable_values)
{
    node_map<int, pinned> m;
    const pinned* first = &m.try_emplace(0, 1, 2).it->value;
    for (int i = 1; i < 100; ++i)
    {
        m.try_emplace(i, i, i);
    }
    VX_CHECK(&m.find(0)->value == first && first->sum == 3);
    VX_CHECK(m.find(50)->value.sum == 100);
}

} // namespace

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
