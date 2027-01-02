#include "vertex/std/container/static_map.hpp"

#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "vertex/std/container/hash_map.hpp"
#include "vertex/std/container/static_set.hpp"
#include "vertex/std/string/string.hpp"
#include "vertex_test/test.hpp"

// static_map and static_set share a backend, so most of it is only tested with the map.

namespace vx {
namespace test {

//=========================================================================
// helpers
//=========================================================================

// Counts live objects and notices use of a destroyed or never constructed one. It has no hash.
struct tracked
{
    static int live;
    static int bad;
    static constexpr int alive_tag = 0x5afe;

    int value = 0;
    int tag = alive_tag;

    tracked() noexcept
    {
        ++live;
    }
    tracked(int v) noexcept
        : value(v)
    {
        ++live;
    }
    tracked(const tracked& o) noexcept
        : value(o.value)
    {
        o.check();
        ++live;
    }
    tracked(tracked&& o) noexcept
        : value(o.value)
    {
        o.check();
        o.value = -1;
        ++live;
    }

    tracked& operator=(const tracked& o) noexcept
    {
        check();
        o.check();
        value = o.value;
        return *this;
    }

    tracked& operator=(tracked&& o) noexcept
    {
        check();
        o.check();
        const int v = o.value;
        o.value = -1;
        value = v;
        return *this;
    }

    ~tracked()
    {
        check();
        tag = 0;
        --live;
    }

    void check() const noexcept
    {
        bad += (tag != alive_tag);
    }

    bool operator==(const tracked& o) const noexcept
    {
        check();
        o.check();
        return value == o.value;
    }
};

int tracked::live = 0;
int tracked::bad = 0;

struct move_only
{
    int value;

    explicit move_only(int v) noexcept
        : value(v)
    {}
    move_only(move_only&& o) noexcept
        : value(o.value)
    {
        o.value = -1;
    }
    move_only& operator=(move_only&& o) noexcept
    {
        value = o.value;
        o.value = -1;
        return *this;
    }

    bool operator==(const move_only& o) const noexcept
    {
        return value == o.value;
    }
};

// can only be built in place
struct pinned
{
    int value;

    explicit pinned(int a, int b) noexcept
        : value(a + b)
    {}
    pinned(const pinned&) = delete;
    pinned& operator=(const pinned&) = delete;
};

// the map has this key with this value
template <typename M, typename K, typename V>
static bool has(const M& m, const K& key, const V& value)
{
    const auto* v = m.get(key);
    return v && *v == value;
}

// the map has exactly these elements
template <typename M>
static bool is(const M& m, std::initializer_list<std::pair<int, int>> expected)
{
    size_t n = 0;
    for (const auto& e : m)
    {
        (void)e;
        ++n;
    }

    if (m.size() != expected.size() || n != expected.size() || m.empty() != (n == 0))
    {
        return false;
    }
    for (const auto& e : expected)
    {
        const auto* v = m.get(typename M::key_type(e.first));
        if (!v || !(*v == typename M::mapped_type(e.second)))
        {
            return false;
        }
    }
    return true;
}

//=========================================================================
// type properties
//=========================================================================

static_assert(std::is_trivially_copyable<static_map<int, int, 4>>::value, "");
static_assert(std::is_trivially_destructible<static_map<int, int, 4>>::value, "");
static_assert(std::is_trivially_copyable<static_set<int, 4>>::value, "");
static_assert(!std::is_trivially_copyable<static_map<int, tracked, 4>>::value, "");
static_assert(!std::is_trivially_copyable<static_map<tracked, int, 4>>::value, "");
static_assert(!std::is_trivially_destructible<static_set<tracked, 4>>::value, "");

// only the elements and a size that is as wide as the capacity needs
static_assert(sizeof(static_map<int, int, 4>) == 9 * sizeof(int), "");
static_assert(sizeof(static_set<char, 15>) == 16, "");
static_assert(sizeof(static_set<char, 300>) == 302, "");

// keys can't be changed through an iterator
static_assert(std::is_same<decltype((static_map<int, int, 4>().begin()->key)), const int&>::value, "");
static_assert(std::is_same<decltype(*static_set<int, 4>().begin()), const int&>::value, "");

//=========================================================================
// construction
//=========================================================================

template <typename K, typename V>
static void test_construct()
{
    using map = static_map<K, V, 8>;

    map empty;
    VX_CHECK(is(empty, {}) && !empty.full() && empty.begin() == empty.end());
    VX_CHECK(empty.capacity() == 8 && empty.max_size() == 8);

    map init{ { 1, 10 }, { 2, 20 }, { 1, 99 } };
    VX_CHECK(is(init, { { 1, 10 }, { 2, 20 } })); // the first one wins

    map range(init.begin(), init.end());
    VX_CHECK(range == init);

    map copy(init);
    VX_CHECK(copy == init);

    map moved(vx::move(copy));
    VX_CHECK(moved == init);

    static_map<K, V, 20> larger(init);
    VX_CHECK(larger == init && init == larger);

    empty = init;
    VX_CHECK(empty == init);
    empty = map{ { 5, 50 } };
    VX_CHECK(is(empty, { { 5, 50 } }));
    empty = { { 6, 60 }, { 7, 70 } };
    VX_CHECK(is(empty, { { 6, 60 }, { 7, 70 } }));

    map& alias = empty;
    empty = alias;
    VX_CHECK(is(empty, { { 6, 60 }, { 7, 70 } }));

    empty.swap(init);
    VX_CHECK(is(empty, { { 1, 10 }, { 2, 20 } }) && is(init, { { 6, 60 }, { 7, 70 } }));
    swap(empty, init);
    VX_CHECK(is(init, { { 1, 10 }, { 2, 20 } }));
}

VX_TEST_CASE(static_map_construct)
{
    test_construct<int, int>();
    test_construct<tracked, tracked>();
    test_construct<int, tracked>();
    test_construct<tracked, int>();
    VX_CHECK(tracked::live == 0 && tracked::bad == 0);
}

VX_TEST_CASE(static_map_create_and_assign)
{
    using map = static_map<int, int, 2>;
    VX_CHECK(map::create().has_value());
    VX_CHECK(map::create({ { 1, 1 }, { 2, 2 }, { 1, 1 } }).has_value()); // duplicates take no room

    const auto failed = map::create({ { 1, 1 }, { 2, 2 }, { 3, 3 } });
    VX_CHECK(!failed && failed.error() == err::size_error);

    map m{ { 1, 1 } };
    VX_CHECK(!m.assign({ { 4, 4 }, { 5, 5 }, { 6, 6 } }));
    VX_CHECK(is(m, { { 1, 1 } })); // unchanged
    VX_CHECK(m.assign({ { 4, 4 }, { 5, 5 } }));
    VX_CHECK(is(m, { { 4, 4 }, { 5, 5 } }));
}

//=========================================================================
// insert and lookup
//=========================================================================

VX_TEST_CASE(static_map_insert)
{
    static_map<int, int, 4> m;

    auto r = m.insert({ 1, 10 });
    VX_CHECK(r.inserted && r.it->key == 1 && r.it->value == 10);
    r = m.insert({ 1, 11 });
    VX_CHECK(!r.inserted && r.it->value == 10);

    VX_CHECK(m.emplace(2, 20).inserted);
    VX_CHECK(m.try_emplace(3).inserted && has(m, 3, 0));
    VX_CHECK(!m.insert_or_assign(3, 30).inserted && has(m, 3, 30));
    m[4] = 40;
    m[1] += 1;
    VX_CHECK(m.full() && is(m, { { 1, 11 }, { 2, 20 }, { 3, 30 }, { 4, 40 } }));

    VX_CHECK(m.find(2)->value == 20 && m.find(9) == m.end());
    VX_CHECK(m.contains(4) && !m.contains(5));
    VX_CHECK(m.at(2).value() == 20 && m.at(5).error() == err::out_of_range);
    VX_CHECK(m.get_assume_present(3) == 30);

    const auto& c = m;
    VX_CHECK(c.find(2)->value == 20 && c.find(9) == c.end());
    VX_CHECK(has(c, 1, 11) && !c.get(9) && c.at(4).value() == 40);
}

VX_TEST_CASE(static_map_full)
{
    static_map<int, int, 2> m{ { 1, 1 }, { 2, 2 } };

    VX_CHECK(m.insert_checked({ 3, 3 }).error() == err::size_error);
    VX_CHECK(m.emplace_checked(3, 3).error() == err::size_error);
    VX_CHECK(m.try_emplace_checked(3).error() == err::size_error);
    VX_CHECK(m.insert_or_assign_checked(3, 3).error() == err::size_error);
    VX_CHECK(!m.reserve(3) && m.reserve(2) && m.shrink_to_fit());
    VX_CHECK(is(m, { { 1, 1 }, { 2, 2 } }));

    // a key that is already there needs no room
    VX_CHECK(!m.insert_checked({ 1, 5 }).value().inserted);
    VX_CHECK(!m.try_emplace(2).inserted);
    VX_CHECK(!m.insert_or_assign(1, 5).inserted);
    VX_CHECK(is(m, { { 1, 5 }, { 2, 2 } }));
}

VX_TEST_CASE(static_map_assume)
{
    static_map<tracked, int, 4> m;
    const map_pair<tracked, int> value{ 1, 10 };
    VX_CHECK(m.insert_assume_unique(value).inserted);
    VX_CHECK(m.insert_assume_unique({ 2, 20 }).it->value == 20);
    VX_CHECK(m.insert_assume_unique_and_capacity(map_pair<tracked, int>{ 3, 30 }).inserted);
    VX_CHECK(is(m, { { 1, 10 }, { 2, 20 }, { 3, 30 } }));
}

// if the key is there, the arguments are not touched
VX_TEST_CASE(static_map_arguments_not_moved)
{
    static_map<std::string, std::string, 4> m;
    std::string key = "a key that is long enough to allocate";
    std::string text = "a value that is long enough to allocate";

    m.try_emplace(key, text);
    m.try_emplace(vx::move(key), vx::move(text));
    VX_CHECK(!key.empty() && !text.empty());

    // arguments can refer to elements
    m.try_emplace("second", m.find(key)->value);
    m.insert_or_assign("third", m.begin()->value);
    VX_CHECK(has(m, "second", text) && has(m, "third", text));

    m.try_emplace(vx::move(key) + "!", vx::move(text));
    VX_CHECK(text.empty());
}

VX_TEST_CASE(static_map_move_only)
{
    static_map<move_only, move_only, 4> m;
    for (int i = 0; i < 4; ++i)
    {
        m.try_emplace(move_only(i), i * 10);
    }
    VX_CHECK(m.erase(move_only(0)));
    m.insert({ move_only(7), move_only(70) });
    VX_CHECK(m.insert_or_assign(move_only(1), move_only(11)).inserted == false);

    static_map<move_only, move_only, 4> other(vx::move(m));
    VX_CHECK(m.empty() && is(other, { { 1, 11 }, { 2, 20 }, { 3, 30 }, { 7, 70 } }));
}

VX_TEST_CASE(static_map_in_place)
{
    static_map<int, pinned, 2> m;
    VX_CHECK(m.try_emplace(1, 2, 3).it->value.value == 5);
    const auto again = m.try_emplace(1, 4, 5);
    VX_CHECK(!again.inserted && again.it->value.value == 5);
}

VX_TEST_CASE(static_map_transparent)
{
    static_map<std::string, int, 4, equal_to<void>> m{ { "one", 1 }, { "two", 2 } };
    VX_CHECK(has(m, "one", 1) && m.contains(std::string_view("two")) && m.find("x") == m.end());
    VX_CHECK(m.erase("one") && !m.erase(std::string_view("one")));
}

// a lookup converts the key once, and finds all string types
VX_TEST_CASE(static_map_string_keys)
{
    static_map<vx::string, int, 4> m;
    m.try_emplace(vx::string("one"), 1);
    m.try_emplace(vx::string("two"), 2);
    static_assert(std::is_same<decltype(m)::key_arg<const char*>, vx::string_view>::value, "");
    VX_CHECK(has(m, "one", 1) && m.contains(vx::string_view("two")) && !m.contains("three"));
    VX_CHECK(m.erase("one") && m.size() == 1);

    const static_set<vx::string, 2> s{ vx::string("a"), vx::string("b") };
    VX_CHECK(s.contains("a") && !s.contains("c"));
}

// elements of a hash_map have the same type
VX_TEST_CASE(static_map_from_hash_map)
{
    const flat_map<int, int> source{ { 1, 10 }, { 2, 20 } };
    const static_map<int, int, 4> m(source.begin(), source.end());
    VX_CHECK(is(m, { { 1, 10 }, { 2, 20 } }));
}

//=========================================================================
// erase
//=========================================================================

template <typename K, typename V>
static void test_erase()
{
    static_map<K, V, 8> m;
    for (int i = 0; i < 8; ++i)
    {
        m.try_emplace(K(i), i * 10);
    }

    VX_CHECK(m.erase(K(7)) && !m.erase(K(7))); // the last
    VX_CHECK(m.erase(K(0)));                   // the first
    VX_CHECK(is(m, { { 1, 10 }, { 2, 20 }, { 3, 30 }, { 4, 40 }, { 5, 50 }, { 6, 60 } }));

    // visits every element once
    int visited = 0;
    for (auto it = m.begin(); it != m.end(); ++visited)
    {
        it = (it->value == V(20) || it->value == V(50) || it->value == V(60)) ? m.erase(it) : it + 1;
    }
    VX_CHECK(visited == 6 && is(m, { { 1, 10 }, { 3, 30 }, { 4, 40 } }));

    m.erase(m.begin()->key); // refers to the element itself
    VX_CHECK(m.size() == 2);
    m.clear();
    VX_CHECK(is(m, {}));
}

VX_TEST_CASE(static_map_erase)
{
    test_erase<int, int>();
    test_erase<tracked, tracked>();
    VX_CHECK(tracked::live == 0 && tracked::bad == 0);
}

//=========================================================================
// comparison
//=========================================================================

VX_TEST_CASE(static_map_compare)
{
    const static_map<int, int, 4> a{ { 1, 1 }, { 2, 2 } };
    const static_map<int, int, 4> reordered{ { 2, 2 }, { 1, 1 } };
    const static_map<int, int, 4> other_value{ { 1, 1 }, { 2, 3 } };
    const static_map<int, int, 4> other_key{ { 1, 1 }, { 3, 2 } };
    const static_map<int, int, 9> shorter{ { 1, 1 } };
    VX_CHECK(a == reordered && a != other_value && a != other_key && a != shorter);
}

//=========================================================================
// set
//=========================================================================

VX_TEST_CASE(static_set_basics)
{
    {
        static_set<tracked, 4> s{ 1, 2, 2, 3 };
        VX_CHECK(s.size() == 3 && s.contains(2) && !s.contains(4));
        VX_CHECK(!s.insert(3).inserted && s.emplace(4).inserted && s.full());
        VX_CHECK(s.insert_checked(5).error() == err::size_error && s.insert_checked(4).has_value());
        VX_CHECK(s.erase(1) && !s.erase(1) && s.find(4)->value == 4 && s.find(1) == s.end());

        const static_set<tracked, 6> same{ 4, 3, 2 };
        VX_CHECK(s == same);
        static_set<tracked, 4> moved(vx::move(s));
        VX_CHECK(moved == same && s != same && s.empty());

        for (auto it = moved.begin(); it != moved.end();)
        {
            it = moved.erase(it);
        }
        VX_CHECK(moved.empty());
    }
    VX_CHECK(tracked::live == 0 && tracked::bad == 0);
}

//=========================================================================
// randomized
//=========================================================================

template <typename K, typename V, size_t N>
static void test_random()
{
    static_map<K, V, N> m;
    std::map<int, int> expected;
    uint32_t state = 12345;

    for (int step = 0; step < 20000; ++step)
    {
        state = state * 1664525u + 1013904223u;
        const int key = static_cast<int>((state >> 16) % (N + N / 2));
        const bool fits = expected.size() < N || expected.count(key) != 0;

        switch ((state >> 8) % 4)
        {
            case 0:
            {
                const auto r = m.try_emplace_checked(K(key), step);
                VX_CHECK(r.has_value() == fits);
                if (fits)
                {
                    VX_CHECK(r.value().inserted == expected.emplace(key, step).second);
                }
                break;
            }
            case 1:
            {
                VX_CHECK(m.insert_or_assign_checked(K(key), V(step)).has_value() == fits);
                if (fits)
                {
                    expected[key] = step;
                }
                break;
            }
            case 2:
            {
                VX_CHECK(m.erase(K(key)) == (expected.erase(key) != 0));
                break;
            }
            default:
            {
                const auto it = expected.find(key);
                const V* v = m.get(K(key));
                VX_CHECK((v != nullptr) == (it != expected.end()));
                VX_CHECK(!v || *v == V(it->second));
                break;
            }
        }

        VX_CHECK(m.size() == expected.size());
    }
}

VX_TEST_CASE(static_map_random)
{
    test_random<int, int, 1>();
    test_random<int, int, 13>();
    test_random<tracked, tracked, 13>();
    test_random<int, tracked, 300>();
    VX_CHECK(tracked::live == 0 && tracked::bad == 0);
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
