#pragma once

#include "vertex/base/error/error_code.hpp"
#include "vertex/os/error_code.hpp"
#include "vertex/os/native_error.hpp"

// vertex/os/error_info.hpp
namespace vx {
namespace os {

namespace detail {

// Core is vx::error or vx::success, and OtherCore is the other one
template <typename Derived, typename Core, typename Other, typename OtherCore>
class error_info_base
{
public:

    constexpr error_info_base() noexcept = default;

    // no native code: our own failures, or plain core values
    constexpr error_info_base(err::code c) noexcept : m_core(c)
    {}

    constexpr error_info_base(Core c) noexcept : m_core(c)
    {}

    constexpr error_info_base(OtherCore c) noexcept : m_core(c)
    {}

    // from the OS
    constexpr error_info_base(err::code c, native_error n) noexcept
        : m_core(c), m_native(n)
    {}

    // error_info <-> success_info, keeps the native value
    constexpr error_info_base(const Other& o) noexcept
        : m_core(o.value()), m_native(o.native())
    {}

    // decays to the core type, dropping the native value
    constexpr operator Core() const noexcept
    {
        return m_core;
    }

    constexpr error_type value() const noexcept
    {
        return m_core.value();
    }

    constexpr native_error native() const noexcept
    {
        return m_native;
    }

    constexpr const char* message() const noexcept
    {
        return m_core.message();
    }

    // comparisons look at the portable code only
    constexpr friend bool operator==(const Derived& l, const Derived& r) noexcept
    { return l.value() == r.value(); }
    constexpr friend bool operator!=(const Derived& l, const Derived& r) noexcept
    { return !(l == r); }
    constexpr friend bool operator==(const Derived& l, err::code r) noexcept
    { return l.value() == static_cast<error_type>(r); }
    constexpr friend bool operator==(err::code l, const Derived& r) noexcept
    { return r == l; }
    constexpr friend bool operator!=(const Derived& l, err::code r) noexcept
    { return !(l == r); }
    constexpr friend bool operator!=(err::code l, const Derived& r) noexcept
    { return !(r == l); }

private:

    Core m_core{};
    native_error m_native = no_error();
};

} // namespace detail

class success_info;

class error_info : public detail::error_info_base<error_info, error, success_info, success>
{
    using base = detail::error_info_base<error_info, error, success_info, success>;

public:

    using base::base;

    constexpr explicit operator bool() const noexcept
    {
        return value() != err::none;
    }
};

class success_info : public detail::error_info_base<success_info, success, error_info, error>
{
    using base = detail::error_info_base<success_info, success, error_info, error>;

public:

    using base::base;

    constexpr explicit operator bool() const noexcept
    {
        return value() == err::none;
    }
};

} // namespace os
} // namespace vx
