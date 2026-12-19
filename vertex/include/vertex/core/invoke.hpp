#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/enable_if.hpp"
#include "vertex/core/_traits/invoke_result.hpp"
#include "vertex/core/_traits/is_invocable.hpp"
#include "vertex/core/_traits/is_nothrow_invocable.hpp"
#include "vertex/core/_traits/is_void.hpp"
#include "vertex/core/_utility/invoke_helpers.hpp"

namespace vx {

// invoke_result_t is already SFINAE-friendly, so no extra is_invocable guard is
// needed on the return type. The noexcept spec comes from is_nothrow_invocable.
template <typename Fn, typename... Args>
constexpr traits::invoke_result_t<Fn, Args...> invoke(Fn&& f, Args&&... args) noexcept(traits::is_nothrow_invocable<Fn, Args...>::value)
{
    return detail::invoke_detail::invoke_impl(detail::invoke_detail::invoke_tag_t<Fn, Args...>(), static_cast<Fn&&>(f), static_cast<Args&&>(args)...);
}

template <typename Ret, typename Fn, typename... Args>
constexpr typename traits::enable_if<traits::is_invocable_r<Ret, Fn, Args...>::value, Ret>::type invoke_r(Fn&& f, Args&&... args) noexcept(traits::is_nothrow_invocable_r<Ret, Fn, Args...>::value)
{
    return detail::invoke_detail::invoke_r_impl<Ret>(traits::bool_constant<traits::is_void<Ret>::value>(), static_cast<Fn&&>(f), static_cast<Args&&>(args)...);
}

} // namespace vx
