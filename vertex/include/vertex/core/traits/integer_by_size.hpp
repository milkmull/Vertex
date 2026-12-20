#pragma once

#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <size_t N>
struct signed_by_size
{
private:

    using fallback = long long;

public:

    using type = typename conditional<N == sizeof(signed char),
        signed char,
        typename conditional<N == sizeof(short),
            short,
            typename conditional<N == sizeof(int),
                int,
                typename conditional<N == sizeof(long),
                    long,
                    typename conditional<N == sizeof(long long), long long, fallback>::type>::type>::type>::type>::type;
};

template <size_t N>
struct unsigned_by_size
{
private:

    using fallback = unsigned long long;

public:

    using type = typename conditional<N == sizeof(unsigned char),
        unsigned char,
        typename conditional<N == sizeof(unsigned short),
            unsigned short,
            typename conditional<N == sizeof(unsigned int),
                unsigned int,
                typename conditional<N == sizeof(unsigned long),
                    unsigned long,
                    typename conditional<N == sizeof(unsigned long long), unsigned long long, fallback>::type>::type>::type>::type>::type;
};

} // namespace traits
} // namespace vx
