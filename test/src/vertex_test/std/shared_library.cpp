#include "vertex_test/test.hpp"

#include "vertex/base/utility.hpp"
#include "vertex/std/shared_library.hpp"
#include "vertex/std/string/string.hpp"

using namespace vx;

#define NATIVE(x) VX_OS_NATIVE_LITERAL(x)

VX_TEST_CASE(test_shared_library)
{
    vx::shared_library a;
    VX_CHECK(!a.is_valid());
    VX_CHECK(a.load(NATIVE(VX_TEST_LIBRARY)));

    vx::shared_library b = vx::move(a);
    VX_CHECK(!a.is_valid() && b.is_valid());

    using add_t = int (*)(int, int);
    const add_t add = b.get<add_t>("add");
    VX_CHECK(add != nullptr && add(2, 3) == 5);

    VX_CHECK(!b.reload(NATIVE("vx_no_such_library"))); // closes the old one first
    VX_CHECK(!b.is_valid());

    // also takes other strings
    VX_CHECK(b.load(VX_TEST_LIBRARY));
    VX_CHECK(b.reload(vx::string(VX_TEST_LIBRARY)));
    VX_CHECK(b.reload(vx::string_view(VX_TEST_LIBRARY)));
    VX_CHECK(b.reload(u"vx_no_such_library") == err::resource_not_found);
    VX_CHECK(b.load(vx::string_view("a\0b", 3)) == err::invalid_argument);
}

int main()
{
    return VX_RUN_TESTS();
}
