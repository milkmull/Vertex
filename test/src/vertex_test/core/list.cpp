#include "vertex/core/container/list.hpp"
#include "vertex_test/core/list_test_common.hpp"

namespace vx {
namespace test {

//=========================================================================
// helpers
//=========================================================================

using ints = basic_list<int, test_allocator<int>>;
using items = basic_list<item, test_allocator<item>>;
using tracked_list = basic_list<tracked, test_allocator<tracked>>;

// the same values walking forwards and backwards, and the matching count
template <typename List>
bool holds(const List& list, std::initializer_list<int> values)
{
    if (list.count() != values.size() || list.empty() != (values.size() == 0))
    {
        return false;
    }

    auto it = list.begin();
    for (const int v : values)
    {
        if (!(*it == v))
        {
            return false;
        }
        ++it;
    }

    for (const int* v = values.end(); v != values.begin();)
    {
        --v;
        --it;
        if (!(*it == *v))
        {
            return false;
        }
    }

    return it == list.begin();
}

template <typename List>
typename List::iterator at(List& list, size_t n)
{
    auto it = list.begin();
    while (n--)
    {
        ++it;
    }
    return it;
}

//=========================================================================
// tests
//=========================================================================

VX_TEST_CASE(list_construct)
{
    VX_CHECK(holds(ints(), {}));
    VX_CHECK(ints(3).count() == 3); // the values of the ints are not set
    VX_CHECK(holds(ints(3, 7), { 7, 7, 7 }));
    VX_CHECK(holds(ints{ 1, 2, 3 }, { 1, 2, 3 }));

    const int source[] = { 4, 5, 6 };
    VX_CHECK(holds(ints(source, source + 3), { 4, 5, 6 }));

    ints a{ 1, 2, 3 };
    ints b(a);
    VX_CHECK(holds(b, { 1, 2, 3 }) && holds(a, { 1, 2, 3 }));

    ints c(vx::move(a));
    VX_CHECK(holds(c, { 1, 2, 3 }) && holds(a, {}));

    // a moved from list can be used again
    VX_CHECK(a.push_back(9));
    VX_CHECK(holds(a, { 9 }));

    auto d = ints::create(2, 5);
    auto e = ints::create(vx::move(c));
    VX_CHECK(d && holds(d.value(), { 5, 5 }) && e && holds(e.value(), { 1, 2, 3 }));

    list<int> with_default_allocator{ 1, 2 };
    VX_CHECK(holds(with_default_allocator, { 1, 2 }));
}

VX_TEST_CASE(list_push_and_pop)
{
    ints l;
    auto r = l.push_back(2);
    VX_CHECK(r && *r.value() == 2);
    VX_CHECK(l.push_front(1));
    VX_CHECK(l.emplace_back(3));
    VX_CHECK(l.emplace_front(0));
    VX_CHECK(holds(l, { 0, 1, 2, 3 }));
    VX_CHECK(l.front() == 0 && l.back() == 3);

    l.pop_front();
    l.pop_back();
    VX_CHECK(holds(l, { 1, 2 }));
    l.pop_back();
    l.pop_back();
    VX_CHECK(holds(l, {}));

    // pushing an element of the list itself
    VX_CHECK(l.push_back(8));
    VX_CHECK(l.push_back(l.front()));
    VX_CHECK(l.push_front(l.back()));
    VX_CHECK(holds(l, { 8, 8, 8 }));
}

VX_TEST_CASE(list_insert_and_erase)
{
    ints l{ 1, 5 };

    VX_CHECK(*l.insert(at(l, 1), 2) == 2);
    VX_CHECK(*l.insert(at(l, 2), 2, 9) == 9);
    VX_CHECK(holds(l, { 1, 2, 9, 9, 5 }));

    const int source[] = { 3, 4 };
    VX_CHECK(*l.insert(at(l, 4), source, source + 2) == 3);
    VX_CHECK(holds(l, { 1, 2, 9, 9, 3, 4, 5 }));

    // inserting nothing returns the position
    VX_CHECK(l.insert(at(l, 1), 0, 7) == at(l, 1));
    VX_CHECK(l.insert(l.end(), source, source) == l.end());

    auto r = l.insert_checked(l.end(), { 6, 7 });
    VX_CHECK(r && *r.value() == 6);
    VX_CHECK(*l.emplace(l.begin(), 0) == 0);
    VX_CHECK(holds(l, { 0, 1, 2, 9, 9, 3, 4, 5, 6, 7 }));

    VX_CHECK(*l.erase(at(l, 3)) == 9);
    VX_CHECK(*l.erase(at(l, 3)) == 3);
    VX_CHECK(holds(l, { 0, 1, 2, 3, 4, 5, 6, 7 }));

    VX_CHECK(*l.erase(at(l, 1), at(l, 6)) == 6);
    VX_CHECK(holds(l, { 0, 6, 7 }));
    VX_CHECK(l.erase(at(l, 1), at(l, 1)) == at(l, 1));
    VX_CHECK(l.erase(l.begin(), l.end()) == l.end());
    VX_CHECK(holds(l, {}));
}

VX_TEST_CASE(list_assign_and_resize)
{
    ints l{ 1, 2, 3 };
    const int* first_node = &l.front();

    // existing nodes are reused
    VX_CHECK(l.assign({ 4, 5 }));
    VX_CHECK(holds(l, { 4, 5 }) && &l.front() == first_node);

    VX_CHECK(l.assign({ 6, 7, 8, 9 }));
    VX_CHECK(holds(l, { 6, 7, 8, 9 }) && &l.front() == first_node);

    // the value may be an element of the list
    VX_CHECK(l.assign(3, l.back()));
    VX_CHECK(holds(l, { 9, 9, 9 }));

    const ints other{ 1, 2 };
    l = other;
    VX_CHECK(holds(l, { 1, 2 }));
    const ints& self = l;
    l = self;
    VX_CHECK(holds(l, { 1, 2 }));
    l = { 3 };
    VX_CHECK(holds(l, { 3 }));
    l = ints{ 4, 4 };
    VX_CHECK(holds(l, { 4, 4 }));

    VX_CHECK(l.resize(4, 1));
    VX_CHECK(holds(l, { 4, 4, 1, 1 }));
    VX_CHECK(l.resize(1));
    VX_CHECK(holds(l, { 4 }));
    VX_CHECK(l.resize(1, 8));
    VX_CHECK(holds(l, { 4 }));
    VX_CHECK(l.resize(0));
    VX_CHECK(holds(l, {}));
}

VX_TEST_CASE(list_swap_and_compare)
{
    ints a{ 1, 2, 3 };
    ints b{ 4 };
    swap(a, b);
    VX_CHECK(holds(a, { 4 }) && holds(b, { 1, 2, 3 }));

    ints empty;
    a.swap(empty);
    VX_CHECK(holds(a, {}) && holds(empty, { 4 }));
    a.swap(a);
    b.swap(b);
    VX_CHECK(holds(a, {}) && holds(b, { 1, 2, 3 }));

    VX_CHECK((ints{ 1, 2 } == ints{ 1, 2 }));
    VX_CHECK((ints{ 1, 2 } != ints{ 1, 3 }));
    VX_CHECK((ints{ 1, 2 } != ints{ 1 }));
    VX_CHECK((ints{ 1, 2 } < ints{ 1, 3 }));
    VX_CHECK((ints{ 1 } < ints{ 1, 0 }));
    VX_CHECK((ints{ 2 } > ints{ 1, 9 }));
    VX_CHECK((ints{} <= ints{}) && (ints{} >= ints{}));
}

VX_TEST_CASE(list_iterators)
{
    ints l{ 1, 2, 3 };
    ints::const_iterator c = l.begin();
    VX_CHECK(c == l.begin() && l.begin() == c && c != l.end() && l.end() != c);
    VX_CHECK(*c++ == 1 && *c == 2);
    VX_CHECK(*c-- == 2 && *c == 1);

    int expected = 3;
    for (auto it = l.rbegin(); it != l.rend(); ++it)
    {
        VX_CHECK(*it == expected--);
    }

    for (int& v : l)
    {
        v *= 10;
    }
    VX_CHECK(holds(l, { 10, 20, 30 }));
}

VX_TEST_CASE(list_splice)
{
    ints a{ 1, 2, 3 };
    ints b{ 4, 5, 6 };
    const int* four = &b.front();

    // one element: nodes move, they are not copied
    a.splice(at(a, 1), b, b.begin());
    VX_CHECK(holds(a, { 1, 4, 2, 3 }) && holds(b, { 5, 6 }) && &*at(a, 1) == four);

    a.splice(a.end(), b);
    VX_CHECK(holds(a, { 1, 4, 2, 3, 5, 6 }) && holds(b, {}));
    a.splice(a.begin(), b);
    VX_CHECK(holds(a, { 1, 4, 2, 3, 5, 6 }));

    // a range into another list
    b.splice(b.end(), a, at(a, 1), at(a, 4));
    VX_CHECK(holds(a, { 1, 5, 6 }) && holds(b, { 4, 2, 3 }));
    b.splice(b.end(), a, a.begin(), a.begin());
    VX_CHECK(holds(b, { 4, 2, 3 }));

    // within one list
    b.splice(b.end(), b, b.begin());
    VX_CHECK(holds(b, { 2, 3, 4 }));
    b.splice(b.begin(), b, b.begin()); // already there
    b.splice(at(b, 1), b, b.begin());
    VX_CHECK(holds(b, { 2, 3, 4 }));
    b.splice(b.begin(), b, at(b, 1), b.end());
    VX_CHECK(holds(b, { 3, 4, 2 }));
}

VX_TEST_CASE(list_remove_and_unique)
{
    ints l{ 1, 1, 2, 3, 3, 3, 1, 1 };
    VX_CHECK(l.unique() == 4);
    VX_CHECK(holds(l, { 1, 2, 3, 1 }));

    // the value being removed is an element of the list
    VX_CHECK(l.remove(l.front()) == 2);
    VX_CHECK(holds(l, { 2, 3 }));
    VX_CHECK(l.remove(7) == 0);

    VX_CHECK(l.assign({ 1, 2, 3, 4, 5, 6 }));
    VX_CHECK(l.remove_if([](int v)
                 { return v % 2 == 0; }) == 3);
    VX_CHECK(holds(l, { 1, 3, 5 }));
    VX_CHECK(l.remove_if([](int)
                 { return true; }) == 3);
    VX_CHECK(holds(l, {}) && l.unique() == 0);

    // unique compares against the first element of each run
    VX_CHECK(l.assign({ 1, 2, 3, 10, 11 }));
    VX_CHECK(l.unique([](int a, int b)
                 { return b - a < 3; }) == 3);
    VX_CHECK(holds(l, { 1, 10 }));
}

VX_TEST_CASE(list_sort_merge_reverse)
{
    ints l{ 5, 2, 8, 1, 9, 2 };
    l.sort();
    VX_CHECK(holds(l, { 1, 2, 2, 5, 8, 9 }));
    l.sort([](int a, int b)
        { return a > b; });
    VX_CHECK(holds(l, { 9, 8, 5, 2, 2, 1 }));
    l.reverse();
    VX_CHECK(holds(l, { 1, 2, 2, 5, 8, 9 }));

    ints empty;
    empty.sort();
    empty.reverse();
    ints one{ 1 };
    one.sort();
    one.reverse();
    VX_CHECK(holds(empty, {}) && holds(one, { 1 }));

    // equal keys keep their order
    items s{
        { 2, 0 },
        { 1, 1 },
        { 2, 2 },
        { 1, 3 },
        { 0, 4 },
        { 2, 5 }
    };
    s.sort(key_less);
    VX_CHECK(has_items(s, { 4, 1, 3, 0, 2, 5 }));

    // on equal keys the elements of this list come first
    items a{
        { 1, 0 },
        { 3, 1 },
        { 5, 2 }
    };
    items b{
        { 0, 3 },
        { 3, 4 },
        { 6, 5 }
    };
    a.merge(b, key_less);
    VX_CHECK(has_items(a, { 3, 0, 1, 4, 2, 5 }) && b.empty());

    ints c;
    ints d{ 1, 2 };
    c.merge(d);
    VX_CHECK(holds(c, { 1, 2 }) && holds(d, {}));
    c.merge(d);
    c.merge(c);
    c.merge(ints{ 3, 4 });
    VX_CHECK(holds(c, { 1, 2, 3, 4 }));
}

VX_TEST_CASE(list_allocation_failure)
{
    {
        ints l{ 1, 2 };

        g_allocations_left = 0;
        VX_CHECK(!l.push_back(3));
        VX_CHECK(!l.push_front(3));
        VX_CHECK(!l.emplace_checked(l.end(), 3));
        VX_CHECK(!ints::create(2, 0));
        VX_CHECK(!ints::create(l));

        // fails part way through: nothing is added
        g_allocations_left = 2;
        VX_CHECK(!l.insert_checked(l.end(), 3, 7));
        g_allocations_left = 1;
        VX_CHECK(!l.assign(2, 7));
        g_allocations_left = 1;
        VX_CHECK(!l.resize(5));

        g_allocations_left = -1;
        VX_CHECK(holds(l, { 1, 2 }));
    }
    VX_CHECK(g_live_nodes == 0);
}

VX_TEST_CASE(list_object_lifetimes)
{
    tracked::live = 0;
    tracked::bad = 0;
    {
        tracked_list a{ 3, 1, 2 };
        tracked_list b(a);
        VX_CHECK(a.emplace_back(4));
        a.insert(a.begin(), 2, tracked(5));
        a.sort();
        a.unique();
        VX_CHECK(a.count() == 5 && tracked::live == 8);

        a.remove(tracked(5));
        a.pop_front();
        VX_CHECK(a.resize(1));
        a = b;
        a.merge(b);
        a = vx::move(b);
        a.clear();
        VX_CHECK(a.empty());
    }
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
    VX_CHECK(g_live_nodes == 0);
}

} // namespace test
} // namespace vx

int main()
{
    VX_RUN_TESTS();
    return 0;
}
