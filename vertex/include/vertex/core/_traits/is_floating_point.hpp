#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/_traits/bool_constant.hpp"

#if VX_HAVE_STD_STDFLOAT
    #include <stdfloat>
#endif

namespace vx {
namespace traits {

template <class T>
struct is_floating_point : public false_type
{};

//==============================================================================

template <class T>
struct is_floating_point<const T> : public is_floating_point<T>
{};

template <class T>
struct is_floating_point<volatile const T> : public is_floating_point<T>
{};

template <class T>
struct is_floating_point<volatile T> : public is_floating_point<T>
{};

//==============================================================================

template <>
struct is_floating_point<float> : public true_type
{};

template <>
struct is_floating_point<double> : public true_type
{};

template <>
struct is_floating_point<long double> : public true_type
{};

#if defined(VX_HAVE_STD_STDFLOAT)

    #if defined(__STDCPP_FLOAT16_T__)
template <>
struct is_floating_point<std::float16_t> : public true_type
{};
    #endif

    #if defined(__STDCPP_FLOAT32_T__)
template <>
struct is_floating_point<std::float32_t> : public true_type
{};
    #endif

    #if defined(__STDCPP_FLOAT64_T__)
template <>
struct is_floating_point<std::float64_t> : public true_type
{};
    #endif

    #if defined(__STDCPP_FLOAT128_T__)
template <>
struct is_floating_point<std::float128_t> : public true_type
{};
    #endif

    #if defined(__STDCPP_BFLOAT16_T__)
template <>
struct is_floating_point<std::bfloat16_t> : public true_type
{};
    #endif

#endif

//==============================================================================

template <typename T>
using is_float = is_floating_point<T>;

} // namespace traits
} // namespace vx
