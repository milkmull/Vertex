#pragma once

#include "vertex/base/memory.hpp"
#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/integral_constant.hpp"
#include "vertex/base/traits/is_constant_evaluated.hpp"
#include "vertex/base/traits/is_enum.hpp"
#include "vertex/base/traits/is_floating_point.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_member_pointer.hpp"
#include "vertex/base/traits/is_pointer.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/is_scalar.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/algorithm/_common/copy_if_scalar.hpp"
#include "vertex/core/algorithm/_common/memset_fill.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace range {
namespace detail {

//=========================================================================

// checks if a scalar has all bits set to zero
template <typename T>
constexpr bool is_all_bits_zero_impl(const T& x, traits::true_type) noexcept
{
    if constexpr ((traits::is_same<T, decltype(nullptr)>::value))
    {
        return true;
    }
    else if constexpr (traits::is_integral<T>::value || traits::is_enum<T>::value || traits::is_pointer<T>::value)
    {
        // Compare the value, not its bytes. The compiler folds this early; a late
        // fold lets GCC turn malloc + memset into calloc even when x is not zero.
        return x == T{};
    }
    else
    {
        // long double on some targets has indeterminate padding bytes
        if constexpr ((traits::is_floating_point<T>::value && (sizeof(T) > 8)))
        {
            return false;
        }
        else
        {
            constexpr T zero{};
            return mem::compare(&x, &zero, sizeof(T)) == 0;
        }
    }
}

// non-scalars (and member pointers, whose null may not be all-zero) are never "zero"
template <typename T>
bool is_all_bits_zero_impl(const T&, traits::false_type) noexcept
{
    return false;
}

template <typename T>
bool is_all_bits_zero(const T& x) noexcept
{
    using tag = traits::integral_constant<bool, traits::is_scalar<T>::value && !traits::is_member_pointer<T>::value>;
    return is_all_bits_zero_impl(x, tag{});
}

// The byte that memset must repeat. Converting to the element type first matters
// for bool, where every non-zero value becomes 1.
template <typename T, typename U>
constexpr int fill_byte(const U& value) noexcept
{
    return static_cast<int>(static_cast<unsigned char>(static_cast<T>(value)));
}

} // namespace detail

template <typename T, typename U>
constexpr T* fill(T* ptr, size_t count, const U& value)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::is_fill_memset_safe<T*, U>::value))
        {
            mem::set(ptr, detail::fill_byte<T>(value), count * sizeof(T));
            return ptr + count;
        }
        else if constexpr ((traits::is_fill_zero_memset_safe<T*, U>::value))
        {
            if (detail::is_all_bits_zero(value))
            {
                mem::set(ptr, 0, count * sizeof(T));
                return ptr + count;
            }
        }
    }

    const detail::copy_if_scalar<U> copy = value;
    T* const last = ptr + count;

    for (; ptr != last; ++ptr)
    {
        *ptr = copy;
    }

    return last;
}

template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT fill(IT first, IT last, const U& value)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::is_fill_memset_safe<IT, U>::value || traits::is_fill_zero_memset_safe<IT, U>::value))
        {
            // contiguous: the pointer form picks memset (or the zero check)
            range::fill(mem::to_address(first), static_cast<size_t>(vx::distance(first, last)), value);
            return last;
        }
    }

    for (; first != last; ++first)
    {
        *first = value;
    }

    return last;
}

template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT fill_n(IT dst, size_t count, const U& value)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::is_fill_memset_safe<IT, U>::value || traits::is_fill_zero_memset_safe<IT, U>::value))
        {
            range::fill(mem::to_address(dst), count, value);
            return dst + static_cast<traits::iter_difference_t<IT>>(count);
        }
    }

    for (; 0 < count; --count, ++dst)
    {
        *dst = value;
    }

    return dst;
}

// dst is raw memory
template <typename T, typename U>
T* fill_uninitialized(T* ptr, size_t count, const U& value)
{
    if constexpr ((traits::is_fill_memset_safe<T*, U>::value))
    {
        mem::set(ptr, detail::fill_byte<T>(value), count * sizeof(T));
        return ptr + count;
    }
    else
    {
        if constexpr ((traits::is_fill_zero_memset_safe<T*, U>::value))
        {
            if (detail::is_all_bits_zero(value))
            {
                mem::set(ptr, 0, count * sizeof(T));
                return ptr + count;
            }
        }

        for (; 0 < count; --count, ++ptr)
        {
            mem::construct_in_place(ptr, value);
        }

        return ptr;
    }
}

template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
IT fill_uninitialized(IT first, IT last, const U& value)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr ((traits::is_fill_memset_safe<IT, U>::value || traits::is_fill_zero_memset_safe<IT, U>::value))
    {
        range::fill_uninitialized(mem::to_address(first), static_cast<size_t>(vx::distance(first, last)), value);
        return last;
    }
    else
    {
        for (; first != last; ++first)
        {
            mem::construct_in_place(mem::to_address(first), value);
        }

        return last;
    }
}

// first = value, value + 1, value + 2, ...
template <typename IT, typename T, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr void iota(IT first, IT last, T value)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    for (; first != last; ++first, ++value)
    {
        *first = value;
    }
}

// ptr[i] = fn(), called in order. Returns ptr + num.
template <typename T, typename Fn>
constexpr T* generate(T* ptr, size_t num, Fn fn)
{
    for (size_t i = 0; i < num; ++i)
    {
        ptr[i] = fn();
    }

    return ptr + num;
}

template <typename IT, typename Fn, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT generate(IT first, IT last, Fn fn)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    for (; first != last; ++first)
    {
        *first = fn();
    }

    return last;
}

// Iterator + count. Returns first advanced by num.
template <typename IT, typename Fn, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT generate_n(IT first, size_t num, Fn fn)
{
    for (; 0 < num; --num, ++first)
    {
        *first = fn();
    }

    return first;
}

} // namespace range
} // namespace vx
