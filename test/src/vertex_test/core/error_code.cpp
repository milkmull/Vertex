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

bool takes_error_msg(const err::error_msg& m)
{
    return m.value() == err::failed;
}

// Static storage, so we can also compare pointers.
constexpr const char k_call_name[] = "WriteFile";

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

// error_msg: properties
VX_STATIC_CHECK(sizeof(err::error_msg) <= 2 * sizeof(const char*));
VX_STATIC_CHECK(std::is_standard_layout<err::error_msg>::value);
VX_STATIC_CHECK(std::is_trivially_copyable<err::error_msg>::value);
VX_STATIC_CHECK(std::is_trivially_destructible<err::error_msg>::value);
VX_STATIC_CHECK(std::is_nothrow_default_constructible<err::error_msg>::value);
VX_STATIC_CHECK(std::is_nothrow_copy_constructible<err::error_msg>::value);
VX_STATIC_CHECK(std::is_nothrow_move_constructible<err::error_msg>::value);
VX_STATIC_CHECK(std::is_nothrow_copy_assignable<err::error_msg>::value);
VX_STATIC_CHECK(std::is_nothrow_move_assignable<err::error_msg>::value);

// construction
VX_STATIC_CHECK((std::is_nothrow_constructible<err::error_msg, err::code>::value));
VX_STATIC_CHECK((std::is_convertible<err::code, err::error_msg>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<err::error_msg, err::code, const char*>::value));
VX_STATIC_CHECK((std::is_convertible<err::error, err::error_msg>::value));
VX_STATIC_CHECK((!std::is_constructible<err::error_msg, error_type>::value)); // no raw integers

// conversions: to error is implicit, to success is not (would need two steps)
VX_STATIC_CHECK((std::is_convertible<err::error_msg, err::error>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<err::error, const err::error_msg&>::value));
VX_STATIC_CHECK((!std::is_convertible<err::error_msg, err::success>::value));

// bool is explicit only
VX_STATIC_CHECK((std::is_constructible<bool, err::error_msg>::value));
VX_STATIC_CHECK((!std::is_convertible<err::error_msg, bool>::value));
VX_STATIC_CHECK((!std::is_convertible<err::error_msg, error_type>::value));

// alias
VX_STATIC_CHECK((std::is_same<vx::error_msg, err::error_msg>::value));

// noexcept
VX_STATIC_CHECK(noexcept(std::declval<const err::error_msg&>().value()));
VX_STATIC_CHECK(noexcept(std::declval<const err::error_msg&>().message()));
VX_STATIC_CHECK(noexcept(std::declval<const err::error_msg&>().custom_message()));
VX_STATIC_CHECK(noexcept(static_cast<bool>(std::declval<const err::error_msg&>())));
VX_STATIC_CHECK(noexcept(std::declval<const err::error_msg&>() == std::declval<const err::error_msg&>()));
VX_STATIC_CHECK(noexcept(std::declval<const err::error_msg&>() != err::failed));

// constexpr use
constexpr err::error_msg k_default_msg{};
constexpr err::error_msg k_code_only_msg(err::failed);
constexpr err::error_msg k_custom_msg(err::system_error, "WriteFile");
constexpr err::error k_error_from_msg = k_custom_msg;
constexpr err::error_msg k_msg_from_error = k_failed_error;

VX_STATIC_CHECK(!k_default_msg);
VX_STATIC_CHECK(k_default_msg.custom_message() == nullptr);
VX_STATIC_CHECK(streq(k_default_msg.message(), ""));

VX_STATIC_CHECK(k_code_only_msg.value() == err::failed);
VX_STATIC_CHECK(k_code_only_msg.custom_message() == nullptr);
VX_STATIC_CHECK(streq(k_code_only_msg.message(), "failed"));

VX_STATIC_CHECK(k_custom_msg.value() == err::system_error);
VX_STATIC_CHECK(static_cast<bool>(k_custom_msg));
VX_STATIC_CHECK(streq(k_custom_msg.message(), "WriteFile"));
VX_STATIC_CHECK(streq(k_custom_msg.custom_message(), "WriteFile"));

// converting to error drops the message and restores the default text
VX_STATIC_CHECK(k_error_from_msg == err::system_error);
VX_STATIC_CHECK(streq(k_error_from_msg.message(), "system error"));
VX_STATIC_CHECK(k_msg_from_error.value() == err::failed);
VX_STATIC_CHECK(k_msg_from_error.custom_message() == nullptr);

// comparisons ignore the message
VX_STATIC_CHECK(k_custom_msg == err::system_error);
VX_STATIC_CHECK(err::system_error == k_custom_msg);
VX_STATIC_CHECK(k_custom_msg != err::failed);
VX_STATIC_CHECK(k_custom_msg == err::error(err::system_error));
VX_STATIC_CHECK(err::error(err::system_error) == k_custom_msg);
VX_STATIC_CHECK(k_custom_msg == err::error_msg(err::system_error, "something else"));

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

//=========================================================================
// error_msg
//=========================================================================

VX_TEST_CASE(err_error_msg)
{
    VX_SECTION("default is no error");
    {
        const err::error_msg m;
        VX_CHECK(m.value() == 0);
        VX_CHECK(!m);
        VX_CHECK(m == err::none);
        VX_CHECK(m.custom_message() == nullptr);
        VX_CHECK(std::strcmp(m.message(), "") == 0);
    }

    VX_SECTION("from code uses the default message");
    {
        const err::error_msg m(err::out_of_memory);
        VX_CHECK(m.value() == static_cast<error_type>(err::out_of_memory));
        VX_CHECK(m);
        VX_CHECK(m.custom_message() == nullptr);
        VX_CHECK(std::strcmp(m.message(), "out of memory") == 0);
    }

    VX_SECTION("from code and message");
    {
        const err::error_msg m(err::system_error, k_call_name);
        VX_CHECK(m.value() == static_cast<error_type>(err::system_error));
        VX_CHECK(m);
        VX_CHECK(m.custom_message() == k_call_name); // stored as given, not copied
        VX_CHECK(std::strcmp(m.message(), "WriteFile") == 0);
    }

    VX_SECTION("custom message does not change the default text of the code");
    {
        const err::error_msg m(err::system_error, "WriteFile");
        VX_CHECK(std::strcmp(err::code_to_string(err::system_error), "system error") == 0);
        VX_CHECK(std::strcmp(m.message(), "system error") != 0);
    }

    VX_SECTION("empty custom message is still a custom message");
    {
        const err::error_msg m(err::failed, "");
        VX_CHECK(m.custom_message() != nullptr);
        VX_CHECK(std::strcmp(m.message(), "") == 0); // not "failed"
    }

    VX_SECTION("nullptr message falls back to the default");
    {
        const err::error_msg m(err::failed, nullptr);
        VX_CHECK(m.custom_message() == nullptr);
        VX_CHECK(std::strcmp(m.message(), "failed") == 0);
    }

    VX_SECTION("message on code none");
    {
        // allowed, and still not an error
        const err::error_msg m(err::none, "ignored by bool");
        VX_CHECK(!m);
        VX_CHECK(std::strcmp(m.message(), "ignored by bool") == 0);
    }

    VX_SECTION("implicit from code");
    {
        const err::error_msg m = err::eof;
        VX_CHECK(m.value() == static_cast<error_type>(err::eof));

        VX_CHECK(takes_error_msg(err::failed));
        VX_CHECK(!takes_error_msg(err::eof));
    }

    VX_SECTION("braced return, as used in the os layer");
    {
        struct local
        {
            static err::error_msg fail()
            { return { err::system_error, "WriteFile" }; }
            static err::error_msg ok()
            { return {}; }
        };

        VX_CHECK(local::fail() == err::system_error);
        VX_CHECK(std::strcmp(local::fail().message(), "WriteFile") == 0);
        VX_CHECK(!local::ok());
    }

    VX_SECTION("copy, move and assignment keep the message");
    {
        const err::error_msg a(err::system_error, k_call_name);

        err::error_msg b(a);
        VX_CHECK(b == a);
        VX_CHECK(b.custom_message() == k_call_name);

        err::error_msg c(std::move(b));
        VX_CHECK(c.custom_message() == k_call_name);

        err::error_msg d;
        d = a;
        VX_CHECK(d.custom_message() == k_call_name);

        d = err::error_msg(err::size_error);
        VX_CHECK(d == err::size_error);
        VX_CHECK(d.custom_message() == nullptr); // assignment replaces the message too

        d = err::none;
        VX_CHECK(!d);
    }

    VX_SECTION("usable in a condition");
    {
        const err::error_msg none_msg;
        const err::error_msg some_msg(err::failed, "x");

        int hits = 0;
        if (none_msg)
        {
            hits += 1;
        }
        if (some_msg)
        {
            hits += 10;
        }
        VX_CHECK(hits == 10);
    }

    VX_SECTION("unknown values are kept, message is custom or empty");
    {
        const err::error_msg m{ err::error(999u) };
        VX_CHECK(m.value() == 999u);
        VX_CHECK(m);
        VX_CHECK(std::strcmp(m.message(), "") == 0);
    }
}

//=========================================================================
// error_msg <-> error
//=========================================================================

VX_TEST_CASE(err_error_msg_conversion)
{
    VX_SECTION("error to error_msg has no custom message");
    {
        const err::error e(err::out_of_range);
        const err::error_msg m = e;
        VX_CHECK(m.value() == e.value());
        VX_CHECK(m.custom_message() == nullptr);
        VX_CHECK(std::strcmp(m.message(), e.message()) == 0);
    }

    VX_SECTION("error_msg to error drops the message");
    {
        const err::error_msg m(err::system_error, "WriteFile");
        const err::error e = m;
        VX_CHECK(e.value() == m.value());
        VX_CHECK(std::strcmp(e.message(), "system error") == 0);
    }

    VX_SECTION("none stays none");
    {
        const err::error e = err::error_msg{};
        VX_CHECK(!e);

        const err::error_msg m = err::error{};
        VX_CHECK(!m);
    }

    VX_SECTION("round trip through error loses only the message");
    {
        const err::error_msg original(err::system_error, "WriteFile");
        const err::error_msg round_tripped{ err::error(original) };
        VX_CHECK(round_tripped == original);
        VX_CHECK(round_tripped.custom_message() == nullptr);
    }

    VX_SECTION("passing one where the other is expected");
    {
        VX_CHECK(takes_error(err::error_msg(err::failed, "x")));
        VX_CHECK(takes_error_msg(err::error(err::failed)));
        VX_CHECK(takes_error_msg(err::success(err::failed).value() == err::failed ? err::error(err::failed) : err::error()));
    }

    VX_SECTION("explicit success conversion goes through error");
    {
        const err::error_msg m(err::eof, "read");
        const err::success s{ err::error(m) };
        VX_CHECK(s == err::eof);
        VX_CHECK(!s);
    }
}

//=========================================================================
// error_msg comparison
//=========================================================================

VX_TEST_CASE(err_error_msg_comparison)
{
    const err::error_msg a(err::system_error, "WriteFile");
    const err::error_msg b(err::system_error, "ReadFile");
    const err::error_msg c(err::eof);

    VX_SECTION("error_msg vs error_msg");
    {
        VX_CHECK(a == a);
        VX_CHECK(!(a != a));
        VX_CHECK(a != c);
        VX_CHECK(!(a == c));
    }

    VX_SECTION("messages are ignored");
    {
        VX_CHECK(a == b);
        VX_CHECK(!(a != b));
        VX_CHECK(a == err::error_msg(err::system_error));
    }

    VX_SECTION("error_msg vs error, both orders");
    {
        const err::error e(err::system_error);
        const err::error other(err::eof);

        VX_CHECK(a == e);
        VX_CHECK(e == a);
        VX_CHECK(!(a != e));
        VX_CHECK(!(e != a));
        VX_CHECK(a != other);
        VX_CHECK(other != a);
    }

    VX_SECTION("error_msg vs code, both orders");
    {
        VX_CHECK(a == err::system_error);
        VX_CHECK(err::system_error == a);
        VX_CHECK(!(a == err::failed));
        VX_CHECK(!(err::failed == a));

        VX_CHECK(a != err::failed);
        VX_CHECK(err::failed != a);
        VX_CHECK(!(a != err::system_error));
        VX_CHECK(!(err::system_error != a));
    }

    VX_SECTION("error_msg vs none");
    {
        const err::error_msg none_msg;
        VX_CHECK(none_msg == err::none);
        VX_CHECK(err::none == none_msg);
        VX_CHECK(a != err::none);
    }

    VX_SECTION("unknown values compare by value");
    {
        VX_CHECK(err::error_msg(err::error(999u)) == err::error_msg(err::error(999u)));
        VX_CHECK(err::error_msg(err::error(999u)) != err::error_msg(err::error(998u)));
    }
}

//=========================================================================
// every code, through error_msg
//=========================================================================

VX_TEST_CASE(err_error_msg_every_code)
{
    for (size_t i = 0; i < k_code_count; ++i)
    {
        const err::code c = k_codes[i].code;
        const bool is_none = (c == err::none);

        const err::error_msg plain(c);
        const err::error_msg custom(c, "call");

        const bool ok = plain.value() == static_cast<error_type>(c) &&
            custom.value() == static_cast<error_type>(c) && static_cast<bool>(plain) == !is_none &&
            static_cast<bool>(custom) == !is_none && std::strcmp(plain.message(), k_codes[i].text) == 0 &&
            std::strcmp(custom.message(), "call") == 0 &&
            std::strcmp(err::error(custom).message(), k_codes[i].text) == 0 && plain == c && c == plain &&
            custom == c && c == custom;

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
