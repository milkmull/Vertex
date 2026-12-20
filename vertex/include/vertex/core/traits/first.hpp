#pragma once

namespace vx {
namespace traits {

template <typename T, typename...>
struct first
{
    using type = T;
};

template <typename T, typename... Ts>
using first_t = typename first<T, Ts...>::type;

} // namespace traits
} // namespace vx
