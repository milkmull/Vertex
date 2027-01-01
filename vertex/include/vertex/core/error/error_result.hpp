#pragma once

#include "vertex/core/error/error_code.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_class.hpp"
#include "vertex/core/traits/is_constructible.hpp"
#include "vertex/core/traits/make_void.hpp"

namespace vx {
namespace err {

//=============================================================================
// error result
//=============================================================================
// Functions like resize() and push_back() report failure in different ways. The
// standard containers return nothing, ours return success or expected, and others
// return a bool or an error. Generic code uses these to treat them all the same.
//
// Don't test such a result as a bool: error is true when there IS an error, and
// all of the others are true when there is none.
//=============================================================================

namespace detail {

template <typename R, typename = void>
struct has_error_member : traits::false_type
{};

template <typename R>
struct has_error_member<R, traits::void_t<decltype(error(traits::declval<const R&>().error()))>> : traits::true_type
{};

// Not a result: nothing, iterators and references to elements
template <typename R, bool = traits::is_class<R>::value && traits::is_constructible<bool, const R>::value>
struct error_result : traits::false_type
{};

// expected, and other types that are true on success
template <typename R>
struct error_result<R, true> : traits::true_type
{
    static constexpr error get(const R& r) noexcept
    {
        if constexpr (has_error_member<R>::value)
        {
            return static_cast<bool>(r) ? error(err::none) : error(r.error());
        }
        else
        {
            return static_cast<bool>(r) ? err::none : err::out_of_memory;
        }
    }
};

template <>
struct error_result<bool, false> : traits::true_type
{
    static constexpr error get(bool ok) noexcept
    {
        return ok ? err::none : err::out_of_memory;
    }
};

template <>
struct error_result<code, false> : traits::true_type
{
    static constexpr error get(code c) noexcept
    {
        return c;
    }
};

template <>
struct error_result<error, true> : traits::true_type
{
    static constexpr error get(error e) noexcept
    {
        return e;
    }
};

template <>
struct error_result<success, true> : traits::true_type
{
    static constexpr error get(success s) noexcept
    {
        return static_cast<error>(s);
    }
};

} // namespace detail

// True if a function that returns R uses it to report failure. Pass decltype of
// the call: a reference is never a result.
template <typename R>
struct is_error_result : traits::bool_constant<detail::error_result<R>::value>
{};

// The error in a result, or err::none. A result that only says that something
// failed becomes err::out_of_memory.
template <typename R>
constexpr error to_error(const R& result) noexcept
{
    static_assert(is_error_result<R>::value, "this type does not report errors");
    return detail::error_result<R>::get(result);
}

} // namespace err
} // namespace vx
