#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct barrier_ops_generic
{
    // An opaque call, which the compiler must treat as a barrier. Note: link time
    // optimization may inline the empty body and remove the barrier.
    VX_API static void compiler_barrier() noexcept;

    // There is no portable way to emit these, so using one is an error. The template
    // parameter delays the error until then.

    template <bool Supported = false>
    static void read_barrier() noexcept
    {
        static_assert(Supported, "cpu::read_barrier is not supported by this compiler");
    }

    template <bool Supported = false>
    static void write_barrier() noexcept
    {
        static_assert(Supported, "cpu::write_barrier is not supported by this compiler");
    }

    template <bool Supported = false>
    static void full_barrier() noexcept
    {
        static_assert(Supported, "cpu::full_barrier is not supported by this compiler");
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
