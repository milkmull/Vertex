#pragma once

#include "vertex/core/iterator.hpp"
#include "vertex/core/traits/is_character.hpp"

namespace vx {
namespace traits {

//==============================================================================
// is char iter
//==============================================================================

// Input iterator whose value_type is a character type.
// SFINAE-friendly: false for anything that isn't an iterator.
template <typename T, typename = void>
struct is_character_iterator : false_type
{};

template <typename T>
struct is_character_iterator<T, void_t<typename iter_value<T>::type>> : bool_constant<is_input_iterator<T>::value && is_char<typename iter_value<T>::type>::value>
{};

//==============================================================================

// Same, but multipass (forward or better). transcode_size walks the range
// once to count and the conversion walks it again, so single-pass input
// iterators (e.g. istreambuf_iterator) must be rejected there.
template <typename T, typename = void>
struct is_character_forward_iterator : false_type
{};

template <typename T>
struct is_character_forward_iterator<T, void_t<typename iter_value<T>::type>> : bool_constant<is_forward_iterator<T>::value && is_char<typename iter_value<T>::type>::value>
{};

//==============================================================================

template <typename T>
using is_char_iter = is_character_iterator<T>;

template <typename T>
using is_char_forward_iter = is_character_forward_iterator<T>;

} // namespace traits
} // namespace vx
