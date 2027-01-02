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

int main()
{
    return VX_RUN_TESTS();
}
