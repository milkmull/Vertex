#include "vertex/config/attributes.hpp"
#include "vertex/config/cxx_features.hpp"
#include "vertex/config/os.hpp"
#include "vertex/config/sanitizers.hpp"
#include "vertex/config/simd.hpp"
#include "vertex/config/version_number.hpp"
#include "vertex_test/test.hpp"

//=============================================================================
// Version numbers
//=============================================================================

// Apple's format: 13.4.1 -> 130401
VX_STATIC_CHECK(VX_DETAIL_MAKE_VERSION_NUMBER_10_VVRRPP(130401) == VX_VERSION_NUMBER(13, 4, 1));
VX_STATIC_CHECK(VX_DETAIL_MAKE_VERSION_NUMBER_10_VVRRPP(90000) == VX_VERSION_NUMBER(9, 0, 0));

//=============================================================================
// Detection
//=============================================================================

#if defined(VX_OS_ANDROID) && !defined(VX_OS_LINUX)
    #error "VX_OS_ANDROID must be set alongside VX_OS_LINUX"
#endif

#if (defined(__GNUC__) || defined(__clang__)) && VX_SIMD_X86_HAVE_FMA && !defined(__FMA__)
    #error "FMA reported without compiler support"
#endif

//=============================================================================
// Attributes
//=============================================================================

struct empty_a
{};

struct empty_b
{};

struct VX_EMPTY_BASES empty_bases : empty_a, empty_b
{
    int x;
};

VX_STATIC_CHECK(sizeof(empty_bases) == sizeof(int));

struct empty_member
{
    VX_NO_UNIQUE_ADDRESS empty_a a;
    int x;
};

#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
VX_STATIC_CHECK(sizeof(empty_member) == sizeof(int));
#endif

constexpr const int& identity(const int& x VX_LIFETIMEBOUND) noexcept
{
    return x;
}

static int branch(const int x) noexcept
{
    if (VX_LIKELY(x > 0))
    {
        return 1;
    }
    else if (VX_UNLIKELY(x < 0))
    {
        return -1;
    }

    return 0;
}

VX_TEST_CASE(test_attributes)
{
    const int x = 5;
    VX_CHECK(&identity(x) == &x);

    VX_CHECK(branch(2) == 1);
    VX_CHECK(branch(-2) == -1);
    VX_CHECK(branch(0) == 0);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
