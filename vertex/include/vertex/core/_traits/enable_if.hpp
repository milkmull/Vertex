#pragma once

namespace vx {
namespace traits {

template <bool B, typename T = void>
struct enable_if
{
    using type = T;
};

template <typename T>
struct enable_if<false, T>
{};

template <bool B, typename T = void>
using enable_if_t = typename enable_if<B, T>::type;

} // namespace traits
} // namespace vx
