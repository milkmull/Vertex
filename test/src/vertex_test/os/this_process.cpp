#include "vertex_test/os/process_tools.hpp"

#include "vertex/os/this_process.hpp"

using namespace vx;
using namespace vx::os;

VX_TEST_CASE(test_id)
{
    VX_CHECK(is_valid_process_id(this_process::get_pid()));
    VX_CHECK(!is_valid_process_id(invalid_process_id));
    VX_CHECK(this_process::get_pid() == this_process::get_pid());
}

static result end(const strings& args)
{
    command c(args);
    return run(c);
}

static bool cleaned_up(const result& r)
{
    return split(r.out) == strings{ N("cleaned up") };
}

VX_TEST_CASE(test_exit)
{
    for (const native_cstring how : { N("return"), N("exit") })
    {
        result r = end({ how, N("0") });
        VX_CHECK(r.code == exit_success && cleaned_up(r));
        r = end({ how, N("1") });
        VX_CHECK(r.code == exit_failure && cleaned_up(r));
        r = end({ how, N("255") });
        VX_CHECK(r.code == 255 && cleaned_up(r));
    }

    const result r = end({ N("exit_now"), N("5") });
    VX_CHECK(r.code == 5 && r.out.empty());
}

VX_TEST_CASE(test_abort)
{
    const result r = end({ N("abort") });
    VX_CHECK(r.started && r.code != exit_success && r.out.empty());
#if !defined(VX_OS_WINDOWS)
    VX_CHECK(r.code == 128 + 6); // SIGABRT
#endif
}

int main()
{
    return VX_RUN_TESTS();
}
