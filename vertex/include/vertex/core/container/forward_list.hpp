#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/error/verify.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/config/macro.hpp"
#include "vertex/core/algorithm/compare.hpp"
#include "vertex/core/container/_common/compressed_pair.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/memory/allocator_traits.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace detail {

//=========================================================================
// node
//=========================================================================

// links only: everything here is independent of T, so there is one copy in the binary
struct forward_list_node_base
{
    using link_ptr = forward_list_node_base*;

    link_ptr next;

    // free-standing reversal of the chain starting at first; returns the new first node
    static link_ptr reverse(link_ptr first) noexcept
    {
        link_ptr prev = nullptr;
        while (first)
        {
            const link_ptr next_node = first->next;
            first->next = prev;
            prev = first;
            first = next_node;
        }
        return prev;
    }

    // move the nodes in (before_first, last) to just after pos
    static void splice_after(link_ptr pos, link_ptr before_first, const link_ptr last) noexcept
    {
        const link_ptr first = before_first->next;
        if (first == last)
        {
            return;
        }

        link_ptr tail = first;
        while (tail->next != last)
        {
            tail = tail->next;
        }

        before_first->next = tail->next;
        tail->next = pos->next;
        pos->next = first;
    }
};

template <typename T>
struct forward_list_node : forward_list_node_base
{
    using value_type = T;

    T value;

    static forward_list_node* from_link(link_ptr p) noexcept
    {
        return static_cast<forward_list_node*>(p);
    }

    static T& val(link_ptr p) noexcept
    {
        return from_link(p)->value;
    }

    // destroys the value and frees the node; the links are the caller's business
    template <typename Allocator>
    static void free_node(Allocator& alloc, link_ptr p) noexcept
    {
        forward_list_node* n = from_link(p);
        mem::destroy_in_place(mem::addressof(n->value));
        alloc.deallocate(n, 1);
    }

    // merge the adjacent sorted ranges (before, mid] and (mid, last].
    // Returns the last node of the merged range.
    template <typename Pred>
    static link_ptr inplace_merge(link_ptr before, const link_ptr mid, const link_ptr last, Pred& pred)
    {
        while (before != mid)
        {
            const link_ptr other = mid->next; // first unmerged node of the second range
            if (pred(val(other), val(before->next)))
            {
                mid->next = other->next;
                other->next = before->next;
                before->next = other;

                if (other == last)
                {
                    return mid;
                }
            }
            before = before->next;
        }

        return last;
    }

    // stable merge sort of the `size` nodes after `before`.
    // Returns the last node of the sorted range.
    // not inlined: GCC otherwise unrolls the recursion into itself, which more than doubles the code size
    template <typename Pred>
    VX_NO_INLINE static link_ptr sort(link_ptr before, const size_t size, Pred& pred)
    {
        if (size < 2)
        {
            return size ? before->next : before;
        }

        const link_ptr mid = sort(before, size / 2, pred);
        const link_ptr last = sort(mid, size - size / 2, pred);
        return inplace_merge(before, mid, last, pred);
    }
};

//=========================================================================
// insert operation
//=========================================================================

// Builds a detached chain off to the side, then links it in with one operation.
// If anything fails (or the op is destroyed before attach) the chain is freed and
// the list is untouched.
template <typename Allocator>
class forward_list_insert_op
{
private:

    using node = typename Allocator::value_type; // forward_list_node<T>
    using link_ptr = forward_list_node_base*;

    Allocator& m_allocator;
    forward_list_node_base m_anchor; // m_anchor.next is the first built node
    link_ptr m_tail;                 // last built node, or &m_anchor while empty

    template <typename... Args>
    success push(Args&&... args)
    {
        node* ptr = m_allocator.allocate(1);
        VX_RET_ERR_IF(!ptr, err::out_of_memory);

        mem::construct_in_place(mem::addressof(ptr->value), vx::forward<Args>(args)...);
        ptr->next = nullptr;
        m_tail->next = ptr;
        m_tail = ptr;
        return success{};
    }

public:

    explicit forward_list_insert_op(Allocator& allocator) noexcept
        : m_allocator(allocator), m_anchor{ nullptr }, m_tail(&m_anchor)
    {}

    forward_list_insert_op(const forward_list_insert_op&) = delete;
    forward_list_insert_op& operator=(const forward_list_insert_op&) = delete;

    ~forward_list_insert_op()
    {
        link_ptr cur = m_anchor.next;
        while (cur)
        {
            const link_ptr next = cur->next;
            node::free_node(m_allocator, cur);
            cur = next;
        }
    }

    // append count elements constructed from args (copied for every node)
    template <typename... Args>
    success append_n(size_t count, const Args&... args)
    {
        for (; count > 0; --count)
        {
            const success ok = push(args...);
            VX_RET_ERR_IF(!ok, ok);
        }
        return success{};
    }

    // append the values in [first, last)
    template <typename IT1, typename IT2>
    success append_range(IT1 first, IT2 last)
    {
        for (; first != last; ++first)
        {
            const success ok = push(*first);
            VX_RET_ERR_IF(!ok, ok);
        }
        return success{};
    }

    // link the built chain after pos. Returns the last inserted node, or pos if
    // nothing was built.
    link_ptr attach_after(link_ptr pos) noexcept
    {
        if (!m_anchor.next)
        {
            return pos;
        }

        const link_ptr last = m_tail;
        last->next = pos->next;
        pos->next = m_anchor.next;
        m_anchor.next = nullptr;
        m_tail = &m_anchor;
        return last;
    }
};

//=========================================================================
// iterator
//=========================================================================

// Value is T for iterator and const T for const_iterator
template <typename T, typename Value>
class forward_list_iterator
{
    using link_ptr = forward_list_node_base*;

public:

    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = ptrdiff_t;
    using pointer = Value*;
    using reference = Value&;

    forward_list_iterator() noexcept
        : m_ptr(nullptr)
    {}

    explicit forward_list_iterator(link_ptr ptr) noexcept
        : m_ptr(ptr)
    {}

    // iterator to const_iterator
    template <typename U, VX_REQUIRES(traits::is_same<const U, Value>::value)>
    forward_list_iterator(const forward_list_iterator<T, U>& other) noexcept
        : m_ptr(other.link())
    {}

    link_ptr link() const noexcept
    {
        return m_ptr;
    }

    reference operator*() const noexcept
    {
        return forward_list_node<T>::val(m_ptr);
    }

    pointer operator->() const noexcept
    {
        return mem::addressof(operator*());
    }

    forward_list_iterator& operator++() noexcept
    {
        m_ptr = m_ptr->next;
        return *this;
    }

    forward_list_iterator operator++(int) noexcept
    {
        forward_list_iterator tmp = *this;
        m_ptr = m_ptr->next;
        return tmp;
    }

    friend bool operator==(const forward_list_iterator& lhs, const forward_list_iterator& rhs) noexcept
    {
        return lhs.m_ptr == rhs.m_ptr;
    }

    friend bool operator!=(const forward_list_iterator& lhs, const forward_list_iterator& rhs) noexcept
    {
        return lhs.m_ptr != rhs.m_ptr;
    }

private:

    link_ptr m_ptr;
};

} // namespace detail

//=========================================================================
// forward list
//=========================================================================

// Singly linked list. The size is not stored; use count() to get the number of elements.
template <typename T, typename Allocator>
class basic_forward_list
{
    static_assert(
        (traits::is_same<T, typename Allocator::value_type>::value),
        "Allocator value type must match T");

public:

    //=========================================================================
    // member types
    //=========================================================================

    using allocator_type = Allocator;
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    using iterator = detail::forward_list_iterator<T, T>;
    using const_iterator = detail::forward_list_iterator<T, const T>;

private:

    using node = detail::forward_list_node<T>;
    using node_base = detail::forward_list_node_base;
    using link_ptr = node_base*;

    using alloc_traits = mem::allocator_traits<allocator_type>;
    using node_allocator = typename alloc_traits::template rebind_alloc<node>;
    using insert_op = detail::forward_list_insert_op<node_allocator>;

    // node allocator + the "before begin" node, which holds the head pointer
    detail::compressed_pair<node_allocator, node_base> m_storage;

    node_allocator& m_allocator() noexcept
    {
        return m_storage.first();
    }
    const node_allocator& m_allocator() const noexcept
    {
        return m_storage.first();
    }

    link_ptr before_head() const noexcept
    {
        return const_cast<link_ptr>(&m_storage.second);
    }

    link_ptr head() const noexcept
    {
        return m_storage.second.next;
    }

    // true if nodes can move between *this and other without crossing allocators
    bool allocators_compatible(const basic_forward_list& other) const noexcept
    {
        return alloc_traits::is_always_equal::value || m_allocator() == other.m_allocator();
    }

    void take(basic_forward_list& other) noexcept
    {
        m_storage.second.next = vx::exchange(other.m_storage.second.next, nullptr);
    }

    //=========================================================================
    // helpers
    //=========================================================================

    template <typename... Args>
    success insert_n(link_ptr pos, size_type count, const Args&... args)
    {
        insert_op op(m_allocator());
        const success ok = op.append_n(count, args...);
        VX_RET_ERR_IF(!ok, ok);
        op.attach_after(pos);
        return success{};
    }

    template <typename IT1, typename IT2>
    success insert_range(link_ptr pos, IT1 first, IT2 last)
    {
        insert_op op(m_allocator());
        const success ok = op.append_range(vx::move(first), last);
        VX_RET_ERR_IF(!ok, ok);
        op.attach_after(pos);
        return success{};
    }

    // erase every node after pos, up to but not including last
    void erase_range_after(link_ptr pos, const link_ptr last) noexcept
    {
        link_ptr cur = pos->next;
        pos->next = last;

        while (cur != last)
        {
            const link_ptr next = cur->next;
            node::free_node(m_allocator(), cur);
            cur = next;
        }
    }

    // Allocate a node, construct its value from args, then link it after pos. The
    // value is constructed before anything is linked, so an argument that refers to
    // an element of the list is safe. Returns nullptr if allocation fails.
    template <typename... Args>
    link_ptr emplace_node_after(link_ptr pos, Args&&... args)
    {
        node* n = m_allocator().allocate(1);
        if (!n)
        {
            return nullptr;
        }

        mem::construct_in_place(mem::addressof(n->value), vx::forward<Args>(args)...);
        n->next = pos->next;
        pos->next = n;
        return n;
    }

public:

    //=========================================================================
    // constructors
    //=========================================================================

    basic_forward_list() noexcept
        : m_storage(detail::zero_then_variadic_args_tag{})
    {}

    explicit basic_forward_list(const allocator_type& alloc) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {}

    explicit basic_forward_list(size_type count, const allocator_type& alloc = allocator_type())
        : basic_forward_list(alloc)
    {
        VX_VERIFY(insert_n(before_head(), count));
    }

    basic_forward_list(size_type count, const T& value, const allocator_type& alloc = allocator_type())
        : basic_forward_list(alloc)
    {
        VX_VERIFY(insert_n(before_head(), count, value));
    }

    basic_forward_list(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
        : basic_forward_list(alloc)
    {
        VX_VERIFY(insert_range(before_head(), init.begin(), init.end()));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    basic_forward_list(IT first, IT last, const allocator_type& alloc = allocator_type())
        : basic_forward_list(alloc)
    {
        VX_VERIFY(insert_range(before_head(), first, last));
    }

    basic_forward_list(const basic_forward_list& other)
        : basic_forward_list(other, allocator_type(other.m_allocator()))
    {}

    basic_forward_list(const basic_forward_list& other, const allocator_type& alloc)
        : basic_forward_list(alloc)
    {
        VX_VERIFY(insert_range(before_head(), other.begin(), other.end()));
    }

    basic_forward_list(basic_forward_list&& other) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, vx::move(other.m_allocator()))
    {
        take(other);
    }

    basic_forward_list(basic_forward_list&& other, const allocator_type& alloc) noexcept
        : basic_forward_list(alloc)
    {
        VX_ASSERT(allocators_compatible(other));
        take(other);
    }

    //=========================================================================
    // fallible construction
    //=========================================================================

    static expected<basic_forward_list, error> create(const allocator_type& alloc = allocator_type())
    {
        return basic_forward_list(alloc);
    }

    static expected<basic_forward_list, error> create(size_type count, const allocator_type& alloc = allocator_type())
    {
        basic_forward_list list(alloc);
        const success ok = list.insert_n(list.before_head(), count);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return list;
    }

    static expected<basic_forward_list, error> create(size_type count, const T& value, const allocator_type& alloc = allocator_type())
    {
        basic_forward_list list(alloc);
        const success ok = list.insert_n(list.before_head(), count, value);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return list;
    }

    static expected<basic_forward_list, error> create(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
    {
        return create(init.begin(), init.end(), alloc);
    }

    static expected<basic_forward_list, error> create(const basic_forward_list& other, const allocator_type& alloc = allocator_type())
    {
        return create(other.begin(), other.end(), alloc);
    }

    static expected<basic_forward_list, error> create(basic_forward_list&& other) noexcept
    {
        return basic_forward_list(vx::move(other));
    }

    static expected<basic_forward_list, error> create(basic_forward_list&& other, const allocator_type& alloc) noexcept
    {
        return basic_forward_list(vx::move(other), alloc);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static expected<basic_forward_list, error> create(IT first, IT last, const allocator_type& alloc = allocator_type())
    {
        basic_forward_list list(alloc);
        const success ok = list.insert_range(list.before_head(), first, last);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return list;
    }

    //=========================================================================
    // destructor
    //=========================================================================

    ~basic_forward_list()
    {
        clear();
    }

    //=========================================================================
    // allocator
    //=========================================================================

    allocator_type get_allocator() const noexcept
    {
        return static_cast<allocator_type>(m_allocator());
    }

    //=========================================================================
    // assignment
    //=========================================================================

private:

    // overwrite existing nodes first, then append the rest or erase the leftovers
    template <typename IT1, typename IT2>
    success assign_range_impl(IT1 first, IT2 last)
    {
        link_ptr prev = before_head();

        for (; first != last && prev->next; ++first, prev = prev->next)
        {
            node::val(prev->next) = *first;
        }

        if (first != last)
        {
            return insert_range(prev, vx::move(first), last);
        }

        erase_range_after(prev, nullptr);
        return success{};
    }

public:

    basic_forward_list& operator=(const basic_forward_list& other)
    {
        VX_VERIFY(assign(other));
        return *this;
    }

    basic_forward_list& operator=(basic_forward_list&& other) noexcept
    {
        if (this == &other)
        {
            return *this;
        }

        clear();
        m_allocator() = vx::move(other.m_allocator());
        take(other);
        return *this;
    }

    basic_forward_list& operator=(std::initializer_list<T> init)
    {
        VX_VERIFY(assign(init));
        return *this;
    }

    //=========================================================================
    // assign
    //=========================================================================

    success assign(const basic_forward_list& other)
    {
        if (this == &other)
        {
            return success{};
        }

        return assign_range_impl(other.begin(), other.end());
    }

    success assign(basic_forward_list&& other) noexcept
    {
        operator=(vx::move(other));
        return success{};
    }

    success assign(std::initializer_list<T> init)
    {
        return assign_range_impl(init.begin(), init.end());
    }

    success assign(size_type count, const T& value)
    {
        // build first, so a failure leaves *this unchanged and value may be an element
        insert_op op(m_allocator());
        const success ok = op.append_n(count, value);
        VX_RET_ERR_IF(!ok, ok);

        clear();
        op.attach_after(before_head());
        return success{};
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign(IT first, IT last)
    {
        return assign_range_impl(first, last);
    }

    //=========================================================================
    // element access
    //=========================================================================

    reference front() noexcept
    {
        VX_ASSERT(!empty());
        return node::val(head());
    }

    const_reference front() const noexcept
    {
        VX_ASSERT(!empty());
        return node::val(head());
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator before_begin() noexcept
    {
        return iterator(before_head());
    }

    const_iterator before_begin() const noexcept
    {
        return const_iterator(before_head());
    }

    const_iterator cbefore_begin() const noexcept
    {
        return before_begin();
    }

    iterator begin() noexcept
    {
        return iterator(head());
    }

    const_iterator begin() const noexcept
    {
        return const_iterator(head());
    }

    iterator end() noexcept
    {
        return iterator(nullptr);
    }

    const_iterator end() const noexcept
    {
        return const_iterator(nullptr);
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    //=========================================================================
    // capacity
    //=========================================================================

    bool empty() const noexcept
    {
        return head() == nullptr;
    }

    // O(n): the list does not store its size. Use empty() to test for emptiness.
    size_type count() const noexcept
    {
        size_type n = 0;
        for (link_ptr p = head(); p; p = p->next)
        {
            ++n;
        }
        return n;
    }

    size_type max_size() const noexcept
    {
        return static_cast<size_type>(mem::allocator_traits<node_allocator>::max_size(m_allocator()));
    }

    //=========================================================================
    // clear
    //=========================================================================

    void clear() noexcept
    {
        erase_range_after(before_head(), nullptr);
    }

    //=========================================================================
    // emplace / insert after (failure is fatal) and *_checked (failure is returned)
    //=========================================================================

    template <typename... Args>
    iterator emplace_after(const_iterator pos, Args&&... args)
    {
        const link_ptr n = emplace_node_after(pos.link(), vx::forward<Args>(args)...);
        VX_VERIFY(n);
        return iterator(n);
    }

    template <typename... Args>
    expected<iterator, error> emplace_after_checked(const_iterator pos, Args&&... args)
    {
        const link_ptr n = emplace_node_after(pos.link(), vx::forward<Args>(args)...);
        VX_RET_UNEXPECTED_ERR_IF(!n, err::out_of_memory);
        return iterator(n);
    }

    iterator insert_after(const_iterator pos, const T& value)
    {
        return emplace_after(pos, value);
    }

    iterator insert_after(const_iterator pos, T&& value)
    {
        return emplace_after(pos, vx::move(value));
    }

    // returns an iterator to the last inserted element, or pos if nothing was inserted
    iterator insert_after(const_iterator pos, size_type count, const T& value)
    {
        insert_op op(m_allocator());
        VX_VERIFY(op.append_n(count, value));
        return iterator(op.attach_after(pos.link()));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    iterator insert_after(const_iterator pos, IT first, IT last)
    {
        insert_op op(m_allocator());
        VX_VERIFY(op.append_range(vx::move(first), last));
        return iterator(op.attach_after(pos.link()));
    }

    iterator insert_after(const_iterator pos, std::initializer_list<T> init)
    {
        return insert_after(pos, init.begin(), init.end());
    }

    expected<iterator, error> insert_after_checked(const_iterator pos, const T& value)
    {
        return emplace_after_checked(pos, value);
    }

    expected<iterator, error> insert_after_checked(const_iterator pos, T&& value)
    {
        return emplace_after_checked(pos, vx::move(value));
    }

    expected<iterator, error> insert_after_checked(const_iterator pos, size_type count, const T& value)
    {
        insert_op op(m_allocator());
        const success ok = op.append_n(count, value);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return iterator(op.attach_after(pos.link()));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    expected<iterator, error> insert_after_checked(const_iterator pos, IT first, IT last)
    {
        insert_op op(m_allocator());
        const success ok = op.append_range(vx::move(first), last);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return iterator(op.attach_after(pos.link()));
    }

    expected<iterator, error> insert_after_checked(const_iterator pos, std::initializer_list<T> init)
    {
        return insert_after_checked(pos, init.begin(), init.end());
    }

    //=========================================================================
    // emplace / push front
    //=========================================================================

    template <typename... Args>
    expected<iterator, error> emplace_front(Args&&... args)
    {
        return emplace_after_checked(before_begin(), vx::forward<Args>(args)...);
    }

    expected<iterator, error> push_front(const T& value)
    {
        return emplace_after_checked(before_begin(), value);
    }

    expected<iterator, error> push_front(T&& value)
    {
        return emplace_after_checked(before_begin(), vx::move(value));
    }

    //=========================================================================
    // erase after / pop
    //=========================================================================

    // returns an iterator to the element after the erased one
    iterator erase_after(const_iterator pos) noexcept
    {
        const link_ptr prev = pos.link();
        const link_ptr target = prev->next;
        VX_ASSERT(target != nullptr);

        prev->next = target->next;
        node::free_node(m_allocator(), target);
        return iterator(prev->next);
    }

    // erases the elements in (first, last)
    iterator erase_after(const_iterator first, const_iterator last) noexcept
    {
        if (first != last)
        {
            erase_range_after(first.link(), last.link());
        }
        return iterator(last.link());
    }

    void pop_front() noexcept
    {
        VX_ASSERT(!empty());
        erase_after(before_begin());
    }

    //=========================================================================
    // resize
    //=========================================================================

private:

    template <typename... Args>
    success resize_impl(size_type new_size, const Args&... args)
    {
        link_ptr prev = before_head();

        for (; prev->next && new_size > 0; prev = prev->next)
        {
            --new_size;
        }

        if (!prev->next)
        {
            // too short, or exact when new_size is now 0
            return insert_n(prev, new_size, args...);
        }

        // too long
        erase_range_after(prev, nullptr);
        return success{};
    }

public:

    success resize(const size_type count)
    {
        return resize_impl(count);
    }

    success resize(const size_type count, const T& value)
    {
        return resize_impl(count, value);
    }

    //=========================================================================
    // swap
    //=========================================================================

    void swap(basic_forward_list& other) noexcept
    {
        vx::swap(m_allocator(), other.m_allocator());
        vx::swap(m_storage.second.next, other.m_storage.second.next);
    }

    //=========================================================================
    // merge
    //=========================================================================

private:

    // merge in the elements of other; both lists must be ordered by pred
    template <typename Pred>
    void merge_impl(basic_forward_list& other, Pred& pred)
    {
        VX_ASSERT(allocators_compatible(other));

        if (this == &other)
        {
            return;
        }

        link_ptr prev = before_head();
        link_ptr src = vx::exchange(other.m_storage.second.next, nullptr);

        while (prev->next && src)
        {
            if (pred(node::val(src), node::val(prev->next)))
            {
                const link_ptr next = src->next;
                src->next = prev->next;
                prev->next = src;
                src = next;
            }
            prev = prev->next;
        }

        if (src)
        {
            prev->next = src;
        }
    }

public:

    void merge(basic_forward_list& other)
    {
        vx::less<> pred;
        merge_impl(other, pred);
    }

    void merge(basic_forward_list&& other)
    {
        merge(other);
    }

    template <typename Pred>
    void merge(basic_forward_list& other, Pred pred)
    {
        merge_impl(other, pred);
    }

    template <typename Pred>
    void merge(basic_forward_list&& other, Pred pred)
    {
        merge_impl(other, pred);
    }

    //=========================================================================
    // splice after
    //=========================================================================

    // move all of other after pos. O(other) to find its last element.
    void splice_after(const_iterator pos, basic_forward_list& other) noexcept
    {
        VX_ASSERT(allocators_compatible(other));
        VX_ASSERT(this != &other);
        node_base::splice_after(pos.link(), other.before_head(), nullptr);
    }

    void splice_after(const_iterator pos, basic_forward_list&& other) noexcept
    {
        splice_after(pos, other);
    }

    // move the element after it (of other) to after pos
    void splice_after(const_iterator pos, basic_forward_list& other, const_iterator it) noexcept
    {
        VX_ASSERT(allocators_compatible(other));
        VX_UNUSED(other); // only checked by the assert

        const link_ptr prev = it.link();
        const link_ptr target = prev->next;
        VX_ASSERT(target != nullptr);

        // otherwise it is already in place
        if (pos.link() != prev && pos.link() != target)
        {
            prev->next = target->next;
            target->next = pos.link()->next;
            pos.link()->next = target;
        }
    }

    void splice_after(const_iterator pos, basic_forward_list&& other, const_iterator it) noexcept
    {
        splice_after(pos, other, it);
    }

    // move the elements in (first, last) of other to after pos. If other is *this,
    // pos must not be in the range.
    void splice_after(const_iterator pos, basic_forward_list& other, const_iterator first, const_iterator last) noexcept
    {
        VX_ASSERT(allocators_compatible(other));
        VX_UNUSED(other); // only checked by the assert

        if (first != last && pos != first)
        {
            node_base::splice_after(pos.link(), first.link(), last.link());
        }
    }

    void splice_after(const_iterator pos, basic_forward_list&& other, const_iterator first, const_iterator last) noexcept
    {
        splice_after(pos, other, first, last);
    }

    //=========================================================================
    // remove / unique
    //=========================================================================

private:

    // Removed nodes are unlinked right away but freed only when this is destroyed,
    // so the predicate (or the value passed to remove) may refer to them until then.
    struct remove_op
    {
        explicit remove_op(basic_forward_list& list) noexcept
            : m_list(list), m_pending(nullptr)
        {}

        remove_op(const remove_op&) = delete;
        remove_op& operator=(const remove_op&) = delete;

        // unlink the node after prev and park it
        void transfer_after(link_ptr prev) noexcept
        {
            const link_ptr n = prev->next;
            prev->next = n->next;
            n->next = m_pending;
            m_pending = n;
        }

        ~remove_op()
        {
            while (m_pending)
            {
                const link_ptr next = m_pending->next;
                node::free_node(m_list.m_allocator(), m_pending);
                m_pending = next;
            }
        }

        basic_forward_list& m_list;
        link_ptr m_pending;
    };

public:

    // erase each element satisfying pred; returns the number removed
    template <typename Pred>
    size_type remove_if(Pred pred)
    {
        remove_op op(*this);
        size_type removed = 0;

        for (link_ptr prev = before_head(); prev->next;)
        {
            if (pred(node::val(prev->next)))
            {
                op.transfer_after(prev);
                ++removed;
            }
            else
            {
                prev = prev->next;
            }
        }

        return removed;
    }

    // erase each element equal to value
    size_type remove(const T& value)
    {
        return remove_if([&](const T& other) -> bool
            { return other == value; });
    }

    // erase each element equal to the one before it
    size_type unique()
    {
        return unique(vx::equal_to<>{});
    }

    // erase each element satisfying pred with the one before it
    template <typename Pred>
    size_type unique(Pred pred)
    {
        if (empty())
        {
            return 0;
        }

        remove_op op(*this);
        size_type removed = 0;

        for (link_ptr first = head(); first->next;)
        {
            if (pred(node::val(first), node::val(first->next)))
            {
                op.transfer_after(first);
                ++removed;
            }
            else
            {
                first = first->next;
            }
        }

        return removed;
    }

    //=========================================================================
    // sort / reverse
    //=========================================================================

    // stable sort. Walks the list once to count it before sorting.
    void sort()
    {
        sort(vx::less<>{});
    }

    template <typename Pred>
    void sort(Pred pred)
    {
        node::sort(before_head(), count(), pred);
    }

    void reverse() noexcept
    {
        m_storage.second.next = node_base::reverse(head());
    }
};

//=========================================================================
// non-member functions
//=========================================================================

template <typename T, typename Allocator>
void swap(basic_forward_list<T, Allocator>& a, basic_forward_list<T, Allocator>& b) noexcept
{
    a.swap(b);
}

template <typename T, typename Allocator>
bool operator==(const basic_forward_list<T, Allocator>& lhs, const basic_forward_list<T, Allocator>& rhs)
{
    return range::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, typename Allocator>
bool operator!=(const basic_forward_list<T, Allocator>& lhs, const basic_forward_list<T, Allocator>& rhs)
{
    return !(lhs == rhs);
}

template <typename T, typename Allocator>
bool operator<(const basic_forward_list<T, Allocator>& lhs, const basic_forward_list<T, Allocator>& rhs)
{
    return range::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, typename Allocator>
bool operator>(const basic_forward_list<T, Allocator>& lhs, const basic_forward_list<T, Allocator>& rhs)
{
    return rhs < lhs;
}

template <typename T, typename Allocator>
bool operator<=(const basic_forward_list<T, Allocator>& lhs, const basic_forward_list<T, Allocator>& rhs)
{
    return !(rhs < lhs);
}

template <typename T, typename Allocator>
bool operator>=(const basic_forward_list<T, Allocator>& lhs, const basic_forward_list<T, Allocator>& rhs)
{
    return !(lhs < rhs);
}

//=========================================================================

template <typename T>
using forward_list = basic_forward_list<T, mem::default_allocator<T>>;

} // namespace vx
