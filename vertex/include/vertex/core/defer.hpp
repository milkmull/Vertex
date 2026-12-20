#pragma once

#include "vertex/config/macro.hpp"
#include "vertex/core/traits/decay.hpp"
#include "vertex/core/utility.hpp"

namespace vx {

template <typename F>
class defer;

namespace detail {

enum class defer_tag
{
};

template <typename F>
defer<F> operator+(defer_tag, F&& f)
{
    return defer<F>(vx::forward<F>(f));
}

template <typename F>
class defer_base
{
public:

    explicit defer_base(F&& f) noexcept
        : m_fn(vx::forward<F>(f))
    {}

    void call() noexcept
    {
        m_fn();
    }

private:

    F m_fn;
};

} // namespace detail

template <typename F>
class defer : private detail::defer_base<F>
{
    using base = detail::defer_base<F>;

public:

    using base::defer_base;

    ~defer() noexcept
    {
        base::call();
    }

    defer(const defer&) = delete;
    defer& operator=(const defer&) = delete;
    defer(defer&&) = delete;
    defer& operator=(defer&&) = delete;
};

#define VX_DEFER \
    auto VX_CONCAT(_vx_defer_, __COUNTER__) = ::vx::detail::defer_tag{} + [&]() noexcept

template <typename F>
class defer_guard : private detail::defer_base<F>
{
    using base = detail::defer_base<F>;

public:

    using base::defer_base;

    ~defer_guard() noexcept
    {
        if (m_active)
        {
            base::call();
        }
    }

    defer_guard(const defer_guard&) = delete;
    defer_guard& operator=(const defer_guard&) = delete;
    defer_guard(defer_guard&&) = delete;
    defer_guard& operator=(defer_guard&&) = delete;

    void dismiss() noexcept
    {
        m_active = false;
    }
    void rearm() noexcept
    {
        m_active = true;
    }
    bool active() const noexcept
    {
        return m_active;
    }

private:

    bool m_active;
};

template <typename F>
defer_guard(F&&) -> defer_guard<typename traits::decay<F>::type>;

} // namespace vx
