#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_character : public false_type
{};

//==============================================================================

template <typename T>
struct is_character<const T> : public is_character<T>
{};

template <typename T>
struct is_character<volatile const T> : public is_character<T>
{};

template <typename T>
struct is_character<volatile T> : public is_character<T>
{};

//==============================================================================

template <>
struct is_character<char> : public true_type
{};

template <>
struct is_character<wchar_t> : public true_type
{};

template <>
struct is_character<char16_t> : public true_type
{};

template <>
struct is_character<char32_t> : public true_type
{};

#if VX_HAVE_STD_CHAR8_T

template <>
struct is_character<char8_t> : public true_type
{};

#endif // VX_HAVE_STD_CHAR8_T

//==============================================================================

template <typename T>
using is_char = is_character<T>;

} // namespace traits
} // namespace vx
