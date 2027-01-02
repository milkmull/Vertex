#include "vertex_test/os/tools.hpp"

#include "vertex/os/entropy.hpp"

#include <vector>

using namespace vx;

VX_TEST_CASE(test_entropy)
{
    // the larger ones need more than one call on some systems
    for (const size_t size : { size_t(1), size_t(7), size_t(256), size_t(257), size_t(1000000) })
    {
        std::vector<uint8_t> bytes(size + 1, 0);

        // Every byte must be written. One can be 0 by chance, but not each time.
        std::vector<bool> written(size, false);
        for (int i = 0; i < 20; ++i)
        {
            VX_CHECK(os::get_entropy(bytes.data(), size));
            for (size_t j = 0; j < size; ++j)
            {
                written[j] = written[j] || bytes[j] != 0;
            }
        }

        for (size_t j = 0; j < size; ++j)
        {
            VX_CHECK(written[j]);
        }
        VX_CHECK(bytes[size] == 0); // nothing past the end
    }

    uint8_t a[32] = {};
    uint8_t b[32] = {};
    VX_CHECK(os::get_entropy(a, 32) && os::get_entropy(b, 32));
    VX_CHECK(std::memcmp(a, b, 32) != 0);

    VX_CHECK(os::get_entropy(a, 0));
}

int main()
{
    return VX_RUN_TESTS();
}
