#pragma once

#include "vertex/base/hash.hpp"
#include "vertex/base/memory/addressof.hpp"
#include "vertex/std/container/_common/static_table_base.hpp"

namespace vx {

//=========================================================================
// static_map
//=========================================================================

// A map with room for exactly N elements stored inside the object. It never allocates. Copies
// and moves are trivial when K and V allow it.
//
// A lookup compares one key after another, so this is for small maps. flat_map finds keys faster
// from about 8 integers on, and for strings even sooner. K needs no hash. The order of the
// elements is not kept when one is erased.
//
// Elements are map_pair<const K, V>, with the members key and value
template <typename K, typename V, size_t N, typename Eq = typename detail::select_eq<K, hash<K>>::type>
class static_map : public detail::static_table_base<static_map<K, V, N, Eq>, detail::map_slot<K, V>, N, Eq>
{
    using base = detail::static_table_base<static_map, detail::map_slot<K, V>, N, Eq>;
    using base::find_or_emplace;
    using base::find_value;
    using base::verified;

    template <typename K2, typename V2, size_t A, size_t B, typename Eq2>
    friend bool operator==(const static_map<K2, V2, A, Eq2>& a, const static_map<K2, V2, B, Eq2>& b) noexcept;

public:

    using typename base::insert_result;
    using typename base::key_type;
    using mapped_type = V;

    template <typename Q>
    using key_arg = typename base::template key_arg<Q>;

    static_map() noexcept = default;
    using base::base;
    using base::operator=;

    //=========================================================================
    // element access
    //=========================================================================

    // the value of a key, or nullptr
    template <typename Q = key_type>
    mapped_type* get(const key_arg<Q>& key) noexcept
    {
        auto* element = find_value(key);
        return element ? mem::addressof(element->value) : nullptr;
    }

    template <typename Q = key_type>
    const mapped_type* get(const key_arg<Q>& key) const noexcept
    {
        const auto* element = find_value(key);
        return element ? mem::addressof(element->value) : nullptr;
    }

    template <typename Q = key_type>
    expected<mapped_type&, error> at(const key_arg<Q>& key) noexcept
    {
        mapped_type* p = get<Q>(key);
        VX_RET_UNEXPECTED_ERR_IF(!p, err::out_of_range);
        return *p;
    }

    template <typename Q = key_type>
    expected<const mapped_type&, error> at(const key_arg<Q>& key) const noexcept
    {
        const mapped_type* p = get<Q>(key);
        VX_RET_UNEXPECTED_ERR_IF(!p, err::out_of_range);
        return *p;
    }

    // Inserts a value-initialized element if the key is missing. Use try_emplace_checked
    // to handle a full map.
    mapped_type& operator[](const key_type& key) noexcept
    {
        return try_emplace(key).it->value;
    }

    mapped_type& operator[](key_type&& key) noexcept
    {
        return try_emplace(vx::move(key)).it->value;
    }

    // requires: contains(key)
    template <typename Q = key_type>
    mapped_type& get_assume_present(const key_arg<Q>& key) noexcept
    {
        return base::template find_value<true>(key)->value;
    }

    template <typename Q = key_type>
    const mapped_type& get_assume_present(const key_arg<Q>& key) const noexcept
    {
        return base::template find_value<true>(key)->value;
    }

    //=========================================================================
    // try_emplace
    //=========================================================================

    // Builds the value from args, but only if the key is missing. Otherwise args are
    // not touched.
    template <typename... Args>
    insert_result try_emplace(const key_type& key, Args&&... args) noexcept
    {
        return verified(try_emplace_checked(key, vx::forward<Args>(args)...));
    }

    template <typename... Args>
    insert_result try_emplace(key_type&& key, Args&&... args) noexcept
    {
        return verified(try_emplace_checked(vx::move(key), vx::forward<Args>(args)...));
    }

    template <typename... Args>
    expected<insert_result, error> try_emplace_checked(const key_type& key, Args&&... args) noexcept
    {
        return find_or_emplace(key, key, vx::forward<Args>(args)...);
    }

    template <typename... Args>
    expected<insert_result, error> try_emplace_checked(key_type&& key, Args&&... args) noexcept
    {
        return find_or_emplace(key, vx::move(key), vx::forward<Args>(args)...);
    }

    //=========================================================================
    // insert_or_assign
    //=========================================================================

private:

    template <typename Key, typename Value>
    expected<insert_result, error> emplace_or_assign(Key&& key, Value&& value) noexcept
    {
        // value is only moved from if it was inserted
        auto r = find_or_emplace(key, static_cast<Key&&>(key), vx::forward<Value>(value));
        if (r && !r.value().inserted)
        {
            r.value().it->value = vx::forward<Value>(value);
        }
        return r;
    }

public:

    template <typename Value>
    insert_result insert_or_assign(const key_type& key, Value&& value) noexcept
    {
        return verified(emplace_or_assign(key, vx::forward<Value>(value)));
    }

    template <typename Value>
    insert_result insert_or_assign(key_type&& key, Value&& value) noexcept
    {
        return verified(emplace_or_assign(vx::move(key), vx::forward<Value>(value)));
    }

    template <typename Value>
    expected<insert_result, error> insert_or_assign_checked(const key_type& key, Value&& value) noexcept
    {
        return emplace_or_assign(key, vx::forward<Value>(value));
    }

    template <typename Value>
    expected<insert_result, error> insert_or_assign_checked(key_type&& key, Value&& value) noexcept
    {
        return emplace_or_assign(vx::move(key), vx::forward<Value>(value));
    }
};

// the order of the elements does not matter
template <typename K, typename V, size_t A, size_t B, typename Eq>
bool operator==(const static_map<K, V, A, Eq>& a, const static_map<K, V, B, Eq>& b) noexcept
{
    return a.equals(b);
}

template <typename K, typename V, size_t A, size_t B, typename Eq>
bool operator!=(const static_map<K, V, A, Eq>& a, const static_map<K, V, B, Eq>& b) noexcept
{
    return !(a == b);
}

} // namespace vx
