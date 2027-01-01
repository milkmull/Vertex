#pragma once

#include "vertex/core/iterator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {

template <typename IT, typename T, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr T accumulate(IT first, IT last, T init)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);

    for (; it != end; ++it)
    {
        init = vx::move(init) + *it;
    }

    return init;
}

template <typename IT, typename T, typename Op, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr T accumulate(IT first, IT last, T init, Op op)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);

    for (; it != end; ++it)
    {
        init = op(vx::move(init), *it);
    }

    return init;
}

template <typename IT1, typename IT2, typename T, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr T inner_product(IT1 first1, IT1 last1, IT2 first2, T init)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    auto it1 = vx::unwrap(first1);
    const auto end1 = vx::unwrap(last1);
    auto it2 = vx::unwrap(first2);

    for (; it1 != end1; ++it1, ++it2)
    {
        init = vx::move(init) + *it1 * *it2;
    }

    return init;
}

template <typename IT1, typename IT2, typename T, typename Op1, typename Op2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr T inner_product(IT1 first1, IT1 last1, IT2 first2, T init, Op1 op1, Op2 op2)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    auto it1 = vx::unwrap(first1);
    const auto end1 = vx::unwrap(last1);
    auto it2 = vx::unwrap(first2);

    for (; it1 != end1; ++it1, ++it2)
    {
        init = op1(vx::move(init), op2(*it1, *it2));
    }

    return init;
}

// dst[i] = src[0] + ... + src[i]. dst may equal first (in place).
template <typename OUT, typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr OUT partial_sum(IT first, IT last, OUT dst)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);
    auto out = vx::unwrap(dst);

    if (it == end) // needed: *it is read
    {
        return dst;
    }

    typename traits::value_type<IT>::type sum = *it;
    *out = sum;

    for (++it, ++out; it != end; ++it, ++out)
    {
        sum = vx::move(sum) + *it;
        *out = sum;
    }

    return vx::rewrap(dst, out);
}

template <typename OUT, typename IT, typename Op, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr OUT partial_sum(IT first, IT last, OUT dst, Op op)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);
    auto out = vx::unwrap(dst);

    if (it == end) // needed: *it is read
    {
        return dst;
    }

    typename traits::value_type<IT>::type sum = *it;
    *out = sum;

    for (++it, ++out; it != end; ++it, ++out)
    {
        sum = op(vx::move(sum), *it);
        *out = sum;
    }

    return vx::rewrap(dst, out);
}

} // namespace range
} // namespace vx
