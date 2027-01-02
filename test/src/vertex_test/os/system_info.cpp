#include "vertex_test/os/tools.hpp"

#include "vertex/os/system_info.hpp"

using namespace vx;

VX_TEST_CASE(test_system_info)
{
    os::version v{};
    VX_CHECK(os::get_version(v));
    VX_CHECK(v.major != 0);

    VX_CHECK(os::get_processor_count() >= 1);

    const size_t page = os::get_page_size();
    VX_CHECK(page >= 4096 && (page & (page - 1)) == 0);

    VX_CHECK(os::get_name()[0] != '\0');
    VX_CHECK(std::string(os::get_name()) != "Dummy");
}

// To compare with what the system itself says
static void print_info()
{
    os::version v{};
    os::get_version(v);
    VX_MESSAGE("System:     %s %u.%u.%u", os::get_name(), v.major, v.minor, v.patch);
    VX_MESSAGE("Processors: %u", os::get_processor_count());
    VX_MESSAGE("Page size:  %zu", os::get_page_size());
}

int main()
{
    print_info();
    return VX_RUN_TESTS();
}
