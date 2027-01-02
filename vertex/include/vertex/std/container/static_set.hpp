#pragma once

#include "vertex/base/hash.hpp"
#include "vertex/std/container/_common/static_table_base.hpp"

namespace vx {

//=========================================================================
// static_set
//=========================================================================

// A set with room for exactly N keys stored inside the object. It never allocates. Copies and
// moves are trivial when K allows it.
//
// A lookup compares one key after another, so this is for small sets. flat_set finds keys faster
// from about 8 integers on, and for strings even sooner. K needs no hash. The order of the keys
// is not kept when one is erased.
template <typename K, size_t N, typename Eq = typename detail::select_eq<K, hash<K>>::type>
class static_set : public detail::static_table_base<static_set<K, N, Eq>, detail::set_slot<K>, N, Eq>
{
    using base = detail::static_table_base<static_set, detail::set_slot<K>, N, Eq>;

    template <typename K2, size_t A, size_t B, typename Eq2>
    friend bool operator==(const static_set<K2, A, Eq2>& a, const static_set<K2, B, Eq2>& b) noexcept;

public:

    static_set() noexcept = default;
    using base::base;
    using base::operator=;
};

// the order of the keys does not matter
template <typename K, size_t A, size_t B, typename Eq>
bool operator==(const static_set<K, A, Eq>& a, const static_set<K, B, Eq>& b) noexcept
{
    return a.equals(b);
}

template <typename K, size_t A, size_t B, typename Eq>
bool operator!=(const static_set<K, A, Eq>& a, const static_set<K, B, Eq>& b) noexcept
{
    return !(a == b);
}

} // namespace vx
