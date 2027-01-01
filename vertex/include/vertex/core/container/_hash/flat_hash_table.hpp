#pragma once

// Open addressing hash table (Swiss table). One allocation:
//
//   [ slot 0 | ... | slot mask-1 | ctrl 0 | ... | ctrl mask-1 | sentinel | copies ]
//
// Each slot has a control byte with 7 bits of its hash, so a lookup compares a
// whole group of control bytes before it touches a key. The first width - 1 control
// bytes are repeated after the sentinel, so that a group can start at any slot.

#include <iterator> // forward_iterator_tag

#include "vertex/config/attributes.hpp"
#include "vertex/core/container/_hash/hash_common.hpp"
#include "vertex/core/container/_hash/hash_group.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/memory/allocator_traits.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_trivially_destructible.hpp"
#include "vertex/core/traits/remove_const.hpp"

namespace vx {

//=========================================================================
// options
//=========================================================================

// Options of flat_set and flat_map. To change some, derive and redeclare them:
//
//   struct small_tables : vx::flat_hash_options
//   {
//       static constexpr size_t min_slots = 15;
//   };
struct flat_hash_options
{
    // slots of the first allocation. Must be 2^k - 1.
    static constexpr size_t min_slots = 3;

    // the table grows by a factor of 2^growth_shift
    static constexpr size_t growth_shift = 1;

    // inserting more elements than this fails
    static constexpr size_t max_elements = static_cast<size_t>(-1);

    // Elements that `slots` slots hold before the table grows. At least one slot
    // must stay free. A lower load is faster to search but takes more memory.
    static constexpr size_t max_load(size_t slots) noexcept
    {
        return slots - (slots < 8 ? 1 : slots / 8);
    }

    // Erased elements can leave markers behind that take up load. When the load is
    // used up, a table with at most this many elements is rebuilt at the same size
    // to clear them. Otherwise it grows.
    static constexpr size_t max_rebuild_size(size_t load) noexcept
    {
        return load / 32 * 25 + load % 32 * 25 / 32;
    }
};

namespace detail {

template <typename Options>
struct flat_sizing
{
    static constexpr size_t min_mask = Options::min_slots;
    static constexpr size_t growth_shift = Options::growth_shift;

    static constexpr size_t load(size_t mask) noexcept
    {
        return mask ? Options::max_load(mask) : 0;
    }
};

//=========================================================================
// iterator
//=========================================================================

template <typename Value>
class flat_hash_iterator
{
public:

    using iterator_category = std::forward_iterator_tag;
    using value_type = typename traits::remove_const<Value>::type;
    using difference_type = ptrdiff_t;
    using pointer = Value*;
    using reference = Value&;

    flat_hash_iterator() noexcept = default;

    flat_hash_iterator(const ctrl_t* ctrl, Value* slot) noexcept
        : m_ctrl(ctrl), m_slot(slot)
    {}

    // iterator to const_iterator
    template <typename U, VX_REQUIRES(traits::is_same<const U, Value>::value && !traits::is_same<U, Value>::value)>
    flat_hash_iterator(const flat_hash_iterator<U>& other) noexcept
        : m_ctrl(other.ctrl()), m_slot(other.slot())
    {}

    const ctrl_t* ctrl() const noexcept
    {
        return m_ctrl;
    }

    Value* slot() const noexcept
    {
        return m_slot;
    }

    reference operator*() const noexcept
    {
        VX_ASSERT(ctrl_is_full(*m_ctrl));
        return *m_slot;
    }

    pointer operator->() const noexcept
    {
        VX_ASSERT(ctrl_is_full(*m_ctrl));
        return m_slot;
    }

    flat_hash_iterator& operator++() noexcept
    {
        VX_ASSERT(*m_ctrl != ctrl_sentinel);
        ++m_ctrl;
        ++m_slot;
        skip_free();
        return *this;
    }

    flat_hash_iterator operator++(int) noexcept
    {
        flat_hash_iterator tmp = *this;
        ++*this;
        return tmp;
    }

    // move to the next full slot, or to the sentinel
    void skip_free() noexcept
    {
        while (ctrl_is_free(*m_ctrl))
        {
            // no match: the group ends before the sentinel, so all of it can be skipped
            const auto stop = ctrl_group(m_ctrl).match_full_or_sentinel();
            const size_t n = stop ? stop.first() : ctrl_group::width;
            m_ctrl += n;
            m_slot += n;
        }
    }

    friend bool operator==(const flat_hash_iterator& a, const flat_hash_iterator& b) noexcept
    {
        return a.m_ctrl == b.m_ctrl;
    }

    friend bool operator!=(const flat_hash_iterator& a, const flat_hash_iterator& b) noexcept
    {
        return a.m_ctrl != b.m_ctrl;
    }

private:

    const ctrl_t* m_ctrl = nullptr;
    Value* m_slot = nullptr;
};

//=========================================================================
// data
//=========================================================================

template <typename T>
struct flat_hash_data
{
    ctrl_t* ctrl = const_cast<ctrl_t*>(ctrl_empty_table); // never written to while mask is 0
    T* slots = nullptr;
    size_t mask = 0; // number of slots
    size_t size = 0;
    size_t growth_left = 0; // load(mask) - size - deleted

    // first free slot for a hash. There must be one.
    size_t find_free(hash_t hash) const noexcept
    {
        size_t offset = (hash >> 7) & mask;
        for (size_t step = ctrl_group::width;; step += ctrl_group::width)
        {
            if (const auto free = ctrl_group(ctrl + offset).match_free())
            {
                return (offset + free.first()) & mask;
            }
            offset = (offset + step) & mask;
        }
    }

    void set_ctrl(size_t i, ctrl_t c) noexcept
    {
        VX_ASSERT(i < mask);
        ctrl[i] = c;
        ctrl[i < ctrl_group::width - 1 ? mask + 1 + i : i] = c;
    }

    // mark slot i as full. It must be free, and hold an element already.
    void occupy(size_t i, hash_t hash) noexcept
    {
        growth_left -= (ctrl[i] == ctrl_empty); // a deleted slot is already paid for
        set_ctrl(i, static_cast<ctrl_t>(hash & 0x7f));
        ++size;
    }

    void reset_ctrl(size_t load) noexcept
    {
        mem::set(ctrl, static_cast<uint8_t>(ctrl_empty), mask + ctrl_group::width);
        ctrl[mask] = ctrl_sentinel;
        size = 0;
        growth_left = load;
    }
};

//=========================================================================
// table
//=========================================================================

template <typename Slot, typename Hash, typename Eq, typename Allocator, typename Options>
class flat_hash_table
{
    using sizing = flat_sizing<Options>;

    static_assert(is_valid_sizing<sizing>(1),
        "invalid flat_hash_options: min_slots must be 2^k - 1, growth_shift in [1, 15], and for "
        "every size max_load must be at least 1, never shrink, and leave a slot free");

public:

    using slot = Slot;
    using value_type = typename Slot::value_type;
    using iterator = flat_hash_iterator<typename Slot::iterator_value>;
    using const_iterator = flat_hash_iterator<const value_type>;

    struct insert_result
    {
        iterator it;
        bool inserted;
    };

private:

    using data_type = flat_hash_data<value_type>;

    struct alignas(value_type) block
    {
        unsigned char bytes[alignof(value_type)];
    };

    using block_allocator = typename mem::allocator_traits<Allocator>::template rebind_alloc<block>;

    static constexpr size_t npos = static_cast<size_t>(-1);

    hash_storage<block_allocator, Hash, Eq, data_type> m_storage;

    //=========================================================================
    // allocation
    //=========================================================================

    static constexpr size_t block_count(size_t mask) noexcept
    {
        return (mask * sizeof(value_type) + mask + ctrl_group::width + sizeof(block) - 1) / sizeof(block);
    }

    size_t max_mask() const noexcept
    {
        const size_t blocks = mem::allocator_traits<block_allocator>::max_size(m_storage.allocator);
        constexpr size_t limit = static_cast<size_t>(PTRDIFF_MAX) / sizeof(block);
        const size_t bytes = (blocks < limit ? blocks : limit) * sizeof(block);
        constexpr size_t overhead = ctrl_group::width + sizeof(block);
        return bytes < overhead ? 0 : floor_mask((bytes - overhead) / (sizeof(value_type) + 1));
    }

    // allocates an empty table. `out` is only changed on success
    success allocate(size_t mask, data_type& out) noexcept
    {
        VX_RET_ERR_IF(mask == 0, err::size_error);
        block* p = m_storage.allocator.allocate(block_count(mask));
        VX_RET_ERR_IF(!p, err::out_of_memory);

        out.slots = reinterpret_cast<value_type*>(p);
        out.ctrl = reinterpret_cast<ctrl_t*>(out.slots + mask);
        out.mask = mask;
        out.reset_ctrl(sizing::load(mask));
        return success{};
    }

    void deallocate() noexcept
    {
        data_type& d = m_storage.data;
        if (d.mask != 0)
        {
            m_storage.allocator.deallocate(reinterpret_cast<block*>(d.slots), block_count(d.mask));
        }
    }

    void destroy_elements() noexcept
    {
        if constexpr (!traits::is_trivially_destructible<value_type>::value)
        {
            for (const_iterator it = begin(); it != end(); ++it)
            {
                mem::destroy_in_place(const_cast<value_type*>(it.slot()));
            }
        }
    }

    // moves every element into `to`, which then replaces the current data
    VX_NO_INLINE void move_to(data_type& to) noexcept
    {
        data_type& d = m_storage.data;
        for (size_t i = 0; i < d.mask; ++i)
        {
            if (ctrl_is_full(d.ctrl[i]))
            {
                // keys are unique, so the first free slot will do
                const hash_t hash = m_storage.hash_of(Slot::key(d.slots[i]));
                const size_t j = to.find_free(hash);
                relocate_slot<Slot>(to.slots + j, d.slots + i);
                to.occupy(j, hash);
            }
        }

        deallocate();
        d = to;
    }

    // moves to an allocation with `mask` slots
    success rehash(size_t mask) noexcept
    {
        data_type to;
        const success ok = allocate(mask, to);
        VX_RET_ERR_IF(!ok, ok);
        move_to(to);
        return success{};
    }

    // Makes room for `count` elements when they don't fit. Keeps the size if that frees
    // enough deleted slots.
    VX_NO_INLINE success grow_for(size_t count) noexcept
    {
        const data_type& d = m_storage.data;
        const size_t load = sizing::load(d.mask);
        const bool rebuild = count <= load && d.size <= Options::max_rebuild_size(load);
        return rehash(rebuild ? d.mask : next_mask<sizing>(d.mask, count, max_mask()));
    }

    // The slot for a key that is missing. Grows if there is no room, which moves every
    // element. Not inlined, to keep insert small.
    VX_NO_INLINE expected<size_t, error> find_insert_slot(hash_t hash) noexcept
    {
        data_type& d = m_storage.data;
        size_t i = d.find_free(hash);

        // For a table without an allocation, i is the sentinel: not deleted either
        if VX_UNLIKELY (d.growth_left == 0 && d.ctrl[i] != ctrl_deleted)
        {
            const success ok = grow_for(d.size + 1);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
            i = d.find_free(hash);
        }
        return i;
    }

    // Inlined, because the call would be a good part of the cost, and MSVC does not do it
    // by itself. Present: the key is in the table.
    template <bool Present = false, typename Q>
    VX_FORCE_INLINE size_t find_index(const Q& key, hash_t hash) const noexcept
    {
        const data_type& d = m_storage.data;
        size_t offset = (hash >> 7) & d.mask;
        for (size_t step = ctrl_group::width;; step += ctrl_group::width)
        {
            const ctrl_group g(d.ctrl + offset);
            for (auto m = g.match(static_cast<ctrl_t>(hash & 0x7f)); m; m.remove_first())
            {
                VX_ASSUME(d.slots != nullptr); // nothing matches in an empty table. GCC warns without it.
                const size_t i = (offset + m.first()) & d.mask;
                if VX_LIKELY (m_storage.eq(key, Slot::key(d.slots[i])))
                {
                    return i;
                }
            }

            // an insert would have stopped here
            if constexpr (!Present)
            {
                if VX_LIKELY (g.match_empty())
                {
                    return npos;
                }
            }

            offset = (offset + step) & d.mask;
        }
    }

    // one copy for everything that is slower than a lookup anyway
    template <typename Q>
    VX_NO_INLINE size_t find_index_shared(const Q& key, hash_t hash) const noexcept
    {
        return find_index(key, hash);
    }

    // for asserts: true if any of args is part of an element
    template <typename... Args>
    bool refers_to_slot(const Args&... args) const noexcept
    {
        const uintptr_t first = reinterpret_cast<uintptr_t>(m_storage.data.slots);
        const uintptr_t last = reinterpret_cast<uintptr_t>(m_storage.data.slots + m_storage.data.mask);
        const auto inside = [&](const void* p)
        {
            return reinterpret_cast<uintptr_t>(p) >= first && reinterpret_cast<uintptr_t>(p) < last;
        };
        return (inside(mem::addressof(args)) || ...);
    }

    iterator iterator_at(size_t i) const noexcept
    {
        return iterator(m_storage.data.ctrl + i, m_storage.data.slots + i);
    }

public:

    //=========================================================================
    // construction
    //=========================================================================

    flat_hash_table() = default;

    flat_hash_table(const Hash& h, const Eq& e, const Allocator& a)
        : m_storage(h, e, block_allocator(a))
    {}

    flat_hash_table(flat_hash_table&&) noexcept = default;

    ~flat_hash_table()
    {
        destroy_elements();
        deallocate();
    }

    // *this must be new. Keeps its own hasher, which has to agree with the other one.
    success clone_from(const flat_hash_table& other)
    {
        data_type& d = m_storage.data;
        const data_type& o = other.m_storage.data;
        if (o.size == 0)
        {
            return success{};
        }

        const success ok = allocate(o.mask, d);
        VX_RET_ERR_IF(!ok, ok);

        if constexpr (traits::is_trivially_copyable<value_type>::value)
        {
            mem::copy(static_cast<void*>(d.slots), o.slots, o.mask * sizeof(value_type));
        }
        else
        {
            for (const_iterator it = other.begin(); it != other.end(); ++it)
            {
                mem::construct_in_place(d.slots + (it.slot() - o.slots), *it);
            }
        }

        mem::copy(d.ctrl, o.ctrl, o.mask + ctrl_group::width);
        d.size = o.size;
        d.growth_left = o.growth_left;
        return success{};
    }

    void swap(flat_hash_table& other) noexcept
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
        const size_t load = sizing::load(max_mask());
        return load < Options::max_elements ? load : Options::max_elements;
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() const noexcept
    {
        iterator it = iterator_at(0);
        it.skip_free();
        return it;
    }

    iterator end() const noexcept
    {
        return iterator_at(m_storage.data.mask);
    }

    iterator mutable_iterator(const_iterator it) const noexcept
    {
        return iterator_at(static_cast<size_t>(it.ctrl() - m_storage.data.ctrl));
    }

    //=========================================================================
    // memory
    //=========================================================================

    void clear() noexcept
    {
        data_type& d = m_storage.data;
        if (d.mask != 0)
        {
            destroy_elements();
            d.reset_ctrl(sizing::load(d.mask));
        }
    }

    void clear_and_deallocate() noexcept
    {
        destroy_elements();
        deallocate();
        m_storage.data = data_type{};
    }

    success reserve(size_t count) noexcept
    {
        const data_type& d = m_storage.data;
        if (count <= d.size + d.growth_left)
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
        const size_t i = find_index(key, m_storage.hash_of(key));
        return i == npos ? end() : iterator_at(i);
    }

    // the element, or nullptr
    template <typename Q>
    value_type* find_value(const Q& key) const noexcept
    {
        const size_t i = find_index(key, m_storage.hash_of(key));
        return i == npos ? nullptr : m_storage.data.slots + i;
    }

    template <typename Q>
    iterator find_assume_present(const Q& key) const noexcept
    {
        return iterator_at(find_index<true>(key, m_storage.hash_of(key)));
    }

    //=========================================================================
    // insert
    //=========================================================================

    // args are what Slot::construct takes. Growing moves every element, so args must not
    // refer to one, unless the key is already there.
    template <hash_assume Assume = assume_nothing, typename Q, typename... Args>
    expected<insert_result, error> find_or_emplace(const Q& key, Args&&... args)
    {
        const hash_t hash = m_storage.hash_of(key);
        if constexpr (!(Assume & assume_unique))
        {
            const size_t i = find_index_shared(key, hash);
            if (i != npos)
            {
                return insert_result{ iterator_at(i), false };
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

        size_t i;
        if constexpr (Assume & assume_capacity)
        {
            i = d.find_free(hash);
            VX_ASSERT(d.growth_left != 0 || d.ctrl[i] == ctrl_deleted);
        }
        else
        {
            VX_ASSERT(!refers_to_slot(args...));
            const expected<size_t, error> free = find_insert_slot(hash);
            VX_RET_UNEXPECTED_ERR_IF(!free, free.error());
            i = free.value();
        }

        Slot::construct(d.slots + i, vx::forward<Args>(args)...);
        d.occupy(i, hash);
        return insert_result{ iterator_at(i), true };
    }

public:

    //=========================================================================
    // erase
    //=========================================================================

    void erase(const_iterator it) noexcept
    {
        erase_index(static_cast<size_t>(it.ctrl() - m_storage.data.ctrl));
    }

    template <typename Q>
    bool erase_key(const Q& key) noexcept
    {
        const size_t i = find_index_shared(key, m_storage.hash_of(key));
        if (i == npos)
        {
            return false;
        }
        erase_index(i);
        return true;
    }

private:

    // Not inlined: every way to erase shares it
    VX_NO_INLINE void erase_index(size_t i) noexcept
    {
        constexpr size_t width = ctrl_group::width;

        data_type& d = m_storage.data;
        VX_ASSERT(i < d.mask && ctrl_is_full(d.ctrl[i]));
        mem::destroy_in_place(d.slots + i);

        // The slot can become empty if no lookup ever had a reason to continue past it:
        // either one group covers the whole table, or every group that contains the
        // slot also contains an empty one.
        bool empty = d.mask < width;
        if (!empty)
        {
            const auto after = ctrl_group(d.ctrl + i).match_empty();
            const auto before = ctrl_group(d.ctrl + ((i - width) & d.mask)).match_empty();
            empty = after && before && after.first() + before.after_last() < width;
        }

        d.set_ctrl(i, empty ? ctrl_empty : ctrl_deleted);
        d.growth_left += empty;
        --d.size;
    }
};

} // namespace detail
} // namespace vx
