#include <memory>
#include <vector>

#include "vertex/core/memory/to_address.hpp"
#include "vertex_test/test.hpp"

namespace {

struct with_arrow
{
    int* p;

    constexpr int* operator->() const
    { return p; }
};

struct with_ptr
{
    int* p;

    constexpr int* ptr() const
    { return p; }
};

// .ptr() must win over operator->
struct with_both
{
    int* from_ptr;
    int* from_arrow;

    constexpr int* ptr() const
    { return from_ptr; }

    constexpr int* operator->() const
    { return from_arrow; }
};

// unwraps through more than one level
struct nested
{
    with_arrow inner;

    constexpr with_arrow operator->() const
    { return inner; }
};

int g_value = 1;
int g_other = 2;

} // namespace

VX_TEST_CASE(test_raw_pointer)
{
    VX_STATIC_CHECK(vx::mem::to_address(&g_value) == &g_value);

    int* null = nullptr;
    VX_CHECK(vx::mem::to_address(null) == nullptr);
}

VX_TEST_CASE(test_fancy_pointer)
{
    VX_STATIC_CHECK(vx::mem::to_address(with_arrow{ &g_value }) == &g_value);
    VX_STATIC_CHECK(vx::mem::to_address(with_ptr{ &g_value }) == &g_value);
    VX_STATIC_CHECK(vx::mem::to_address(with_both{ &g_value, &g_other }) == &g_value);
    VX_STATIC_CHECK(vx::mem::to_address(nested{ { &g_value } }) == &g_value);
}

VX_TEST_CASE(test_std_types)
{
    std::vector<int> v = { 1, 2, 3 };
    VX_CHECK(vx::mem::to_address(v.begin()) == v.data());

    std::unique_ptr<int> u(new int(4));
    VX_CHECK(vx::mem::to_address(u) == u.get());
}

#if defined(__cpp_lib_to_address)

// must not dereference, which checked iterators catch (_ITERATOR_DEBUG_LEVEL, _GLIBCXX_DEBUG)
VX_TEST_CASE(test_std_end_iterator)
{
    std::vector<int> v(3);
    VX_CHECK(vx::mem::to_address(v.end()) == v.data() + 3);

    std::vector<int> empty;
    VX_CHECK(vx::mem::to_address(empty.begin()) == vx::mem::to_address(empty.end()));
}

#endif

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
