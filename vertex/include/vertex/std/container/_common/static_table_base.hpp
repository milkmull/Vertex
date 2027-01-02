#pragma once

// The backend shared by static_map and static_set.

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/error/verify.hpp"
#include "vertex/base/hash.hpp"
#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/conditional.hpp"
#include "vertex/base/traits/is_convertible.hpp"
#include "vertex/base/traits/is_empty.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/std/algorithm/copy.hpp"
#include "vertex/std/algorithm/lifetime.hpp"
#include "vertex/std/container/_common/pointer_iterator.hpp"
#include "vertex/std/container/_common/static_array_base.hpp"
#include "vertex/std/container/_hash/hash_common.hpp"
#include "vertex/std/initializer_list.hpp"
#include "vertex/std/traits/iterator_traits.hpp"

namespace vx {
namespace detail {

//=========================================================================
// copy and move
//=========================================================================

// Not static_array_base, because the elements of a map have a const key, and can't be assigned.

// Trivial copies move all N slots as bytes, used or not.
template <typename Slot, size_t N, bool = static_array_is_trivial<typename Slot::init_type>::value>
struct static_table_storage : static_array_storage<typename Slot::value_type, N>
{};

// Element by element. Moving leaves the source empty.
template <typename Slot, size_t N>
struct static_table_storage<Slot, N, false> : static_array_storage<typename Slot::value_type, N>
{
    static_table_storage() noexcept = default;

    static_table_storage(const static_table_storage& other) noexcept
    {
        copy_from(other);
    }

    static_table_storage(static_table_storage&& other) noexcept
    {
        take_from(other);
    }

    static_table_storage& operator=(const static_table_storage& other) noexcept
    {
        if (this != &other)
        {
            range::destroy(this->slots(), this->m_size);
            copy_from(other);
        }
        return *this;
    }

    static_table_storage& operator=(static_table_storage&& other) noexcept
    {
        if (this != &other)
        {
            range::destroy(this->slots(), this->m_size);
            take_from(other);
        }
        return *this;
    }

private:

    void copy_from(const static_table_storage& other) noexcept
    {
        range::copy_uninitialized_n(this->slots(), other.slots(), static_cast<size_t>(other.m_size));
        this->m_size = other.m_size;
    }

    void take_from(static_table_storage& other) noexcept
    {
        for (size_t i = 0; i < other.m_size; ++i)
        {
            relocate_slot<Slot>(this->slots() + i, other.slots() + i);
        }
        this->m_size = other.m_size;
        other.m_size = 0;
    }
};

//=========================================================================
// table
//=========================================================================

// Up to N elements with different keys, in an array inside the object. A lookup compares the
// key with one element after another, so keys only need an Eq.
template <typename Derived, typename Slot, size_t N, typename Eq>
class static_table_base : private static_table_storage<Slot, N>
{
    static_assert(N > 0, "N must not be 0");
    static_assert(traits::is_empty<Eq>::value, "Eq is not stored, so it can't have state");

    friend Slot; // calls find_or_emplace

    template <typename, typename, size_t, typename>
    friend class static_table_base;

protected:

    using slot = Slot;

public:

    //=========================================================================
    // member types
    //=========================================================================

    using key_type = typename slot::key_type;
    using value_type = typename slot::value_type;
    using init_type = typename slot::init_type; // what insert takes: for a map, the key is not const
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using eq_type = Eq;
    using iterator = pointer_iterator<Derived, typename slot::iterator_value>;
    using const_iterator = pointer_iterator<Derived, const value_type>;

    struct insert_result
    {
        iterator it; // the new element, or the one that was already there
        bool inserted;
    };

private:

    // The default eq comes from hash<K>, which can also have the type to look up with
    using default_hash = hash<key_type>;
    static constexpr bool is_default_eq = traits::is_same<Eq, typename select_eq<key_type, default_hash>::type>::value;
    using lookup_source = typename traits::conditional<is_default_eq, default_hash, Eq>::type;

public:

    // key_type, or any type if Eq is transparent
    template <typename Q>
    using key_arg = typename lookup_key<is_transparent<Eq>::value, lookup_source>::template type<Q, key_type>;

private:

    void set_size(size_type n) noexcept
    {
        this->m_size = static_cast<static_size_t<N>>(n);
    }

    // const, like the lookups of the hash tables. The callers add const back.
    value_type* element(size_type i) const noexcept
    {
        return const_cast<value_type*>(this->slots()) + i;
    }

    value_type* element(const_iterator pos) const noexcept
    {
        const size_type i = static_cast<size_type>(pos.ptr() - this->slots());
        VX_ASSERT(i < size());
        return element(i);
    }

    void erase_element(value_type* p) noexcept
    {
        value_type* last = element(size() - 1);
        mem::destroy_in_place(p);
        if (p != last)
        {
            relocate_slot<slot>(p, last);
        }
        set_size(size() - 1);
    }

protected:

    // The element, or nullptr. Present: the key is in the table.
    template <bool Present = false, typename Q>
    value_type* find_value(const Q& key) const noexcept
    {
        VX_ASSERT(!Present || find_value(key));
        value_type* p = element(0);
        value_type* const last = p + size();
        for (; Present || p != last; ++p)
        {
            if (Eq{}(key, slot::key(*p)))
            {
                return p;
            }
        }
        return nullptr;
    }

    // args are what Slot::construct takes. Existing elements never move, so args may refer to them.
    template <hash_assume Assume = assume_nothing, typename Q, typename... Args>
    expected<insert_result, error> find_or_emplace(const Q& key, Args&&... args) noexcept
    {
        if constexpr (Assume & assume_unique)
        {
            VX_ASSERT(!find_value(key));
        }
        else if (value_type* p = find_value(key))
        {
            return insert_result{ iterator(p), false };
        }

        if constexpr (Assume & assume_capacity)
        {
            VX_ASSERT(!full());
        }
        else
        {
            VX_RET_UNEXPECTED_ERR_IF(full(), err::size_error);
        }

        const size_type n = size();
        value_type* p = element(n);
        slot::construct(p, vx::forward<Args>(args)...);
        set_size(n + 1);
        return insert_result{ iterator(p), true };
    }

    static insert_result verified(const expected<insert_result, error>& r) noexcept
    {
        VX_VERIFY(r);
        return r.value();
    }

    template <typename D2, size_t M>
    bool equals(const static_table_base<D2, Slot, M, Eq>& other) const noexcept
    {
        if (size() != other.size())
        {
            return false;
        }

        for (const value_type& v : *this)
        {
            const value_type* match = other.find_value(slot::key(v));
            if (!match || !slot::mapped_equal(v, *match))
            {
                return false;
            }
        }
        return true;
    }

public:

    //=========================================================================
    // constructors
    //=========================================================================

    static_table_base() noexcept = default;

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static_table_base(IT first, IT last) noexcept
    {
        insert(first, last);
    }

    static_table_base(std::initializer_list<init_type> init) noexcept
    {
        insert(init);
    }

    // from a smaller one, which always fits
    template <typename D2, size_t M, VX_REQUIRES((M < N))>
    static_table_base(const static_table_base<D2, Slot, M, Eq>& other) noexcept
    {
        range::copy_uninitialized_n(this->slots(), other.slots(), other.size());
        set_size(other.size());
    }

    //=========================================================================
    // fallible construction
    //=========================================================================

    static expected<Derived, error> create() noexcept
    {
        return Derived();
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static expected<Derived, error> create(IT first, IT last) noexcept
    {
        Derived d;
        const success ok = d.insert_checked(first, last);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return d;
    }

    static expected<Derived, error> create(std::initializer_list<init_type> init) noexcept
    {
        return create(init.begin(), init.end());
    }

    //=========================================================================
    // assignment
    //=========================================================================

    Derived& operator=(std::initializer_list<init_type> init) noexcept
    {
        VX_VERIFY(assign(init));
        return static_cast<Derived&>(*this);
    }

    // If assign fails, *this is unchanged.
    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign(IT first, IT last) noexcept
    {
        Derived tmp;
        const success ok = tmp.insert_checked(first, last);
        VX_RET_ERR_IF(!ok, ok);
        static_cast<Derived&>(*this) = vx::move(tmp);
        return success{};
    }

    success assign(std::initializer_list<init_type> init) noexcept
    {
        return assign(init.begin(), init.end());
    }

    void swap(Derived& other) noexcept
    {
        Derived& self = static_cast<Derived&>(*this);
        Derived tmp(vx::move(self));
        self = vx::move(other);
        other = vx::move(tmp);
    }

    friend void swap(Derived& a, Derived& b) noexcept
    {
        a.swap(b);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() noexcept
    {
        return iterator(element(0));
    }

    const_iterator begin() const noexcept
    {
        return const_iterator(element(0));
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    iterator end() noexcept
    {
        return iterator(element(0) + size());
    }

    const_iterator end() const noexcept
    {
        return const_iterator(element(0) + size());
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    //=========================================================================
    // size and capacity
    //=========================================================================

    bool empty() const noexcept
    {
        return size() == 0;
    }

    bool full() const noexcept
    {
        return size() == N;
    }

    size_type size() const noexcept
    {
        return this->m_size;
    }

    static constexpr size_type capacity() noexcept
    {
        return N;
    }

    static constexpr size_type max_size() noexcept
    {
        return N;
    }

    // reserve and shrink_to_fit exist so generic code can also use a hash table
    success reserve(size_type count) const noexcept
    {
        VX_RET_ERR_IF(count > N, err::size_error);
        return success{};
    }

    success shrink_to_fit() const noexcept
    {
        return success{};
    }

    void clear() noexcept
    {
        range::destroy(this->slots(), size());
        set_size(0);
    }

    //=========================================================================
    // lookup
    //=========================================================================

    template <typename Q = key_type>
    iterator find(const key_arg<Q>& key) noexcept
    {
        value_type* p = find_value(key);
        return p ? iterator(p) : end();
    }

    template <typename Q = key_type>
    const_iterator find(const key_arg<Q>& key) const noexcept
    {
        const value_type* p = find_value(key);
        return p ? const_iterator(p) : end();
    }

    template <typename Q = key_type>
    bool contains(const key_arg<Q>& key) const noexcept
    {
        return find_value(key) != nullptr;
    }

    //=========================================================================
    // insert / emplace (failure is fatal) and *_checked (failure is returned)
    //
    // These only fail if the key is missing and there is no room for it.
    //=========================================================================

    insert_result insert(const init_type& value) noexcept
    {
        return verified(insert_checked(value));
    }

    insert_result insert(init_type&& value) noexcept
    {
        return verified(insert_checked(vx::move(value)));
    }

    // Maps only: an element of another map. A template, so that { key, value } is not ambiguous.
    template <typename Value, VX_REQUIRES(traits::is_same<Value, value_type>::value && !traits::is_same<Value, init_type>::value)>
    insert_result insert(const Value& value) noexcept
    {
        return verified(insert_checked(value));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    void insert(IT first, IT last) noexcept
    {
        VX_VERIFY(insert_checked(first, last));
    }

    void insert(std::initializer_list<init_type> init) noexcept
    {
        insert(init.begin(), init.end());
    }

    expected<insert_result, error> insert_checked(const init_type& value) noexcept
    {
        return slot::insert(*this, value);
    }

    expected<insert_result, error> insert_checked(init_type&& value) noexcept
    {
        return slot::insert(*this, vx::move(value));
    }

    template <typename Value, VX_REQUIRES(traits::is_same<Value, value_type>::value && !traits::is_same<Value, init_type>::value)>
    expected<insert_result, error> insert_checked(const Value& value) noexcept
    {
        return slot::insert(*this, value);
    }

    // If this fails, the elements inserted so far stay
    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success insert_checked(IT first, IT last) noexcept
    {
        for (; first != last; ++first)
        {
            const auto r = insert_checked(*first);
            VX_RET_ERR_IF(!r, r.error());
        }
        return success{};
    }

    success insert_checked(std::initializer_list<init_type> init) noexcept
    {
        return insert_checked(init.begin(), init.end());
    }

    // Always builds the element, even if the key is already there
    template <typename... Args>
    insert_result emplace(Args&&... args) noexcept
    {
        return insert(slot::make(vx::forward<Args>(args)...));
    }

    template <typename... Args>
    expected<insert_result, error> emplace_checked(Args&&... args) noexcept
    {
        return insert_checked(slot::make(vx::forward<Args>(args)...));
    }

    //=========================================================================
    // erase
    //
    // The last element takes the place of the erased one, so the order changes.
    //=========================================================================

    // Returns the next element to look at, which is at the same position
    iterator erase(const_iterator pos) noexcept
    {
        value_type* p = element(pos);
        erase_element(p);
        return iterator(p);
    }

    template <typename Q = key_type, VX_REQUIRES(!traits::is_convertible<const key_arg<Q>&, const_iterator>::value)>
    bool erase(const key_arg<Q>& key) noexcept
    {
        value_type* p = find_value(key);
        if (!p)
        {
            return false;
        }
        erase_element(p);
        return true;
    }

    //=========================================================================
    // precondition ops
    //
    // These skip runtime checks. Preconditions are only asserted.
    //
    //   unique     the key is missing. Otherwise it ends up in there twice. This skips the
    //              search, which is most of the work.
    //   capacity   !full()
    //=========================================================================

    // requires: unique
    insert_result insert_assume_unique(const init_type& value) noexcept
    {
        return verified(slot::template insert<assume_unique>(*this, value));
    }

    insert_result insert_assume_unique(init_type&& value) noexcept
    {
        return verified(slot::template insert<assume_unique>(*this, vx::move(value)));
    }

    // requires: unique, capacity
    insert_result insert_assume_unique_and_capacity(const init_type& value) noexcept
    {
        return slot::template insert<assume_unique | assume_capacity>(*this, value).value();
    }

    insert_result insert_assume_unique_and_capacity(init_type&& value) noexcept
    {
        return slot::template insert<assume_unique | assume_capacity>(*this, vx::move(value)).value();
    }
};

} // namespace detail
} // namespace vx
