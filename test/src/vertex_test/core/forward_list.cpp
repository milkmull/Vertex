#include "vertex/core/container/forward_list.hpp"
#include "vertex_test/core/list_test_common.hpp"

namespace vx {
namespace test {

//=========================================================================
// helpers
//=========================================================================

using ints = basic_forward_list<int, test_allocator<int>>;
using items = basic_forward_list<item, test_allocator<item>>;
using tracked_list = basic_forward_list<tracked, test_allocator<tracked>>;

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

    return it == list.end();
}

// the element at position n - 1, or before_begin for 0
template <typename List>
typename List::iterator before(List& list, size_t n)
{
    auto it = list.before_begin();
    while (n--)
    {
        ++it;
    }
    return it;
}

//=========================================================================
// tests
//=========================================================================

VX_TEST_CASE(forward_list_construct)
{
    VX_CHECK(holds(ints(), {}));
    VX_CHECK(ints(3).count() == 3);
    VX_CHECK(holds(ints(3, 7), { 7, 7, 7 }));
    VX_CHECK(holds(ints{ 1, 2, 3 }, { 1, 2, 3 }));

    const int source[] = { 4, 5, 6 };
    VX_CHECK(holds(ints(source, source + 3), { 4, 5, 6 }));

    ints a{ 1, 2, 3 };
    ints b(a);
    VX_CHECK(holds(b, { 1, 2, 3 }) && holds(a, { 1, 2, 3 }));

    ints c(vx::move(a));
    VX_CHECK(holds(c, { 1, 2, 3 }) && holds(a, {}));
    VX_CHECK(a.push_front(9));
    VX_CHECK(holds(a, { 9 }));

    auto d = ints::create(2, 5);
    auto e = ints::create(vx::move(c));
    VX_CHECK(d && holds(d.value(), { 5, 5 }) && e && holds(e.value(), { 1, 2, 3 }));

    forward_list<int> with_default_allocator{ 1, 2 };
    VX_CHECK(holds(with_default_allocator, { 1, 2 }));
}

VX_TEST_CASE(forward_list_push_and_pop)
{
    ints l;
    auto r = l.push_front(2);
    VX_CHECK(r && *r.value() == 2);
    VX_CHECK(l.emplace_front(1));
    VX_CHECK(holds(l, { 1, 2 }) && l.front() == 1);

    // pushing an element of the list itself
    VX_CHECK(l.push_front(l.front()));
    VX_CHECK(holds(l, { 1, 1, 2 }));

    l.pop_front();
    l.pop_front();
    VX_CHECK(holds(l, { 2 }));
    l.pop_front();
    VX_CHECK(holds(l, {}));
}

VX_TEST_CASE(forward_list_insert_and_erase)
{
    ints l{ 1, 5 };

    VX_CHECK(*l.insert_after(l.begin(), 2) == 2);
    // the count and range forms return the last inserted element
    VX_CHECK(*l.insert_after(before(l, 2), 2, 9) == 9);
    VX_CHECK(holds(l, { 1, 2, 9, 9, 5 }));

    const int source[] = { 3, 4 };
    VX_CHECK(*l.insert_after(before(l, 4), source, source + 2) == 4);
    VX_CHECK(holds(l, { 1, 2, 9, 9, 3, 4, 5 }));

    VX_CHECK(l.insert_after(l.begin(), 0, 7) == l.begin());
    VX_CHECK(l.insert_after(l.begin(), source, source) == l.begin());

    auto r = l.insert_after_checked(before(l, 7), { 6, 7 });
    VX_CHECK(r && *r.value() == 7);
    VX_CHECK(*l.emplace_after(l.before_begin(), 0) == 0);
    VX_CHECK(holds(l, { 0, 1, 2, 9, 9, 3, 4, 5, 6, 7 }));

    VX_CHECK(*l.erase_after(before(l, 3)) == 9);
    VX_CHECK(*l.erase_after(before(l, 3)) == 3);
    VX_CHECK(holds(l, { 0, 1, 2, 3, 4, 5, 6, 7 }));

    // erases the open range (first, last)
    VX_CHECK(*l.erase_after(l.begin(), before(l, 7)) == 6);
    VX_CHECK(holds(l, { 0, 6, 7 }));
    l.erase_after(l.begin(), before(l, 2));
    l.erase_after(l.begin(), l.begin());
    VX_CHECK(holds(l, { 0, 6, 7 }));
    VX_CHECK(l.erase_after(l.before_begin(), l.end()) == l.end());
    VX_CHECK(holds(l, {}));
}

VX_TEST_CASE(forward_list_assign_and_resize)
{
    ints l{ 1, 2, 3 };
    const int* first_node = &l.front();

    VX_CHECK(l.assign({ 4, 5 }));
    VX_CHECK(holds(l, { 4, 5 }) && &l.front() == first_node);
    VX_CHECK(l.assign({ 6, 7, 8, 9 }));
    VX_CHECK(holds(l, { 6, 7, 8, 9 }) && &l.front() == first_node);

    // the value may be an element of the list
    VX_CHECK(l.assign(3, l.front()));
    VX_CHECK(holds(l, { 6, 6, 6 }));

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

VX_TEST_CASE(forward_list_swap_and_compare)
{
    ints a{ 1, 2, 3 };
    ints b{ 4 };
    swap(a, b);
    VX_CHECK(holds(a, { 4 }) && holds(b, { 1, 2, 3 }));
    b.swap(b);
    VX_CHECK(holds(b, { 1, 2, 3 }));

    VX_CHECK((ints{ 1, 2 } == ints{ 1, 2 }));
    VX_CHECK((ints{ 1, 2 } != ints{ 1, 3 }));
    VX_CHECK((ints{ 1, 2 } != ints{ 1 }));
    VX_CHECK((ints{ 1, 2 } < ints{ 1, 3 }));
    VX_CHECK((ints{ 1 } < ints{ 1, 0 }));
    VX_CHECK((ints{ 2 } > ints{ 1, 9 }));
    VX_CHECK((ints{} <= ints{}) && (ints{} >= ints{}));

    ints::const_iterator c = a.begin();
    VX_CHECK(c == a.begin() && a.begin() == c && c != a.end());
}

VX_TEST_CASE(forward_list_splice)
{
    ints a{ 1, 2, 3 };
    ints b{ 4, 5, 6 };
    const int* five = &*before(b, 2);

    // moves the element after the iterator
    a.splice_after(a.begin(), b, b.begin());
    VX_CHECK(holds(a, { 1, 5, 2, 3 }) && holds(b, { 4, 6 }) && &*before(a, 2) == five);

    a.splice_after(before(a, 4), b);
    VX_CHECK(holds(a, { 1, 5, 2, 3, 4, 6 }) && holds(b, {}));
    a.splice_after(a.begin(), b);
    VX_CHECK(holds(a, { 1, 5, 2, 3, 4, 6 }));

    // the open range (first, last)
    b.splice_after(b.before_begin(), a, a.begin(), before(a, 5));
    VX_CHECK(holds(a, { 1, 4, 6 }) && holds(b, { 5, 2, 3 }));
    b.splice_after(b.before_begin(), a, a.begin(), before(a, 2));
    VX_CHECK(holds(b, { 5, 2, 3 }));

    // within one list
    b.splice_after(before(b, 3), b, b.before_begin());
    VX_CHECK(holds(b, { 2, 3, 5 }));
    b.splice_after(b.before_begin(), b, b.before_begin()); // already there
    b.splice_after(b.begin(), b, b.before_begin());
    VX_CHECK(holds(b, { 2, 3, 5 }));
    b.splice_after(b.before_begin(), b, b.begin(), b.end());
    VX_CHECK(holds(b, { 3, 5, 2 }));
}

VX_TEST_CASE(forward_list_remove_and_unique)
{
    ints l{ 1, 1, 2, 3, 3, 3, 1, 1 };
    VX_CHECK(l.unique() == 4);
    VX_CHECK(holds(l, { 1, 2, 3, 1 }));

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

    VX_CHECK(l.assign({ 1, 2, 3, 10, 11 }));
    VX_CHECK(l.unique([](int a, int b)
                 { return b - a < 3; }) == 3);
    VX_CHECK(holds(l, { 1, 10 }));
}

VX_TEST_CASE(forward_list_sort_merge_reverse)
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
    c.merge(ints{ 0, 4 });
    VX_CHECK(holds(c, { 0, 1, 2, 4 }));
}

VX_TEST_CASE(forward_list_allocation_failure)
{
    {
        ints l{ 1, 2 };

        g_allocations_left = 0;
        VX_CHECK(!l.push_front(3));
        VX_CHECK(!l.emplace_after_checked(l.begin(), 3));
        VX_CHECK(!ints::create(2, 0));
        VX_CHECK(!ints::create(l));

        g_allocations_left = 2;
        VX_CHECK(!l.insert_after_checked(l.begin(), 3, 7));
        g_allocations_left = 1;
        VX_CHECK(!l.insert_after_checked(l.begin(), { 7, 8 }));
        g_allocations_left = 1;
        VX_CHECK(!l.assign(2, 7));
        g_allocations_left = 1;
        VX_CHECK(!l.resize(5));

        g_allocations_left = -1;
        VX_CHECK(holds(l, { 1, 2 }));
    }
    VX_CHECK(g_live_nodes == 0);
}

VX_TEST_CASE(forward_list_object_lifetimes)
{
    tracked::live = 0;
    tracked::bad = 0;
    {
        tracked_list a{ 3, 1, 2 };
        tracked_list b(a);
        VX_CHECK(a.emplace_front(4));
        a.insert_after(a.begin(), 2, tracked(5));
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
