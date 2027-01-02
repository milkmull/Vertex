#pragma once

#include <iterator>

#include "vertex/base/types.hpp"
#include "vertex/os/path.hpp"
#include "vertex/std/traits/path_traits.hpp"

namespace vx {
namespace detail {

// Goes through the elements of a path, which must live longer
template <typename T>
class path_iterator
{
public:

    using iterator_category = std::input_iterator_tag; // it makes the elements, so there is no reference
    using value_type = basic_path_view<T>;
    using difference_type = ptrdiff_t;
    using pointer = const value_type*;
    using reference = value_type;

    constexpr path_iterator() noexcept = default;

    constexpr path_iterator(value_type path, os::path::substring element) noexcept
        : m_path(path), m_element(path.data() + element.pos, element.size)
    {}

    constexpr reference operator*() const noexcept
    {
        return m_element;
    }

    constexpr pointer operator->() const noexcept
    {
        return &m_element;
    }

    constexpr path_iterator& operator++() noexcept
    {
        const os::path::substring element{ static_cast<size_t>(m_element.data() - m_path.data()), m_element.size() };
        return *this = path_iterator(m_path, os::path::next_element(m_path.data(), m_path.size(), element));
    }

    constexpr path_iterator operator++(int) noexcept
    {
        const path_iterator result = *this;
        ++*this;
        return result;
    }

    friend constexpr bool operator==(const path_iterator& lhs, const path_iterator& rhs) noexcept
    {
        return lhs.m_element.data() == rhs.m_element.data();
    }

    friend constexpr bool operator!=(const path_iterator& lhs, const path_iterator& rhs) noexcept
    {
        return !(lhs == rhs);
    }

private:

    value_type m_path;
    value_type m_element;
};

} // namespace detail
} // namespace vx
