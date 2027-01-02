#pragma once

#include "vertex/base/hash.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/conditional.hpp"
#include "vertex/base/traits/is_convertible.hpp"
#include "vertex/base/types.hpp"
#include "vertex/os/path.hpp"
#include "vertex/std/path/_common/path_iterator.hpp"
#include "vertex/std/traits/path_traits.hpp"

namespace vx {
namespace detail {

// What every path type can do, from its data() and size().
//
// The results point into the path. Tail is the type of those that reach its end, so that they are
// null-terminated if the path is.
template <typename Derived, typename T, typename Tail>
class path_base
{
    using view_type = basic_path_view<T>;

public:

    using iterator = path_iterator<T>;
    using const_iterator = iterator;

    static constexpr T preferred_separator = static_cast<T>(os::path::preferred_separator);

    constexpr bool empty() const noexcept
    {
        return size() == 0;
    }

    //=========================================================================
    // decomposition
    //=========================================================================

    constexpr view_type root_name() const noexcept
    {
        return sub(os::path::parse_root_name(data(), size()));
    }

    constexpr view_type root_directory() const noexcept
    {
        return sub(os::path::parse_root_directory(data(), size()));
    }

    constexpr view_type root_path() const noexcept
    {
        return sub(os::path::parse_root_path(data(), size()));
    }

    constexpr Tail relative_path() const noexcept
    {
        return tail(os::path::parse_relative_path(data(), size()));
    }

    constexpr view_type parent_path() const noexcept
    {
        return sub(os::path::parse_parent_path(data(), size()));
    }

    constexpr Tail filename() const noexcept
    {
        return tail(os::path::parse_filename(data(), size()));
    }

    constexpr view_type stem() const noexcept
    {
        return sub(os::path::parse_stem(data(), size()));
    }

    // With the dot. Not a Tail, because on Windows it ends before a ":stream".
    constexpr view_type extension() const noexcept
    {
        return sub(os::path::parse_extension(data(), size()));
    }

    //=========================================================================
    // elements
    //=========================================================================

    // The root name, the root directory and then each name. Like in the standard library, a separator
    // at the end adds an empty one.
    constexpr iterator begin() const noexcept
    {
        return iterator(view_type(data(), size()), os::path::first_element(data(), size()));
    }

    constexpr iterator end() const noexcept
    {
        return iterator(view_type(data(), size()), { size(), 0 });
    }

    //=========================================================================
    // queries
    //=========================================================================

    constexpr bool has_root_name() const noexcept
    {
        return !root_name().empty();
    }

    constexpr bool has_root_directory() const noexcept
    {
        return !root_directory().empty();
    }

    constexpr bool has_root_path() const noexcept
    {
        return !root_path().empty();
    }

    constexpr bool has_relative_path() const noexcept
    {
        return !relative_path().empty();
    }

    constexpr bool has_parent_path() const noexcept
    {
        return !parent_path().empty();
    }

    constexpr bool has_filename() const noexcept
    {
        return !filename().empty();
    }

    constexpr bool has_stem() const noexcept
    {
        return !stem().empty();
    }

    constexpr bool has_extension() const noexcept
    {
        return !extension().empty();
    }

    constexpr bool is_absolute() const noexcept
    {
        return os::path::is_absolute(data(), size());
    }

    constexpr bool is_relative() const noexcept
    {
        return !is_absolute();
    }

    constexpr bool is_dot_or_dotdot() const noexcept
    {
        return os::path::is_dot_or_dotdot(data(), size());
    }

    //=========================================================================
    // compare
    //=========================================================================

    // See the note on the operators below
    constexpr int compare(view_type other) const noexcept
    {
        return os::path::compare(data(), size(), other.data(), other.size());
    }

private:

    constexpr const T* data() const noexcept
    {
        return static_cast<const Derived*>(this)->data();
    }

    constexpr size_t size() const noexcept
    {
        return static_cast<const Derived*>(this)->size();
    }

    constexpr view_type sub(os::path::substring s) const noexcept
    {
        return view_type(data() + s.pos, s.size);
    }

    constexpr Tail tail(os::path::substring s) const noexcept
    {
        return Tail(data() + s.pos, s.size);
    }
};

template <typename P>
struct path_char
{
    using type = typename P::value_type;
};

// one is a path, and the other is a path or a string with the same characters
template <typename L, typename R, bool = traits::is_path<L>::value || traits::is_path<R>::value>
struct is_path_comparable : traits::false_type
{};

template <typename L, typename R>
struct is_path_comparable<L, R, true>
{
    using view_type = basic_path_view<typename path_char<typename traits::conditional<traits::is_path<L>::value, L, R>::type>::type>;
    static constexpr bool value = traits::is_convertible<const L&, view_type>::value && traits::is_convertible<const R&, view_type>::value;
};

template <typename L, typename R>
constexpr int compare_paths(const L& lhs, const R& rhs) noexcept
{
    using view_type = typename is_path_comparable<L, R>::view_type;
    return view_type(lhs).compare(view_type(rhs));
}

} // namespace detail

//=============================================================================
// comparison operators
//=============================================================================
// Compares the text, element by element. Separators are equal however they are written
// ("a//b" == "a/b"), but nothing is resolved: "a/./b" != "a/b", and case matters. So equal paths are
// the same place in the filesystem, but others can be too: only the filesystem knows.
//=============================================================================

template <typename L, typename R, VX_REQUIRES(detail::is_path_comparable<L, R>::value)>
constexpr bool operator==(const L& lhs, const R& rhs) noexcept
{
    return detail::compare_paths(lhs, rhs) == 0;
}

template <typename L, typename R, VX_REQUIRES(detail::is_path_comparable<L, R>::value)>
constexpr bool operator!=(const L& lhs, const R& rhs) noexcept
{
    return detail::compare_paths(lhs, rhs) != 0;
}

template <typename L, typename R, VX_REQUIRES(detail::is_path_comparable<L, R>::value)>
constexpr bool operator<(const L& lhs, const R& rhs) noexcept
{
    return detail::compare_paths(lhs, rhs) < 0;
}

template <typename L, typename R, VX_REQUIRES(detail::is_path_comparable<L, R>::value)>
constexpr bool operator>(const L& lhs, const R& rhs) noexcept
{
    return detail::compare_paths(lhs, rhs) > 0;
}

template <typename L, typename R, VX_REQUIRES(detail::is_path_comparable<L, R>::value)>
constexpr bool operator<=(const L& lhs, const R& rhs) noexcept
{
    return detail::compare_paths(lhs, rhs) <= 0;
}

template <typename L, typename R, VX_REQUIRES(detail::is_path_comparable<L, R>::value)>
constexpr bool operator>=(const L& lhs, const R& rhs) noexcept
{
    return detail::compare_paths(lhs, rhs) >= 0;
}

//=============================================================================
// hash
//=============================================================================

// Equal paths have the same hash, also if their types are different. Not the same as the hash of the
// string, because "a//b" == "a/b".
template <typename P>
struct hash<P, VX_TRAITS_REQUIRES_TYPE(traits::is_path<P>::value)>
{
    using is_avalanching = void;

    hash_t operator()(const P& p) const noexcept
    {
        const auto* const data = p.data();
        const auto root = os::path::parse_root_directory(data, p.size());

        // a root name can have either separator
        hash_t h = root.size != 0;
        for (size_t i = 0; i < root.pos; ++i)
        {
            const bool is_separator = os::path::is_directory_separator(data[i]);
            h = hashing::combine(h, static_cast<hash_t>(is_separator ? P::preferred_separator : data[i]));
        }

        for (auto it = p.begin(); it != p.end(); ++it)
        {
            const auto name = *it;
            if (static_cast<size_t>(name.data() - data) >= root.pos + (root.size != 0))
            {
                h = hashing::combine(h, hashing::hash_bytes(name.data(), name.size() * sizeof(*data)));
            }
        }
        return hashing::mix_bits(h);
    }
};

} // namespace vx
