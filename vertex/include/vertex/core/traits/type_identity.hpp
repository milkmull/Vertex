#pragma once

namespace vx {
namespace traits {

template <typename T>
struct type_identity
{
    using type = T;
};

//==============================================================================

template <typename T>
using type_identity_t = typename type_identity<T>::type;

} // namespace traits
} // namespace vx
