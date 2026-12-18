#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_same.hpp"
#include "vertex/core/_traits/nonesuch.hpp"

namespace vx {
namespace traits {

namespace detail {

// Local void_t so this works on older compilers too
template <typename...>
struct detector_void
{
    using type = void;
};

// Primary template: chosen when Op<Args...> is ill-formed
template <typename Default, typename AlwaysVoid, template <typename...> typename Op, typename... Args>
struct detector
{
    using value_t = false_type;
    using type = Default;
};

// Specialization: viable only when Op<Args...> is well-formed
template <typename Default, template <typename...> typename Op, typename... Args>
struct detector<Default, typename detector_void<Op<Args...>>::type, Op, Args...>
{
    using value_t = true_type;
    using type = Op<Args...>;
};

} // namespace detail

//==============================================================================

template <template <typename...> typename Op, typename... Args>
using is_detected = typename detail::detector<nonesuch, void, Op, Args...>::value_t;

template <template <typename...> typename Op, typename... Args>
using detected_t = typename detail::detector<nonesuch, void, Op, Args...>::type;

//==============================================================================

template <typename Default, template <typename...> typename Op, typename... Args>
using detected_or = detail::detector<Default, void, Op, Args...>;

template <typename Expected, template <typename...> typename Op, typename... Args>
using is_detected_exact = is_same<Expected, detected_t<Op, Args...>>;

} // namespace vx

} // namespace traits
} // namespace vx
