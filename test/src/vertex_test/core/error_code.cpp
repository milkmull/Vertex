#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <utility>

#include "vertex/core/error/error_code.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

constexpr bool streq(const char* a, const char* b) noexcept
{
    while (*a && *a == *b)
    {
        ++a;
        ++b;
    }
    return *a == *b;
}

struct code_info
{
    err::code code;
    const char* text;
};

// Listed in enum order. If you add an enumerator, add it here too: the
// compile-time checks below fail until the enum, this table and the string
// table in code_to_string all agree.
constexpr code_info k_codes[] = {
    { err::none,                    ""                        },
    { err::failed,                  "failed"                  },
    { err::runtime_error,           "runtime error"           },
    { err::not_configured,          "not configured"          },
    { err::out_of_range,            "out of range"            },
    { err::out_of_memory,           "out of memory"           },
    { err::size_error,              "size error"              },
    { err::invalid_data,            "invalid data"            },
    { err::invalid_argument,        "invalid argument"        },
    { err::unsupported_format,      "unsupported format"      },
    { err::unsupported_conversion,  "unsupported conversion"  },
    { err::unsupported_operation,   "unsupported operation"   },
    { err::resource_not_found,      "resource not found"      },
    { err::resource_already_exists, "resource already exists" },
    { err::permission_denied,       "permission denied"       },
    { err::eof,                     "eof"                     },
    { err::system_error,            "system error"            },
};

constexpr size_t k_code_count = sizeof(k_codes) / sizeof(k_codes[0]);

constexpr bool codes_are_sequential()
{
    for (size_t i = 0; i < k_code_count; ++i)
    {
        if (static_cast<size_t>(k_codes[i].code) != i)
        {
            return false;
        }
    }
    return true;
}

constexpr bool strings_match_table()
{
    for (size_t i = 0; i < k_code_count; ++i)
    {
        if (!streq(err::code_to_string(k_codes[i].code), k_codes[i].text))
        {
            return false;
        }
    }
    return true;
}

// Properties shared by error and success.
template <typename T>
constexpr bool wrapper_traits_ok()
{
    return sizeof(T) == sizeof(error_type) && std::is_standard_layout<T>::value &&
        std::is_trivially_copyable<T>::value && std::is_trivially_destructible<T>::value &&
        std::is_nothrow_default_constructible<T>::value && std::is_nothrow_copy_constructible<T>::value &&
        std::is_nothrow_move_constructible<T>::value && std::is_nothrow_copy_assignable<T>::value &&
        std::is_nothrow_move_assignable<T>::value &&

        // raw integers are explicit, enumerators are implicit
        std::is_nothrow_constructible<T, error_type>::value && !std::is_convertible<error_type, T>::value &&
        std::is_nothrow_constructible<T, err::code>::value && std::is_convertible<err::code, T>::value &&

        // only an explicit conversion to bool
        std::is_constructible<bool, T>::value && !std::is_convertible<T, bool>::value &&
        !std::is_convertible<T, error_type>::value;
}

// Takes an error by const& so we can check implicit conversion from code.
bool takes_error(const err::error& e)
{
    return e.value() == err::failed;
}

bool takes_success(const err::success& s)
{
    return s.value() == err::none;
}

//=========================================================================
// compile-time checks
//=========================================================================

// enum
VX_STATIC_CHECK(k_code_count == static_cast<size_t>(err::_count));
VX_STATIC_CHECK(codes_are_sequential());
VX_STATIC_CHECK(err::none == 0);
VX_STATIC_CHECK(err::failed == 1);
VX_STATIC_CHECK((std::is_same<std::underlying_type<err::code>::type, error_type>::value));
VX_STATIC_CHECK(std::is_unsigned<error_type>::value && sizeof(error_type) == 4);

// code_to_string
VX_STATIC_CHECK(strings_match_table());
VX_STATIC_CHECK(streq(err::code_to_string(static_cast<err::code>(err::_count)), ""));
VX_STATIC_CHECK(streq(err::code_to_string(static_cast<err::code>(1000)), ""));
VX_STATIC_CHECK(streq(err::code_to_string(static_cast<err::code>(0xFFFFFFFFu)), ""));
VX_STATIC_CHECK(noexcept(err::code_to_string(err::failed)));

// aliases
VX_STATIC_CHECK((std::is_same<vx::error, err::error>::value));
VX_STATIC_CHECK((std::is_same<vx::success, err::success>::value));
VX_STATIC_CHECK((!std::is_same<err::error, err::success>::value));

// wrapper traits
VX_STATIC_CHECK(wrapper_traits_ok<err::error>());
VX_STATIC_CHECK(wrapper_traits_ok<err::success>());

// error <-> success conversions are implicit and nothrow
VX_STATIC_CHECK((std::is_convertible<err::error, err::success>::value));
VX_STATIC_CHECK((std::is_convertible<err::success, err::error>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<err::error, const err::success&>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<err::success, const err::error&>::value));

// noexcept on the members
VX_STATIC_CHECK(noexcept(std::declval<const err::error&>().value()));
VX_STATIC_CHECK(noexcept(std::declval<const err::error&>().message()));
VX_STATIC_CHECK(noexcept(static_cast<bool>(std::declval<const err::error&>())));
VX_STATIC_CHECK(noexcept(static_cast<bool>(std::declval<const err::success&>())));
VX_STATIC_CHECK(noexcept(std::declval<const err::error&>() == std::declval<const err::error&>()));
VX_STATIC_CHECK(noexcept(std::declval<const err::error&>() != std::declval<const err::error&>()));
VX_STATIC_CHECK(noexcept(std::declval<const err::error&>() == err::failed));
VX_STATIC_CHECK(noexcept(err::failed == std::declval<const err::error&>()));
VX_STATIC_CHECK(noexcept(std::declval<const err::success&>() == std::declval<const err::success&>()));

// constexpr use
constexpr err::error k_default_error{};
constexpr err::error k_failed_error(err::failed);
constexpr err::success k_default_success{};
constexpr err::success k_failed_success(err::failed);

VX_STATIC_CHECK(k_default_error.value() == 0);
VX_STATIC_CHECK(!k_default_error);
VX_STATIC_CHECK(streq(k_default_error.message(), ""));

VX_STATIC_CHECK(k_failed_error.value() == err::failed);
VX_STATIC_CHECK(static_cast<bool>(k_failed_error));
VX_STATIC_CHECK(streq(k_failed_error.message(), "failed"));

VX_STATIC_CHECK(k_default_success.value() == 0);
VX_STATIC_CHECK(static_cast<bool>(k_default_success));

VX_STATIC_CHECK(k_failed_success.value() == err::failed);
VX_STATIC_CHECK(!k_failed_success);

VX_STATIC_CHECK(k_failed_error == k_failed_error);
VX_STATIC_CHECK(k_failed_error != k_default_error);
VX_STATIC_CHECK(k_failed_error == err::failed);
VX_STATIC_CHECK(err::failed == k_failed_error);
VX_STATIC_CHECK(k_default_error == err::none);
VX_STATIC_CHECK(k_failed_success == err::failed);
VX_STATIC_CHECK(k_default_success != k_failed_success);

constexpr err::success k_success_from_error(k_failed_error);
constexpr err::error k_error_from_success = k_failed_success;
constexpr err::success k_success_cast = static_cast<err::success>(k_failed_error);
VX_STATIC_CHECK(k_success_from_error.value() == err::failed);
VX_STATIC_CHECK(k_error_from_success.value() == err::failed);
VX_STATIC_CHECK(k_success_cast.value() == err::failed);

} // namespace

//=========================================================================
// code_to_string
//=========================================================================

VX_TEST_CASE(err_code_to_string)
{
    VX_SECTION("every code maps to its text");
    for (size_t i = 0; i < k_code_count; ++i)
    {
        const char* const s = err::code_to_string(k_codes[i].code);
        const bool ok = s != nullptr && std::strcmp(s, k_codes[i].text) == 0;
        if (!ok)
        {
            VX_MESSAGE("  failing code: %u", static_cast<unsigned>(k_codes[i].code));
        }
        VX_CHECK(ok);
    }

    VX_SECTION("none is the empty string, every other code is not");
    VX_CHECK(err::code_to_string(err::none)[0] == '\0');
    for (size_t i = 1; i < k_code_count; ++i)
    {
        VX_CHECK(err::code_to_string(k_codes[i].code)[0] != '\0');
    }

    VX_SECTION("strings are unique");
    for (size_t i = 0; i < k_code_count; ++i)
    {
        for (size_t j = i + 1; j < k_code_count; ++j)
        {
            const bool ok = std::strcmp(err::code_to_string(k_codes[i].code), err::code_to_string(k_codes[j].code)) != 0;
            if (!ok)
            {
                VX_MESSAGE("  duplicate text for codes %zu and %zu", i, j);
            }
            VX_SOFT_CHECK(ok);
        }
    }

    VX_SECTION("out-of-range values fall back to the empty string");
    {
        const err::code bad[] = {
            static_cast<err::code>(err::_count),
            static_cast<err::code>(err::_count + 1),
            static_cast<err::code>(1000),
            static_cast<err::code>(0xFFFFFFFFu),
        };

        for (const err::code c : bad)
        {
            const char* const s = err::code_to_string(c);
            VX_CHECK(s != nullptr);
            VX_CHECK(s[0] == '\0');
        }
    }
}

//=========================================================================
// error
//=========================================================================

VX_TEST_CASE(err_error)
{
    VX_SECTION("default is no error");
    {
        const err::error e;
        VX_CHECK(e.value() == 0);
        VX_CHECK(!e);
        VX_CHECK(e == err::none);
        VX_CHECK(std::strcmp(e.message(), "") == 0);
    }

    VX_SECTION("from code");
    {
        const err::error e(err::out_of_memory);
        VX_CHECK(e.value() == static_cast<error_type>(err::out_of_memory));
        VX_CHECK(e);
        VX_CHECK(std::strcmp(e.message(), "out of memory") == 0);
    }

    VX_SECTION("from code none is not an error");
    {
        const err::error e(err::none);
        VX_CHECK(!e);
        VX_CHECK(e.value() == 0);
    }

    VX_SECTION("from raw value (explicit)");
    {
        const err::error e(static_cast<error_type>(err::invalid_argument));
        VX_CHECK(e == err::invalid_argument);
        VX_CHECK(std::strcmp(e.message(), "invalid argument") == 0);
    }

    VX_SECTION("implicit from code");
    {
        const err::error e = err::eof;
        VX_CHECK(e.value() == static_cast<error_type>(err::eof));

        VX_CHECK(takes_error(err::failed));
        VX_CHECK(!takes_error(err::eof));
    }

    VX_SECTION("unknown values are kept but have no message");
    {
        const err::error e(999u);
        VX_CHECK(e.value() == 999u);
        VX_CHECK(e); // any non-zero value counts as an error
        VX_CHECK(std::strcmp(e.message(), "") == 0);

        const err::error max_value(0xFFFFFFFFu);
        VX_CHECK(max_value.value() == 0xFFFFFFFFu);
        VX_CHECK(max_value);
    }

    VX_SECTION("copy, move and assignment");
    {
        const err::error a(err::runtime_error);

        err::error b(a);
        VX_CHECK(b == a);

        err::error c(std::move(b));
        VX_CHECK(c == a);

        err::error d;
        VX_CHECK(!d);
        d = a;
        VX_CHECK(d == a);

        d = err::error(err::size_error);
        VX_CHECK(d == err::size_error);

        d = err::none; // implicit from code, then assign
        VX_CHECK(!d);
    }

    VX_SECTION("usable in a condition");
    {
        const err::error none_error;
        const err::error some_error(err::failed);

        int hits = 0;
        if (none_error)
        {
            hits += 1;
        }
        if (some_error)
        {
            hits += 10;
        }
        VX_CHECK(hits == 10);
    }
}

//=========================================================================
// success
//=========================================================================

VX_TEST_CASE(err_success)
{
    VX_SECTION("default is success");
    {
        const err::success s;
        VX_CHECK(s.value() == 0);
        VX_CHECK(s);
        VX_CHECK(s == err::none);
        VX_CHECK(std::strcmp(s.message(), "") == 0);
    }

    VX_SECTION("from code");
    {
        const err::success s(err::permission_denied);
        VX_CHECK(s.value() == static_cast<error_type>(err::permission_denied));
        VX_CHECK(!s);
        VX_CHECK(std::strcmp(s.message(), "permission denied") == 0);
    }

    VX_SECTION("from code none is success");
    {
        const err::success s(err::none);
        VX_CHECK(s);
    }

    VX_SECTION("from raw value (explicit)");
    {
        const err::success s(static_cast<error_type>(err::not_configured));
        VX_CHECK(s == err::not_configured);
        VX_CHECK(!s);
    }

    VX_SECTION("implicit from code");
    {
        VX_CHECK(takes_success(err::none));
        VX_CHECK(!takes_success(err::failed));
    }

    VX_SECTION("unknown values are not success");
    {
        const err::success s(999u);
        VX_CHECK(s.value() == 999u);
        VX_CHECK(!s);
        VX_CHECK(std::strcmp(s.message(), "") == 0);
    }

    VX_SECTION("copy, move and assignment");
    {
        const err::success a(err::failed);

        err::success b(a);
        VX_CHECK(b == a);

        err::success c(std::move(b));
        VX_CHECK(c == a);

        err::success d;
        d = a;
        VX_CHECK(d == a);
        VX_CHECK(!d);
    }
}

//=========================================================================
// error <-> success conversion
//=========================================================================

VX_TEST_CASE(err_conversion)
{
    // The numeric value is preserved; the meaning of bool is not inverted.

    VX_SECTION("error to success keeps the value");
    {
        const err::error e(err::out_of_range);
        const err::success s(e);
        VX_CHECK(s.value() == e.value());
        VX_CHECK(!s); // still not a success
    }

    VX_SECTION("success to error keeps the value");
    {
        const err::success s(err::invalid_data);
        const err::error e(s);
        VX_CHECK(e.value() == s.value());
        VX_CHECK(e); // still an error
    }

    VX_SECTION("none stays none in both directions");
    {
        const err::error e;
        const err::success s;

        const err::success from_e(e);
        const err::error from_s(s);

        VX_CHECK(from_e);
        VX_CHECK(!from_e.value());
        VX_CHECK(!from_s);
        VX_CHECK(!from_s.value());
    }

    VX_SECTION("implicit conversion");
    {
        const err::error e(err::failed);
        const err::success s = e;
        VX_CHECK(s == err::failed);

        const err::error e2 = s;
        VX_CHECK(e2 == err::failed);
    }

    VX_SECTION("explicit cast");
    {
        const err::error e(err::eof);
        const err::success s = static_cast<err::success>(e);
        VX_CHECK(s == err::eof);

        const err::error back = static_cast<err::error>(s);
        VX_CHECK(back == e);
    }

    VX_SECTION("round trip");
    {
        const err::error original(err::system_error);
        const err::error round_tripped{ err::success(original) };
        VX_CHECK(round_tripped == original);
    }

    VX_SECTION("passing one where the other is expected");
    {
        VX_CHECK(takes_error(err::success(err::failed)));
        VX_CHECK(takes_success(err::error(err::none)));
    }
}

//=========================================================================
// comparison
//=========================================================================

VX_TEST_CASE(err_comparison)
{
    VX_SECTION("error vs error");
    {
        const err::error a(err::failed);
        const err::error b(err::failed);
        const err::error c(err::eof);

        VX_CHECK(a == b);
        VX_CHECK(!(a != b));
        VX_CHECK(a != c);
        VX_CHECK(!(a == c));
        VX_CHECK(a == a);
    }

    VX_SECTION("error vs code, both orders");
    {
        const err::error e(err::runtime_error);

        VX_CHECK(e == err::runtime_error);
        VX_CHECK(err::runtime_error == e);
        VX_CHECK(!(e == err::failed));
        VX_CHECK(!(err::failed == e));
    }

    VX_SECTION("error != code, both orders");
    {
        const err::error e(err::runtime_error);

        VX_CHECK(e != err::failed);
        VX_CHECK(err::failed != e);
        VX_CHECK(!(e != err::runtime_error));
        VX_CHECK(!(err::runtime_error != e));
    }

    VX_SECTION("error vs none");
    {
        const err::error none_error;
        const err::error some_error(err::failed);

        VX_CHECK(none_error == err::none);
        VX_CHECK(err::none == none_error);
        VX_CHECK(some_error != err::none);
    }

    VX_SECTION("success vs success");
    {
        const err::success a(err::failed);
        const err::success b(err::failed);
        const err::success c;

        VX_CHECK(a == b);
        VX_CHECK(a != c);
        VX_CHECK(c == err::none);
    }

    VX_SECTION("success vs code, both orders");
    {
        const err::success s(err::size_error);

        VX_CHECK(s == err::size_error);
        VX_CHECK(err::size_error == s);
        VX_CHECK(s != err::failed);
        VX_CHECK(err::failed != s);
    }

    VX_SECTION("equality compares the value, not the bool");
    {
        // two different errors are both "true" but not equal
        const err::error a(err::failed);
        const err::error b(err::eof);
        VX_CHECK(static_cast<bool>(a) == static_cast<bool>(b));
        VX_CHECK(a != b);
    }

    VX_SECTION("unknown values compare by value");
    {
        VX_CHECK(err::error(999u) == err::error(999u));
        VX_CHECK(err::error(999u) != err::error(998u));
    }
}

//=========================================================================
// every code, through both wrappers
//=========================================================================

VX_TEST_CASE(err_every_code)
{
    for (size_t i = 0; i < k_code_count; ++i)
    {
        const err::code c = k_codes[i].code;
        const bool is_none = (c == err::none);

        const err::error e(c);
        const err::success s(c);

        const bool ok = e.value() == static_cast<error_type>(c) && s.value() == static_cast<error_type>(c) &&
            static_cast<bool>(e) == !is_none && static_cast<bool>(s) == is_none &&
            std::strcmp(e.message(), k_codes[i].text) == 0 &&
            std::strcmp(s.message(), k_codes[i].text) == 0 && e == c && c == e && s == c && c == s;

        if (!ok)
        {
            VX_MESSAGE("  failing code: %u", static_cast<unsigned>(c));
        }
        VX_CHECK(ok);
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
