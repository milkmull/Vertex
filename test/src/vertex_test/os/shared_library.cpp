#include "vertex_test/os/tools.hpp"

#include "vertex/os/shared_library.hpp"

#include <cstdio>

#if defined(VX_OS_WINDOWS)
    #define NOMINMAX
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#endif

using namespace vx;
using namespace vx::os;

static const native_string library = to_native_path(N(VX_TEST_LIBRARY));

VX_TEST_CASE(test_load)
{
    shared_library::native_handle h;
    VX_CHECK(shared_library::load(h, library.c_str()));
    VX_CHECK(shared_library::is_valid_handle(h));

    using add_t = int (*)(int, int);
    const add_t add = reinterpret_cast<add_t>(shared_library::get_symbol(h, "add"));
    VX_CHECK(add != nullptr && add(2, 3) == 5);

    VX_CHECK(shared_library::get_symbol(h, "no_such_symbol") == nullptr);
    shared_library::free(h);
}

VX_TEST_CASE(test_reference_count)
{
    shared_library::native_handle a;
    shared_library::native_handle b;
    VX_CHECK(shared_library::load(a, library.c_str()));
    VX_CHECK(shared_library::load(b, library.c_str()));
    VX_CHECK(a == b);

    int* const counter = static_cast<int*>(shared_library::get_symbol(a, "counter"));
    VX_CHECK(counter != nullptr);
    *counter = 7;

    // still loaded, because of the other reference
    shared_library::free(a);
    VX_CHECK(*static_cast<int*>(shared_library::get_symbol(b, "counter")) == 7);
    shared_library::free(b);
}

VX_TEST_CASE(test_errors)
{
    shared_library::native_handle h;
    VX_CHECK(shared_library::load(h, N("vx_no_such_library")) == err::resource_not_found);
    VX_CHECK(!shared_library::is_valid_handle(h));
    VX_CHECK(shared_library::load(h, N("./vx_no_such_directory/library")) == err::resource_not_found);
    VX_CHECK(shared_library::load(h, nullptr) == err::invalid_argument);

    // exists, but is not a library
    write_file(N("./vx_test_not_a_library.dll"), "text");
    VX_CHECK(!shared_library::load(h, N("./vx_test_not_a_library.dll")));
    VX_CHECK(!shared_library::is_valid_handle(h));
    std::remove("vx_test_not_a_library.dll");
}

int main()
{
#if defined(VX_OS_WINDOWS)
    ::SetErrorMode(SEM_FAILCRITICALERRORS); // no dialog for the file that is not a library
#endif
    return VX_RUN_TESTS();
}
