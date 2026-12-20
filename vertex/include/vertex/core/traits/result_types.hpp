#pragma once

namespace vx {
namespace traits {

// Carriers for SFINAE-friendly "result of an expression" traits. A probe
// returns success_type<R> when the expression is well-formed and failure_type
// otherwise. A trait that inherits from the probe's result therefore has a
// ::type on success and no ::type on failure, which is what the standard
// requires of invoke_result and common_type.

template <typename T>
struct success_type
{
    using type = T;
};

struct failure_type
{};

} // namespace traits
} // namespace vx
