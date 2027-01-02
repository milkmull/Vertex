#pragma once

// Chained hash table. Every element is a node of its own and never moves, so
// pointers to elements stay valid until the element is erased.
//
//   buckets: [ bucket 0 | ... | bucket mask | end ]
//   bucket:  node -> node -> null
//
// The extra bucket holds a marker that is never null, which is where iteration stops.

#include <iterator> // forward_iterator_tag

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/remove_const.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/std/container/_hash/hash_common.hpp"
#include "vertex/std/memory/allocator_traits.hpp"

namespace vx {

//=========================================================================
// options
//=========================================================================

// Options of node_set and node_map. Derive and redeclare the ones to change, see
// flat_hash_options.
struct node_hash_options
{
    // buckets of the first allocation. Must be a power of two.
    static constexpr size_t min_buckets = 4;

    // the bucket array grows by a factor of 2^growth_shift
    static constexpr size_t growth_shift = 1;

    // inserting more elements than this fails
    static constexpr size_t max_elements = static_cast<size_t>(-1);

    // Stores the hash in every node. Worth it for keys that are slow to hash or to
    // compare, like long strings.
    static constexpr bool cache_hash = false;

    // elements that `buckets` buckets hold before the table grows
    static constexpr size_t max_load(size_t buckets) noexcept
    {
        return buckets;
    }
};

namespace detail {

template <typename Options>
struct node_sizing
{
    static constexpr size_t min_mask = Options::min_buckets - 1;
    static constexpr size_t growth_shift = Options::growth_shift;

    static constexpr size_t load(size_t mask) noexcept
    {
        return mask ? Options::max_load(mask + 1) : 0;
    }
};

//=========================================================================
// node
//=========================================================================

struct hash_node_base
{
    hash_node_base* next;
};

template <bool CacheHash>
struct hash_node_link : hash_node_base
{
    hash_t hash;
};

template <>
struct hash_node_link<false> : hash_node_base
{};

template <typename T, bool CacheHash>
struct hash_node : hash_node_link<CacheHash>
{
    T value;
};

// Shared by all tables, and never written to
inline hash_node_base hash_node_end{ nullptr };
inline hash_node_base* hash_empty_buckets[2] = { nullptr, &hash_node_end };

//=========================================================================
// iterator
//=========================================================================

template <typename Node, typename Value>
class node_hash_iterator
{
    using link_ptr = hash_node_base*;

public:

    using iterator_category = std::forward_iterator_tag;
    using value_type = typename traits::remove_const<Value>::type;
    using difference_type = ptrdiff_t;
    using pointer = Value*;
    using reference = Value&;

    node_hash_iterator() noexcept = default;

    node_hash_iterator(link_ptr node, link_ptr* bucket) noexcept
        : m_node(node), m_bucket(bucket)
    {}

    // iterator to const_iterator
    template <typename U, VX_REQUIRES(traits::is_same<const U, Value>::value && !traits::is_same<U, Value>::value)>
    node_hash_iterator(const node_hash_iterator<Node, U>& other) noexcept
        : m_node(other.node()), m_bucket(other.bucket())
    {}

    link_ptr node() const noexcept
    {
        return m_node;
    }

    link_ptr* bucket() const noexcept
    {
        return m_bucket;
    }

    reference operator*() const noexcept
    {
        return static_cast<Node*>(m_node)->value;
    }

    pointer operator->() const noexcept
    {
        return mem::addressof(operator*());
    }

    node_hash_iterator& operator++() noexcept
    {
        m_node = m_node->next;
        while (!m_node)
        {
            m_node = *++m_bucket;
        }
        return *this;
    }

    node_hash_iterator operator++(int) noexcept
    {
        node_hash_iterator tmp = *this;
        ++*this;
        return tmp;
    }

    friend bool operator==(const node_hash_iterator& a, const node_hash_iterator& b) noexcept
    {
        return a.m_node == b.m_node;
    }

    friend bool operator!=(const node_hash_iterator& a, const node_hash_iterator& b) noexcept
    {
        return a.m_node != b.m_node;
    }

private:

    link_ptr m_node = nullptr;
    link_ptr* m_bucket = nullptr;
};

//=========================================================================
// data
//=========================================================================

// Node is only there for the debugger visualizer
template <typename Node>
struct node_hash_data
{
    hash_node_base** buckets = hash_empty_buckets; // never written to while mask is 0
    size_t mask = 0;                               // number of buckets - 1
    size_t size = 0;

    void link(hash_node_base* n, hash_t hash) noexcept
    {
        hash_node_base*& head = buckets[hash & mask];
        n->next = head;
        head = n;
        ++size;
    }
};

//=========================================================================
// table
//=========================================================================

template <typename Slot, typename Hash, typename Eq, typename Allocator, typename Options>
class node_hash_table
{
    using sizing = node_sizing<Options>;

    static_assert(is_valid_sizing<sizing>(0),
        "invalid node_hash_options: min_buckets must be a power of two and at least 2, growth_shift "
        "in [1, 15], and for every size max_load must be at least 1 and never shrink");

    using node = hash_node<typename Slot::value_type, Options::cache_hash>;
    using link_ptr = hash_node_base*;
    using data_type = node_hash_data<node>;

public:

    using slot = Slot;
    using value_type = typename Slot::value_type;
    using iterator = node_hash_iterator<node, typename Slot::iterator_value>;
    using const_iterator = node_hash_iterator<node, const value_type>;

    struct insert_result
    {
        iterator it;
        bool inserted;
    };

private:

    using node_allocator = typename mem::allocator_traits<Allocator>::template rebind_alloc<node>;
    using bucket_allocator = typename mem::allocator_traits<Allocator>::template rebind_alloc<link_ptr>;

    hash_storage<node_allocator, Hash, Eq, data_type> m_storage;

    //=========================================================================
    // allocation
    //=========================================================================

    size_t max_mask() const noexcept
    {
        const size_t count = mem::allocator_traits<bucket_allocator>::max_size(bucket_allocator(m_storage.allocator));
        constexpr size_t limit = static_cast<size_t>(PTRDIFF_MAX) / sizeof(link_ptr);
        return count < 2 ? 0 : floor_mask((count < limit ? count : limit) - 2);
    }

    success allocate_buckets(size_t mask, data_type& out) noexcept
    {
        VX_RET_ERR_IF(mask == 0, err::size_error);
        link_ptr* p = bucket_allocator(m_storage.allocator).allocate(mask + 2);
        VX_RET_ERR_IF(!p, err::out_of_memory);

        out = { p, mask, 0 };
        clear_buckets(out);
        p[mask + 1] = &hash_node_end;
        return success{};
    }

    static void clear_buckets(data_type& d) noexcept
    {
        for (size_t i = 0; i <= d.mask; ++i)
        {
            d.buckets[i] = nullptr;
        }
    }

    void deallocate_buckets() noexcept
    {
        data_type& d = m_storage.data;
        if (d.mask != 0)
        {
            bucket_allocator(m_storage.allocator).deallocate(d.buckets, d.mask + 2);
        }
    }

    // returns nullptr if the allocation fails
    template <typename... Args>
    node* create_node(hash_t hash, Args&&... args)
    {
        node* n = m_storage.allocator.allocate(1);
        if (n)
        {
            Slot::construct(mem::addressof(n->value), vx::forward<Args>(args)...);
            if constexpr (Options::cache_hash)
            {
                n->hash = hash;
            }
        }
        return n;
    }

    void destroy_node(link_ptr p) noexcept
    {
        node* n = static_cast<node*>(p);
        mem::destroy_in_place(mem::addressof(n->value));
        m_storage.allocator.deallocate(n, 1);
    }

    void destroy_nodes() noexcept
    {
        for (iterator it = begin(); it != end();)
        {
            const link_ptr n = it.node();
            ++it;
            destroy_node(n);
        }
    }

    hash_t node_hash(link_ptr p) const noexcept
    {
        const node* n = static_cast<const node*>(p);
        if constexpr (Options::cache_hash)
        {
            return n->hash;
        }
        else
        {
            return m_storage.hash_of(Slot::key(n->value));
        }
    }

    // relinks every node into a new bucket array
    VX_NO_INLINE success rehash(size_t mask) noexcept
    {
        data_type to;
        const success ok = allocate_buckets(mask, to);
        VX_RET_ERR_IF(!ok, ok);

        for (iterator it = begin(); it != end();)
        {
            const link_ptr n = it.node();
            ++it;
            to.link(n, node_hash(n));
        }

        deallocate_buckets();
        m_storage.data = to;
        return success{};
    }

    // grows the bucket array. Not inlined, to keep insert small.
    VX_NO_INLINE success grow_for(size_t count) noexcept
    {
        return rehash(next_mask<sizing>(m_storage.data.mask, count, max_mask()));
    }

    link_ptr* bucket_of(hash_t hash) const noexcept
    {
        return m_storage.data.buckets + (hash & m_storage.data.mask);
    }

    // The node of a key, or nullptr. Present: the key is in the table.
    template <bool Present = false, typename Q>
    link_ptr find_node(const Q& key, hash_t hash) const noexcept
    {
        for (link_ptr p = *bucket_of(hash); Present || p; p = p->next)
        {
            const node* n = static_cast<const node*>(p);
            if constexpr (Options::cache_hash)
            {
                if (n->hash != hash)
                {
                    continue;
                }
            }
            if (m_storage.eq(key, Slot::key(n->value)))
            {
                return p;
            }
        }
        return nullptr;
    }

public:

    //=========================================================================
    // construction
    //=========================================================================

    node_hash_table() = default;

    node_hash_table(const Hash& h, const Eq& e, const Allocator& a)
        : m_storage(h, e, node_allocator(a))
    {}

    node_hash_table(node_hash_table&&) noexcept = default;

    ~node_hash_table()
    {
        destroy_nodes();
        deallocate_buckets();
    }

    // *this must be new. Keeps its own hasher, which has to agree with the other one.
    // If a node can't be allocated, *this holds the elements copied so far.
    success clone_from(const node_hash_table& other)
    {
        const data_type& o = other.m_storage.data;
        if (o.size == 0)
        {
            return success{};
        }

        data_type& d = m_storage.data;
        const success ok = allocate_buckets(o.mask, d);
        VX_RET_ERR_IF(!ok, ok);

        for (size_t i = 0; i <= o.mask; ++i)
        {
            link_ptr* tail = d.buckets + i;
            for (link_ptr p = o.buckets[i]; p; p = p->next)
            {
                node* n = m_storage.allocator.allocate(1);
                VX_RET_ERR_IF(!n, err::out_of_memory);

                mem::construct_in_place(mem::addressof(n->value), static_cast<const node*>(p)->value);
                if constexpr (Options::cache_hash)
                {
                    n->hash = static_cast<const node*>(p)->hash;
                }
                n->next = nullptr;
                *tail = n;
                tail = &n->next;
                ++d.size;
            }
        }
        return success{};
    }

    void swap(node_hash_table& other) noexcept
    {
        m_storage.swap(other.m_storage);
    }

    //=========================================================================
    // observers
    //=========================================================================

    Allocator allocator() const noexcept
    {
        return Allocator(m_storage.allocator);
    }

    const Hash& hasher() const noexcept
    {
        return m_storage.hasher;
    }

    const Eq& eq() const noexcept
    {
        return m_storage.eq;
    }

    size_t size() const noexcept
    {
        return m_storage.data.size;
    }

    size_t capacity() const noexcept
    {
        return sizing::load(m_storage.data.mask);
    }

    size_t max_size() const noexcept
    {
        size_t n = mem::allocator_traits<node_allocator>::max_size(m_storage.allocator);
        const size_t load = sizing::load(max_mask());
        n = load < n ? load : n;
        return n < Options::max_elements ? n : Options::max_elements;
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() const noexcept
    {
        link_ptr* bucket = m_storage.data.buckets;
        while (!*bucket)
        {
            ++bucket;
        }
        return iterator(*bucket, bucket);
    }

    iterator end() const noexcept
    {
        // read from the table: a shared library can have its own hash_node_end
        link_ptr* bucket = m_storage.data.buckets + m_storage.data.mask + 1;
        return iterator(*bucket, bucket);
    }

    iterator mutable_iterator(const_iterator it) const noexcept
    {
        return iterator(it.node(), it.bucket());
    }

    //=========================================================================
    // memory
    //=========================================================================

    void clear() noexcept
    {
        data_type& d = m_storage.data;
        if (d.size != 0)
        {
            destroy_nodes();
            clear_buckets(d);
            d.size = 0;
        }
    }

    void clear_and_deallocate() noexcept
    {
        destroy_nodes();
        deallocate_buckets();
        m_storage.data = data_type{};
    }

    // makes room in the bucket array. The nodes are still allocated one by one.
    success reserve(size_t count) noexcept
    {
        if (count <= capacity())
        {
            return success{};
        }

        VX_RET_ERR_IF(count > max_size(), err::size_error);
        return grow_for(count);
    }

    success shrink_to_fit() noexcept
    {
        const data_type& d = m_storage.data;
        if (d.size == 0)
        {
            clear_and_deallocate();
            return success{};
        }

        const size_t mask = next_mask<sizing>(0, d.size, d.mask);
        return mask < d.mask ? rehash(mask) : success{};
    }

    //=========================================================================
    // find
    //=========================================================================

    template <typename Q>
    iterator find(const Q& key) const noexcept
    {
        const hash_t hash = m_storage.hash_of(key);
        const link_ptr p = find_node(key, hash);
        return p ? iterator(p, bucket_of(hash)) : end();
    }

    // the element, or nullptr
    template <typename Q>
    value_type* find_value(const Q& key) const noexcept
    {
        const link_ptr p = find_node(key, m_storage.hash_of(key));
        return p ? mem::addressof(static_cast<node*>(p)->value) : nullptr;
    }

    template <typename Q>
    iterator find_assume_present(const Q& key) const noexcept
    {
        const hash_t hash = m_storage.hash_of(key);
        return iterator(find_node<true>(key, hash), bucket_of(hash));
    }

    //=========================================================================
    // insert
    //=========================================================================

    // args are what Slot::construct takes. They may refer to elements of this table.
    template <hash_assume Assume = assume_nothing, typename Q, typename... Args>
    expected<insert_result, error> find_or_emplace(const Q& key, Args&&... args)
    {
        const hash_t hash = m_storage.hash_of(key);
        if constexpr (!(Assume & assume_unique))
        {
            if (const link_ptr p = find_node(key, hash))
            {
                return insert_result{ iterator(p, bucket_of(hash)), false };
            }
        }
        return emplace_new<Assume>(hash, vx::forward<Args>(args)...);
    }

private:

    template <hash_assume Assume, typename... Args>
    expected<insert_result, error> emplace_new(hash_t hash, Args&&... args)
    {
        data_type& d = m_storage.data;
        if constexpr (Options::max_elements != static_cast<size_t>(-1) && !(Assume & assume_capacity))
        {
            VX_RET_UNEXPECTED_ERR_IF(d.size >= Options::max_elements, err::size_error);
        }

        if constexpr (Assume & assume_capacity)
        {
            VX_ASSERT(d.size < sizing::load(d.mask));
        }
        else if VX_UNLIKELY (d.size >= sizing::load(d.mask))
        {
            const success ok = grow_for(d.size + 1);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        }

        node* n = create_node(hash, vx::forward<Args>(args)...);
        VX_RET_UNEXPECTED_ERR_IF(!n, err::out_of_memory);

        d.link(n, hash);
        return insert_result{ iterator(n, d.buckets + (hash & d.mask)), true };
    }

public:

    //=========================================================================
    // erase
    //=========================================================================

    void erase(const_iterator it) noexcept
    {
        VX_ASSERT(it != end());

        link_ptr* link = it.bucket();
        while (*link != it.node())
        {
            link = &(*link)->next;
        }

        *link = it.node()->next;
        destroy_node(it.node());
        --m_storage.data.size;
    }

    template <typename Q>
    bool erase_key(const Q& key) noexcept
    {
        const iterator it = find(key);
        if (it == end())
        {
            return false;
        }
        erase(it);
        return true;
    }
};

} // namespace detail
} // namespace vx
