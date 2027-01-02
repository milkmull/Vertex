#pragma once

// Counts calls to vx::mem::copy / move / set / compare / find / swap / reverse_bytes /
// rotate, so tests can check
// which path an algorithm took. Must be included before any vertex header.

#if defined(VX_DETAIL_MEM_ON_CALL)
    #error "mem_call_counter.hpp must be included before any vertex header"
#endif

namespace vx {
namespace test {

struct mem_call_counts
{
    int copy;
    int move;
    int set;
    int compare;
    int find;
    int swap;
    int reverse_bytes;
    int rotate;

    int total() const
    { return copy + move + set + compare + find + swap + reverse_bytes + rotate; }
};

inline mem_call_counts& mem_calls()
{
    static mem_call_counts counts{};
    return counts;
}

} // namespace test
} // namespace vx

#define VX_DETAIL_MEM_ON_CALL(op) static_cast<void>(++::vx::test::mem_calls().op)

#include "vertex_test/test.hpp"

#define VX_DETAIL_CHECK_MEM_CALLS(cond, msg, ...) \
    do \
    { \
        ::vx::test::mem_calls() = {}; \
        static_cast<void>(__VA_ARGS__); \
        if (!(cond)) \
        { \
            ::vx::test::detail::check_failed(__FILE__, __LINE__, msg #__VA_ARGS__); \
        } \
    } while (0)

// The expression must call vx::mem::op at least once. Non-fatal.
#define VX_CHECK_FAST(op, ...) \
    VX_DETAIL_CHECK_MEM_CALLS(::vx::test::mem_calls().op != 0, "Expected mem::" #op ": ", __VA_ARGS__)

// The expression must not call any mem function. Non-fatal.
#define VX_CHECK_LOOP(...) \
    VX_DETAIL_CHECK_MEM_CALLS(::vx::test::mem_calls().total() == 0, "Expected no mem calls: ", __VA_ARGS__)
