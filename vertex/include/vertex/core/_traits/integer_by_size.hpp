#pragma once

#include "vertex/core/_traits/conditional.hpp"

namespace vx {
namespace traits {
namespace detail {

using size_type = decltype(sizeof(0));

using signed_fallback = long long;
using unsigned_fallback = unsigned long long;

template <size_type N>
struct signed_by_size
{
    using type = typename conditional<N == sizeof(signed char),
        signed char,
        typename conditional<N == sizeof(short),
            short,
            typename conditional<N == sizeof(int),
                int,
                typename conditional<N == sizeof(long),
                    long,
                    typename conditional<N == sizeof(long long), long long, signed_fallback>::type>::type>::type>::type>::type;
};

template <size_type N>
struct unsigned_by_size
{
    using type = typename conditional<N == sizeof(unsigned char),
        unsigned char,
        typename conditional<N == sizeof(unsigned short),
            unsigned short,
            typename conditional<N == sizeof(unsigned int),
                unsigned int,
                typename conditional<N == sizeof(unsigned long),
                    unsigned long,
                    typename conditional<N == sizeof(unsigned long long), unsigned long long, unsigned_fallback>::type>::type>::type>::type>::type;
};

} // namespace detail
} // namespace traits
} // namespace vx
