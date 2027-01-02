#pragma once

// The interface shared by hash_set and hash_map, on top of either table.

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/error/verify.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_convertible.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/traits/remove_cv_ref.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/core/container/_hash/hash_common.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace detail {

template <typename T, typename = void>
struct is_transparent : traits::false_type
{};

template <typename T>
struct is_transparent<T, traits::void_t<typename T::is_transparent>> : traits::true_type
{};

// The key type of a lookup: K, or any type if the hasher and eq are transparent. A
// transparent hasher can have a lookup_type, which all of them are converted to, so that
// there is only one version of the code. Not std::conditional, because Q has to stay deducible.
template <typename Hash, typename = void>
struct transparent_key
{
    template <typename Q, typename K>
    using type = Q;
};

template <typename Hash>
struct transparent_key<Hash, traits::void_t<typename Hash::lookup_type>>
{
    template <typename Q, typename K>
    using type = typename Hash::lookup_type;
};

template <bool Transparent, typename Hash>
struct lookup_key : transparent_key<Hash>
{};

template <typename Hash>
struct lookup_key<false, Hash>
{
    template <typename Q, typename K>
    using type = K;
};

template <typename Derived, typename Table, typename Hash, typename Eq, typename Allocator>
class hash_table_base
{
    template <typename, typename, typename, typename, typename>
    friend class hash_table_base; // merge

protected:

    using slot = typename Table::slot;

    Table m_table;

public:

    //=========================================================================
    // member types
    //=========================================================================

    using key_type = typename slot::key_type;
    using value_type = typename slot::value_type;
    using init_type = typename slot::init_type; // what insert takes: for a map, the key is not const
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using hasher_type = Hash;
    using eq_type = Eq;
    using allocator_type = Allocator;
    using iterator = typename Table::iterator;
    using const_iterator = typename Table::const_iterator;
    using insert_result = typename Table::insert_result; // { it, inserted }

    template <typename Q>
    using key_arg = typename lookup_key<is_transparent<Hash>::value && is_transparent<Eq>::value, Hash>::template type<Q, key_type>;

    //=========================================================================
    // constructors
    //=========================================================================

    hash_table_base() = default;

    explicit hash_table_base(const Hash& h, const Eq& e = Eq(), const Allocator& a = Allocator())
        : m_table(h, e, a)
    {}

    explicit hash_table_base(size_type capacity, const Hash& h = Hash(), const Eq& e = Eq(), const Allocator& a = Allocator())
        : m_table(h, e, a)
    {
        VX_VERIFY(reserve(capacity));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    hash_table_base(IT first, IT last, size_type capacity = 0, const Hash& h = Hash(), const Eq& e = Eq(), const Allocator& a = Allocator())
        : hash_table_base(capacity, h, e, a)
    {
        insert(first, last);
    }

    hash_table_base(std::initializer_list<init_type> init, size_type capacity = 0, const Hash& h = Hash(), const Eq& e = Eq(), const Allocator& a = Allocator())
        : hash_table_base(init.begin(), init.end(), capacity, h, e, a)
    {}

    hash_table_base(const hash_table_base& other)
        : m_table(other.m_table.hasher(), other.m_table.eq(), other.m_table.allocator())
    {
        VX_VERIFY(m_table.clone_from(other.m_table));
    }

    hash_table_base(hash_table_base&&) noexcept = default;

    //=========================================================================
    // fallible construction
    //=========================================================================

    static expected<Derived, error> create(size_type capacity = 0, const Hash& h = Hash(), const Eq& e = Eq(), const Allocator& a = Allocator())
    {
        Derived d(h, e, a);
        const success ok = d.reserve(capacity);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return d;
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static expected<Derived, error> create(IT first, IT last, size_type capacity = 0, const Hash& h = Hash(), const Eq& e = Eq(), const Allocator& a = Allocator())
    {
        auto d = create(capacity, h, e, a);
        if (d)
        {
            const success ok = d.value().insert_checked(first, last);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        }
        return d;
    }

    static expected<Derived, error> create(std::initializer_list<init_type> init, size_type capacity = 0, const Hash& h = Hash(), const Eq& e = Eq(), const Allocator& a = Allocator())
    {
        return create(init.begin(), init.end(), capacity, h, e, a);
    }

    static expected<Derived, error> create(const Derived& other)
    {
        return create(other, other.get_allocator());
    }

    static expected<Derived, error> create(const Derived& other, const Allocator& a)
    {
        Derived d(other.hash_function(), other.key_eq(), a);
        const success ok = static_cast<hash_table_base&>(d).m_table.clone_from(static_cast<const hash_table_base&>(other).m_table);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return d;
    }

    static expected<Derived, error> create(Derived&& other) noexcept
    {
        return Derived(vx::move(other));
    }

    //=========================================================================
    // assignment
    //=========================================================================

    hash_table_base& operator=(const hash_table_base& other)
    {
        VX_VERIFY(assign(other));
        return *this;
    }

    hash_table_base& operator=(hash_table_base&& other) noexcept
    {
        Table tmp(vx::move(other.m_table));
        m_table.swap(tmp);
        return *this;
    }

    Derived& operator=(std::initializer_list<init_type> init)
    {
        VX_VERIFY(assign(init));
        return static_cast<Derived&>(*this);
    }

    // If assign fails, *this is unchanged. It keeps its allocator.
    success assign(const hash_table_base& other)
    {
        if (this != &other)
        {
            Table tmp(other.m_table.hasher(), other.m_table.eq(), get_allocator());
            const success ok = tmp.clone_from(other.m_table);
            VX_RET_ERR_IF(!ok, ok);
            m_table.swap(tmp);
        }
        return success{};
    }

    success assign(hash_table_base&& other) noexcept
    {
        operator=(vx::move(other));
        return success{};
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign(IT first, IT last)
    {
        auto tmp = create(first, last, 0, hash_function(), key_eq(), get_allocator());
        VX_RET_ERR_IF(!tmp, tmp.error());
        swap(tmp.value());
        return success{};
    }

    success assign(std::initializer_list<init_type> init)
    {
        return assign(init.begin(), init.end());
    }

    void swap(hash_table_base& other) noexcept
    {
        m_table.swap(other.m_table);
    }

    friend void swap(Derived& a, Derived& b) noexcept
    {
        a.swap(b);
    }

    //=========================================================================
    // observers
    //=========================================================================

    allocator_type get_allocator() const noexcept
    {
        return m_table.allocator();
    }

    hasher_type hash_function() const
    {
        return m_table.hasher();
    }

    eq_type key_eq() const
    {
        return m_table.eq();
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() noexcept
    {
        return m_table.begin();
    }

    const_iterator begin() const noexcept
    {
        return m_table.begin();
    }

    const_iterator cbegin() const noexcept
    {
        return m_table.begin();
    }

    iterator end() noexcept
    {
        return m_table.end();
    }

    const_iterator end() const noexcept
    {
        return m_table.end();
    }

    const_iterator cend() const noexcept
    {
        return m_table.end();
    }

    //=========================================================================
    // capacity
    //=========================================================================

    bool empty() const noexcept
    {
        return size() == 0;
    }

    size_type size() const noexcept
    {
        return m_table.size();
    }

    // the largest size the table can grow to, if there is enough memory
    size_type max_size() const noexcept
    {
        return m_table.max_size();
    }

    // number of elements the current allocation is made for
    size_type capacity() const noexcept
    {
        return m_table.capacity();
    }

    // makes room for `count` elements in total
    success reserve(size_type count) noexcept
    {
        return m_table.reserve(count);
    }

    success shrink_to_fit() noexcept
    {
        return m_table.shrink_to_fit();
    }

    // keeps the allocation
    void clear() noexcept
    {
        m_table.clear();
    }

    void clear_and_deallocate() noexcept
    {
        m_table.clear_and_deallocate();
    }

    //=========================================================================
    // lookup
    //=========================================================================

    template <typename Q = key_type>
    iterator find(const key_arg<Q>& key) noexcept
    {
        return m_table.find(key);
    }

    template <typename Q = key_type>
    const_iterator find(const key_arg<Q>& key) const noexcept
    {
        return m_table.find(key);
    }

    template <typename Q = key_type>
    bool contains(const key_arg<Q>& key) const noexcept
    {
        return m_table.find_value(key) != nullptr;
    }

    //=========================================================================
    // insert / emplace (failure is fatal) and *_checked (failure is returned)
    //=========================================================================

protected:

    static insert_result verified(const expected<insert_result, error>& r) noexcept
    {
        VX_VERIFY(r);
        return r.value();
    }

public:

    // If the key is already there, nothing is inserted. Arguments must not refer to an
    // element of a flat table, because growing moves it. For a node table they can.

    insert_result insert(const init_type& value)
    {
        return verified(slot::insert(m_table, value));
    }

    insert_result insert(init_type&& value)
    {
        return verified(slot::insert(m_table, vx::move(value)));
    }

    // Maps only: an element of another map. A template, so that { key, value } is not ambiguous.
    template <typename Value, VX_REQUIRES(traits::is_same<Value, value_type>::value && !traits::is_same<Value, init_type>::value)>
    insert_result insert(const Value& value)
    {
        return verified(slot::insert(m_table, value));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    void insert(IT first, IT last)
    {
        VX_VERIFY(insert_checked(first, last));
    }

    void insert(std::initializer_list<init_type> init)
    {
        insert(init.begin(), init.end());
    }

    expected<insert_result, error> insert_checked(const init_type& value)
    {
        return slot::insert(m_table, value);
    }

    expected<insert_result, error> insert_checked(init_type&& value)
    {
        return slot::insert(m_table, vx::move(value));
    }

    template <typename Value, VX_REQUIRES(traits::is_same<Value, value_type>::value && !traits::is_same<Value, init_type>::value)>
    expected<insert_result, error> insert_checked(const Value& value)
    {
        return slot::insert(m_table, value);
    }

    // If this fails, the elements inserted so far stay
    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success insert_checked(IT first, IT last)
    {
        if constexpr (traits::is_forward_iterator<IT>::value)
        {
            const success ok = reserve_extra(static_cast<size_type>(vx::distance(first, last)));
            VX_RET_ERR_IF(!ok, ok);
        }

        for (; first != last; ++first)
        {
            const auto r = insert_checked(*first);
            VX_RET_ERR_IF(!r, r.error());
        }
        return success{};
    }

    success insert_checked(std::initializer_list<init_type> init)
    {
        return insert_checked(init.begin(), init.end());
    }

    // Always builds the element, even if the key is already there
    template <typename... Args>
    insert_result emplace(Args&&... args)
    {
        return insert(slot::make(vx::forward<Args>(args)...));
    }

    template <typename... Args>
    expected<insert_result, error> emplace_checked(Args&&... args)
    {
        return insert_checked(slot::make(vx::forward<Args>(args)...));
    }

private:

    success reserve_extra(size_type count) noexcept
    {
        // some of them may be duplicates, so exceeding max_size is not an error yet
        const size_type room = max_size() - size();
        return reserve(size() + (count < room ? count : room));
    }

public:

    //=========================================================================
    // merge
    //=========================================================================

    // Moves the elements of source whose key is not in *this. The others stay in source.
    template <typename D2, typename T2, typename H2, typename E2, typename A2, VX_REQUIRES(traits::is_same<typename T2::value_type, value_type>::value)>
    success merge(hash_table_base<D2, T2, H2, E2, A2>& source)
    {
        if (static_cast<const void*>(this) == static_cast<const void*>(&source))
        {
            return success{};
        }

        const success ok = reserve_extra(source.size());
        VX_RET_ERR_IF(!ok, ok);

        for (auto it = source.begin(); it != source.end();)
        {
            const auto current = it;
            ++it;

            const auto r = slot::extract(m_table, const_cast<value_type&>(*current));
            VX_RET_ERR_IF(!r, r.error());
            if (r.value().inserted)
            {
                source.m_table.erase(current);
            }
        }
        return success{};
    }

    template <typename D2, typename T2, typename H2, typename E2, typename A2, VX_REQUIRES(traits::is_same<typename T2::value_type, value_type>::value)>
    success merge(hash_table_base<D2, T2, H2, E2, A2>&& source)
    {
        return merge(source);
    }

    //=========================================================================
    // erase
    //=========================================================================

    // returns the next element
    iterator erase(const_iterator pos) noexcept
    {
        iterator next = m_table.mutable_iterator(pos);
        ++next;
        m_table.erase(pos);
        return next;
    }

    template <typename Q = key_type, VX_REQUIRES(!traits::is_convertible<const key_arg<Q>&, const_iterator>::value)>
    bool erase(const key_arg<Q>& key) noexcept
    {
        return m_table.erase_key(key);
    }

    //=========================================================================
    // precondition ops
    //
    // These skip runtime checks. Preconditions are only asserted.
    //
    //   unique     the key is not in the table. Otherwise it ends up in there twice.
    //   capacity   there is room: reserve(n) was called, size() < n, and nothing was
    //              erased since. Erasing can leave markers in a flat table that use up
    //              capacity. Arguments may refer to elements, because nothing moves.
    //   present    the key is in the table
    //=========================================================================

protected:

    // passes an element on as it is, and turns anything else into one
    template <typename Value>
    static decltype(auto) to_element(Value&& value)
    {
        using U = typename traits::remove_cv_ref<Value>::type;
        if constexpr (traits::is_same<U, init_type>::value || traits::is_same<U, value_type>::value)
        {
            return static_cast<Value&&>(value);
        }
        else
        {
            return init_type(static_cast<Value&&>(value));
        }
    }

    template <hash_assume Assume, typename Value>
    expected<insert_result, error> insert_assume(Value&& value)
    {
        VX_ASSERT(!(Assume & assume_unique) || !contains(slot::key(value)));
        return slot::template insert<Assume>(m_table, static_cast<Value&&>(value));
    }

public:

    // Value is an element, or something that converts to one

    template <typename Value = init_type>
    insert_result insert_assume_capacity(Value&& value)
    {
        return verified(insert_assume<assume_capacity>(to_element(vx::forward<Value>(value))));
    }

    template <typename Value = init_type>
    iterator insert_assume_unique(Value&& value)
    {
        return verified(insert_assume<assume_unique>(to_element(vx::forward<Value>(value)))).it;
    }

    template <typename Value = init_type>
    iterator insert_assume_unique_and_capacity(Value&& value)
    {
        return verified(insert_assume<assume_unique | assume_capacity>(to_element(vx::forward<Value>(value)))).it;
    }

    template <typename Value = init_type>
    expected<insert_result, error> insert_assume_unique_checked(Value&& value)
    {
        return insert_assume<assume_unique>(to_element(vx::forward<Value>(value)));
    }

    template <typename... Args>
    insert_result emplace_assume_capacity(Args&&... args)
    {
        return insert_assume_capacity(slot::make(vx::forward<Args>(args)...));
    }

    template <typename... Args>
    iterator emplace_assume_unique(Args&&... args)
    {
        return insert_assume_unique(slot::make(vx::forward<Args>(args)...));
    }

    template <typename... Args>
    iterator emplace_assume_unique_and_capacity(Args&&... args)
    {
        return insert_assume_unique_and_capacity(slot::make(vx::forward<Args>(args)...));
    }

    // The keys must also differ from each other
    template <typename IT, VX_REQUIRES(traits::is_forward_iterator<IT>::value)>
    void insert_assume_unique(IT first, IT last)
    {
        VX_VERIFY(reserve(size() + static_cast<size_type>(vx::distance(first, last))));
        for (; first != last; ++first)
        {
            insert_assume_unique_and_capacity(*first);
        }
    }

    template <typename Q = key_type>
    iterator find_assume_present(const key_arg<Q>& key) noexcept
    {
        VX_ASSERT(m_table.find(key) != m_table.end());
        return m_table.find_assume_present(key);
    }

    template <typename Q = key_type>
    const_iterator find_assume_present(const key_arg<Q>& key) const noexcept
    {
        VX_ASSERT(m_table.find(key) != m_table.end());
        return m_table.find_assume_present(key);
    }

    template <typename Q = key_type>
    void erase_assume_present(const key_arg<Q>& key) noexcept
    {
        VX_ASSERT(m_table.find(key) != m_table.end());
        m_table.erase(m_table.find_assume_present(key));
    }

    //=========================================================================
    // comparison
    //=========================================================================

    // the order of the elements does not matter
    friend bool operator==(const Derived& a, const Derived& b)
    {
        if (a.size() != b.size())
        {
            return false;
        }

        for (const value_type& v : a)
        {
            const value_type* other = static_cast<const hash_table_base&>(b).m_table.find_value(slot::key(v));
            if (!other || !slot::mapped_equal(v, *other))
            {
                return false;
            }
        }
        return true;
    }

    friend bool operator!=(const Derived& a, const Derived& b)
    {
        return !(a == b);
    }
};

} // namespace detail
} // namespace vx
