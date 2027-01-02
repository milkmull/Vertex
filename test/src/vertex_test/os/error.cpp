#include "vertex_test/os/tools.hpp"

#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/traits/is_constructible.hpp"
#include "vertex/os/error_code.hpp"
#include "vertex/os/error_format.hpp"
#include "vertex/os/error_info.hpp"

#if defined(VX_OS_WINDOWS)
    #define NOMINMAX
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#else
    #include <errno.h>
#endif

using namespace vx;
using namespace vx::os;

#if defined(VX_OS_WINDOWS)
static constexpr native_error not_found = ERROR_FILE_NOT_FOUND;
#else
static constexpr native_error not_found = ENOENT;
#endif

VX_TEST_CASE(test_to_error_code)
{
    struct
    {
        long native;
        err::code expected;
    } const tests[] = {
        { 0,                         err::none                    },
#if defined(VX_OS_WINDOWS)
        { ERROR_FILE_NOT_FOUND,      err::resource_not_found      },
        { ERROR_PATH_NOT_FOUND,      err::resource_not_found      },
        { ERROR_ALREADY_EXISTS,      err::resource_already_exists },
        { ERROR_FILE_EXISTS,         err::resource_already_exists },
        { ERROR_ACCESS_DENIED,       err::permission_denied       },
        { ERROR_SHARING_VIOLATION,   err::permission_denied       },
        { ERROR_OUTOFMEMORY,         err::out_of_memory           },
        { ERROR_INSUFFICIENT_BUFFER, err::size_error              },
        { ERROR_NEGATIVE_SEEK,       err::out_of_range            },
        { ERROR_INVALID_PARAMETER,   err::invalid_argument        },
        { ERROR_INVALID_HANDLE,      err::invalid_argument        },
        { ERROR_BAD_EXE_FORMAT,      err::unsupported_format      },
        { ERROR_NOT_SUPPORTED,       err::unsupported_operation   },
        { ERROR_HANDLE_EOF,          err::eof                     },
#else
        { ENOENT, err::resource_not_found },
        { EEXIST, err::resource_already_exists },
        { EACCES, err::permission_denied },
        { EPERM, err::permission_denied },
        { ENOMEM, err::out_of_memory },
        { ERANGE, err::size_error },
        { EINVAL, err::invalid_argument },
        { EBADF, err::invalid_argument },
        { EISDIR, err::invalid_argument },
        { ENOEXEC, err::unsupported_format },
        { ENOTSUP, err::unsupported_operation },
        { EOPNOTSUPP, err::unsupported_operation },
        { ENOSYS, err::unsupported_operation },
#endif
        { 999999,                    err::system_error            },
    };

    for (const auto& t : tests)
    {
        VX_CHECK(to_error_code(static_cast<native_error>(t.native)) == t.expected);
    }
}

VX_TEST_CASE(test_last_error)
{
    set_last_error(not_found);
    VX_CHECK(get_last_error() == not_found);
    clear_last_error();
    VX_CHECK(get_last_error() == no_error());
}

VX_TEST_CASE(test_format)
{
    native_char text[512];
    const size_t size = format_error(not_found, text, 512);
    VX_CHECK(size > 4 && size < 512);

    // no line break or padding at the end
    const native_char last = text[size - 1];
    VX_CHECK(last != N('\n') && last != N('\r') && last != N(' '));

    // cut short, without writing past the end
    native_char truncated[5] = { N('#'), N('#'), N('#'), N('#'), N('#') };
    VX_CHECK(format_error(not_found, truncated, 4) == 4);
    VX_CHECK(native_string(truncated, 4) == native_string(text, 4));
    VX_CHECK(truncated[4] == N('#'));

    VX_CHECK(format_error(not_found, text, 0) == 0);
    VX_CHECK(format_error(not_found, nullptr, 512) == 0);

    set_last_error(not_found);
    native_char again[512];
    VX_CHECK(format_last_error(again, 512) == size);
    VX_CHECK(native_string(again, size) == native_string(text, size));
}

VX_TEST_CASE(test_error_info)
{
    // the two are true in opposite cases
    VX_CHECK(!error_info{});
    VX_CHECK(success_info{});
    VX_CHECK(error_info{}.native() == no_error());

    const error_info e(err::resource_not_found, not_found);
    VX_CHECK(e);
    VX_CHECK(e == err::resource_not_found && err::resource_not_found == e);
    VX_CHECK(e != err::failed);
    VX_CHECK(e.native() == not_found);
    VX_CHECK(e.message() != nullptr && e.message()[0] != '\0');

    // converting keeps the native code
    const success_info s = e;
    VX_CHECK(!s && s == err::resource_not_found && s.native() == not_found);
    const error_info back = s;
    VX_CHECK(back == e && back.native() == not_found);

    // comparing ignores it
    VX_CHECK(e == error_info(err::resource_not_found));

    const error plain = e;
    VX_CHECK(plain.value() == e.value());
}

// The return macros make a vx::error, which these have to take
static success_info returns_success_info(bool fail)
{
    VX_RET_ERR_IF(fail, err::size_error);
    return {};
}

static expected<int, error_info> returns_expected(bool fail)
{
    VX_RET_UNEXPECTED_ERR_IF(fail, err::size_error);
    return 1;
}

VX_TEST_CASE(test_return_macros)
{
    VX_CHECK(returns_success_info(false));
    VX_CHECK(!returns_success_info(true));
    VX_CHECK(returns_success_info(true) == err::size_error);
    VX_CHECK(returns_success_info(true).native() == no_error());

    VX_CHECK(returns_expected(false).value() == 1);
    VX_CHECK(!returns_expected(true).has_value());
    VX_CHECK(returns_expected(true).error() == err::size_error);

    // only from an error that converts
    VX_STATIC_CHECK((!traits::is_constructible<expected<int, error_info>, unexpected<const char*>>::value));
}

int main()
{
    return VX_RUN_TESTS();
}
