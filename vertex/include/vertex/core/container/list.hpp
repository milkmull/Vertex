#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/macro.hpp"
#include "vertex/core/algorithm/compare.hpp"
#include "vertex/core/container/_common/compressed_pair.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/allocator_traits.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace detail {

//=========================================================================
// node
//=========================================================================

// links only: everything here is independent of T, so there is one copy in the binary
struct list_node_base
{
    using link_ptr = list_node_base*;

    link_ptr next;
    link_ptr prev;

    // link one detached node before pos
    static void link_before(link_ptr pos, link_ptr n) noexcept
    {
        n->prev = pos->prev;
        n->next = pos;
        pos->prev->next = n;
        pos->prev = n;
    }

    // link the detached chain [first, last] (inclusive, already internally linked) before pos
    static void link_chain(link_ptr pos, link_ptr first, link_ptr last) noexcept
    {
        link_ptr before = pos->prev;
        before->next = first;
        first->prev = before;
        last->next = pos;
        pos->prev = last;
    }

    // remove n from its list (n's own links are left untouched)
    static void unlink(link_ptr n) noexcept
    {
        n->prev->next = n->next;
        n->next->prev = n->prev;
    }

    // move [first, last) to just before `before`. `before` may be in another list and
    // the other list's sentinel is a valid `last`.
    static void splice(link_ptr before, link_ptr first, link_ptr last) noexcept
    {
        VX_ASSERT(before != first && before != last && first != last);

        const link_ptr first_prev = first->prev;
        first_prev->next = last;
        const link_ptr last_prev = last->prev;
        last_prev->next = before;
        const link_ptr before_prev = before->prev;
        before_prev->next = first;

        before->prev = last_prev;
        last->prev = first_prev;
        first->prev = before_prev;
    }

    // reverse the whole circle, sentinel included, by swapping every node's links
    static void reverse(link_ptr head) noexcept
    {
        link_ptr n = head;
        do
        {
            const link_ptr next = n->next;
            n->next = n->prev;
            n->prev = next;
            n = next;

        } while (n != head);
    }
};

template <typename T>
struct list_node : list_node_base
{
    using value_type = T;

    T value;

    static list_node* from_link(link_ptr p) noexcept
    {
        return static_cast<list_node*>(p);
    }

    static T& val(link_ptr p) noexcept
    {
        return from_link(p)->value;
    }

    // destroys the value and frees the node; the links are the caller's business
    template <typename Allocator>
    static void free_node(Allocator& alloc, link_ptr p) noexcept
    {
        list_node* n = from_link(p);
        mem::destroy_in_place(mem::addressof(n->value));
        alloc.deallocate(n, 1);
    }

    // merge the adjacent sorted ranges [first, mid) and [mid, last).
    // Returns the new first node of the merged range.
    template <typename Pred>
    static link_ptr inplace_merge(link_ptr first, link_ptr mid, const link_ptr last, Pred& pred)
    {
        VX_ASSERT(first != mid && mid != last);

        link_ptr new_first;
        if (pred(val(mid), val(first)))
        {
            new_first = mid;
        }
        else
        {
            new_first = first;
            do
            {
                first = first->next;
                if (first == mid)
                {
                    return new_first;
                }

            } while (!pred(val(mid), val(first)));
        }

        for (;;)
        {
            const link_ptr run_start = mid;
            do
            {
                mid = mid->next;

            } while (mid != last && pred(val(mid), val(first)));

            splice(first, run_start, mid);
            if (mid == last)
            {
                return new_first;
            }

            do
            {
                first = first->next;
                if (first == mid)
                {
                    return new_first;
                }

            } while (!pred(val(mid), val(first)));
        }
    }

    // stable merge sort of the `size` nodes starting at `first`.
    // Returns the node after the range. `first` is updated to the new first node.
    // not inlined: GCC otherwise unrolls the recursion into itself, which more than doubles the code size
    template <typename Pred>
    VX_NO_INLINE static link_ptr sort(link_ptr& first, const size_t size, Pred& pred)
    {
        if (size < 2)
        {
            return size ? first->next : first;
        }

        link_ptr mid = sort(first, size / 2, pred);
        // mid is updated to the second half's new first node
        const link_ptr last = sort(mid, size - size / 2, pred);
        first = inplace_merge(first, mid, last, pred);
        return last;
    }
};

//=========================================================================
// list data: the embedded sentinel
//=========================================================================

struct list_data
{
    list_node_base head;

    list_data() noexcept
    {
        reset();
    }

    // non-copyable: the sentinel points at itself
    list_data(const list_data&) = delete;
    list_data& operator=(const list_data&) = delete;

    list_node_base* sentinel() const noexcept
    {
        return const_cast<list_node_base*>(&head);
    }

    bool empty() const noexcept
    {
        return head.next == &head;
    }

    // make the list empty without freeing anything
    void reset() noexcept
    {
        head.next = head.prev = &head;
    }

    // take o's nodes. *this must already be empty (cleared or freshly constructed)
    void take(list_data& o) noexcept
    {
        if (o.empty())
        {
            reset();
            return;
        }

        head.next = o.head.next;
        head.prev = o.head.prev;

        head.next->prev = &head;
        head.prev->next = &head;

        o.reset();
    }

    void swap(list_data& o) noexcept
    {
        list_data tmp;
        tmp.take(*this);
        take(o);
        o.take(tmp);
    }
};

//=========================================================================
// insert operation
//=========================================================================

// Builds a detached chain off to the side, then links it in with one operation.
// If anything fails (or the op is destroyed before attach) the chain is freed and
// the list is untouched.
template <typename Allocator>
class list_insert_op
{
private:

    using node = typename Allocator::value_type; // list_node<T>
    using link_ptr = list_node_base*;

    Allocator& m_allocator;
    list_node_base m_anchor; // m_anchor.next is the first built node; the anchor never joins a list
    link_ptr m_tail;         // last built node, or &m_anchor while empty

    template <typename... Args>
    success push(Args&&... args)
    {
        node* ptr = m_allocator.allocate(1);
        VX_RET_ERR_IF(!ptr, err::out_of_memory);

        mem::construct_in_place(mem::addressof(ptr->value), vx::forward<Args>(args)...);
        ptr->next = nullptr;
        ptr->prev = m_tail; // for the first node this is the anchor; link_chain overwrites it
        m_tail->next = ptr;
        m_tail = ptr;
        return success{};
    }

public:

    explicit list_insert_op(Allocator& allocator) noexcept
        : m_allocator(allocator), m_anchor{ nullptr, nullptr }, m_tail(&m_anchor)
    {}

    list_insert_op(const list_insert_op&) = delete;
    list_insert_op& operator=(const list_insert_op&) = delete;

    ~list_insert_op()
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

    // link the built chain before pos. Returns the first inserted node, or pos if
    // nothing was built.
    link_ptr attach(link_ptr pos) noexcept
    {
        const link_ptr first = m_anchor.next;
        if (!first)
        {
            return pos;
        }

        list_node_base::link_chain(pos, first, m_tail);
        m_anchor.next = nullptr;
        m_tail = &m_anchor;
        return first;
    }
};

//=========================================================================
// iterator
//=========================================================================

// Value is T for iterator and const T for const_iterator
template <typename T, typename Value>
class list_iterator
{
    using link_ptr = list_node_base*;

public:

    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = T;
    using difference_type = ptrdiff_t;
    using pointer = Value*;
    using reference = Value&;

    list_iterator() noexcept
        : m_ptr(nullptr)
    {}

    explicit list_iterator(link_ptr ptr) noexcept
        : m_ptr(ptr)
    {}

    // iterator to const_iterator
    template <typename U, VX_REQUIRES(traits::is_same<const U, Value>::value)>
    list_iterator(const list_iterator<T, U>& other) noexcept
        : m_ptr(other.link())
    {}

    link_ptr link() const noexcept
    {
        return m_ptr;
    }

    reference operator*() const noexcept
    {
        return list_node<T>::val(m_ptr);
    }

    pointer operator->() const noexcept
    {
        return mem::addressof(operator*());
    }

    list_iterator& operator++() noexcept
    {
        m_ptr = m_ptr->next;
        return *this;
    }

    list_iterator operator++(int) noexcept
    {
        list_iterator tmp = *this;
        m_ptr = m_ptr->next;
        return tmp;
    }

    list_iterator& operator--() noexcept
    {
        m_ptr = m_ptr->prev;
        return *this;
    }

    list_iterator operator--(int) noexcept
    {
        list_iterator tmp = *this;
        m_ptr = m_ptr->prev;
        return tmp;
    }

    friend bool operator==(const list_iterator& lhs, const list_iterator& rhs) noexcept
    {
        return lhs.m_ptr == rhs.m_ptr;
    }

    friend bool operator!=(const list_iterator& lhs, const list_iterator& rhs) noexcept
    {
        return lhs.m_ptr != rhs.m_ptr;
    }

private:

    link_ptr m_ptr;
};

} // namespace detail

//=========================================================================
// list
//=========================================================================

// Doubly linked list. The size is not stored, which keeps the list small and
// makes every splice O(1). Use count() to get the number of elements.
template <typename T, typename Allocator>
class basic_list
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

    using iterator = detail::list_iterator<T, T>;
    using const_iterator = detail::list_iterator<T, const T>;
    using reverse_iterator = vx::reverse_iterator<iterator>;
    using const_reverse_iterator = vx::reverse_iterator<const_iterator>;

private:

    using node = detail::list_node<T>;
    using node_base = detail::list_node_base;
    using link_ptr = node_base*;

    using alloc_traits = mem::allocator_traits<allocator_type>;
    using node_allocator = typename alloc_traits::template rebind_alloc<node>;
    using insert_op = detail::list_insert_op<node_allocator>;

    // node allocator + embedded sentinel
    detail::compressed_pair<node_allocator, detail::list_data> m_storage;

    node_allocator& m_allocator() noexcept
    {
        return m_storage.first();
    }
    const node_allocator& m_allocator() const noexcept
    {
        return m_storage.first();
    }

    detail::list_data& m_data() noexcept
    {
        return m_storage.second;
    }
    const detail::list_data& m_data() const noexcept
    {
        return m_storage.second;
    }

    // true if nodes can move between *this and other without crossing allocators
    bool allocators_compatible(const basic_list& other) const noexcept
    {
        return alloc_traits::is_always_equal::value || m_allocator() == other.m_allocator();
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
        op.attach(pos);
        return success{};
    }

    template <typename IT1, typename IT2>
    success insert_range(link_ptr pos, IT1 first, IT2 last)
    {
        insert_op op(m_allocator());
        const success ok = op.append_range(vx::move(first), last);
        VX_RET_ERR_IF(!ok, ok);
        op.attach(pos);
        return success{};
    }

    // erase [first, last)
    void erase_range(link_ptr first, const link_ptr last) noexcept
    {
        if (first == last)
        {
            return;
        }

        const link_ptr before = first->prev;
        do
        {
            const link_ptr next = first->next;
            node::free_node(m_allocator(), first);
            first = next;

        } while (first != last);

        before->next = last;
        last->prev = before;
    }

    // Allocate a node, construct its value from args, then link it before pos. The
    // value is constructed before anything is linked, so an argument that refers to
    // an element of the list is safe. Returns nullptr if allocation fails.
    template <typename... Args>
    link_ptr emplace_node(link_ptr pos, Args&&... args)
    {
        node* n = m_allocator().allocate(1);
        if (!n)
        {
            return nullptr;
        }

        mem::construct_in_place(mem::addressof(n->value), vx::forward<Args>(args)...);
        node_base::link_before(pos, n);
        return n;
    }

public:

    //=========================================================================
    // constructors
    //=========================================================================

    basic_list() noexcept
        : m_storage(detail::zero_then_variadic_args_tag{})
    {}

    explicit basic_list(const allocator_type& alloc) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {}

    explicit basic_list(size_type count, const allocator_type& alloc = allocator_type())
        : basic_list(alloc)
    {
        VX_VERIFY(insert_n(m_data().sentinel(), count));
    }

    basic_list(size_type count, const T& value, const allocator_type& alloc = allocator_type())
        : basic_list(alloc)
    {
        VX_VERIFY(insert_n(m_data().sentinel(), count, value));
    }

    basic_list(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
        : basic_list(alloc)
    {
        VX_VERIFY(insert_range(m_data().sentinel(), init.begin(), init.end()));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    basic_list(IT first, IT last, const allocator_type& alloc = allocator_type())
        : basic_list(alloc)
    {
        VX_VERIFY(insert_range(m_data().sentinel(), first, last));
    }

    basic_list(const basic_list& other)
        : basic_list(other, allocator_type(other.m_allocator()))
    {}

    basic_list(const basic_list& other, const allocator_type& alloc)
        : basic_list(alloc)
    {
        VX_VERIFY(insert_range(m_data().sentinel(), other.begin(), other.end()));
    }

    basic_list(basic_list&& other) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, vx::move(other.m_allocator()))
    {
        m_data().take(other.m_data());
    }

    basic_list(basic_list&& other, const allocator_type& alloc) noexcept
        : basic_list(alloc)
    {
        VX_ASSERT(allocators_compatible(other));
        m_data().take(other.m_data());
    }

    //=========================================================================
    // fallible construction
    //=========================================================================

    static expected<basic_list, error> create(const allocator_type& alloc = allocator_type())
    {
        return basic_list(alloc);
    }

    static expected<basic_list, error> create(size_type count, const allocator_type& alloc = allocator_type())
    {
        basic_list list(alloc);
        const success ok = list.insert_n(list.m_data().sentinel(), count);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return list;
    }

    static expected<basic_list, error> create(size_type count, const T& value, const allocator_type& alloc = allocator_type())
    {
        basic_list list(alloc);
        const success ok = list.insert_n(list.m_data().sentinel(), count, value);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return list;
    }

    static expected<basic_list, error> create(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
    {
        return create(init.begin(), init.end(), alloc);
    }

    static expected<basic_list, error> create(const basic_list& other, const allocator_type& alloc = allocator_type())
    {
        return create(other.begin(), other.end(), alloc);
    }

    static expected<basic_list, error> create(basic_list&& other) noexcept
    {
        return basic_list(vx::move(other));
    }

    static expected<basic_list, error> create(basic_list&& other, const allocator_type& alloc) noexcept
    {
        return basic_list(vx::move(other), alloc);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static expected<basic_list, error> create(IT first, IT last, const allocator_type& alloc = allocator_type())
    {
        basic_list list(alloc);
        const success ok = list.insert_range(list.m_data().sentinel(), first, last);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return list;
    }

    //=========================================================================
    // destructor
    //=========================================================================

    ~basic_list()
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
        const link_ptr end_node = m_data().sentinel();
        link_ptr cur = m_data().head.next;

        for (; first != last && cur != end_node; ++first, cur = cur->next)
        {
            node::val(cur) = *first;
        }

        if (first != last)
        {
            return insert_range(end_node, vx::move(first), last);
        }

        erase_range(cur, end_node);
        return success{};
    }

public:

    basic_list& operator=(const basic_list& other)
    {
        VX_VERIFY(assign(other));
        return *this;
    }

    basic_list& operator=(basic_list&& other) noexcept
    {
        if (this == &other)
        {
            return *this;
        }

        clear();
        m_allocator() = vx::move(other.m_allocator());
        m_data().take(other.m_data());
        return *this;
    }

    basic_list& operator=(std::initializer_list<T> init)
    {
        VX_VERIFY(assign(init));
        return *this;
    }

    //=========================================================================
    // assign
    //=========================================================================

    success assign(const basic_list& other)
    {
        if (this == &other)
        {
            return success{};
        }

        return assign_range_impl(other.begin(), other.end());
    }

    success assign(basic_list&& other) noexcept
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
        op.attach(m_data().sentinel());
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
        return node::val(m_data().head.next);
    }

    const_reference front() const noexcept
    {
        VX_ASSERT(!empty());
        return node::val(m_data().head.next);
    }

    reference back() noexcept
    {
        VX_ASSERT(!empty());
        return node::val(m_data().head.prev);
    }

    const_reference back() const noexcept
    {
        VX_ASSERT(!empty());
        return node::val(m_data().head.prev);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() noexcept
    {
        return iterator(m_data().head.next);
    }

    const_iterator begin() const noexcept
    {
        return const_iterator(m_data().head.next);
    }

    iterator end() noexcept
    {
        return iterator(m_data().sentinel());
    }

    const_iterator end() const noexcept
    {
        return const_iterator(m_data().sentinel());
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
    }

    const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    const_reverse_iterator crend() const noexcept
    {
        return rend();
    }

    //=========================================================================
    // capacity
    //=========================================================================

    bool empty() const noexcept
    {
        return m_data().empty();
    }

    // O(n): the list does not store its size. Use empty() to test for emptiness.
    size_type count() const noexcept
    {
        size_type n = 0;
        const link_ptr end_node = m_data().sentinel();
        for (link_ptr p = m_data().head.next; p != end_node; p = p->next)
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
        erase_range(m_data().head.next, m_data().sentinel());
    }

    //=========================================================================
    // emplace / insert (failure is fatal) and *_checked (failure is returned)
    //=========================================================================

    template <typename... Args>
    iterator emplace(const_iterator pos, Args&&... args)
    {
        const link_ptr n = emplace_node(pos.link(), vx::forward<Args>(args)...);
        VX_VERIFY(n);
        return iterator(n);
    }

    template <typename... Args>
    expected<iterator, error> emplace_checked(const_iterator pos, Args&&... args)
    {
        const link_ptr n = emplace_node(pos.link(), vx::forward<Args>(args)...);
        VX_RET_UNEXPECTED_ERR_IF(!n, err::out_of_memory);
        return iterator(n);
    }

    iterator insert(const_iterator pos, const T& value)
    {
        return emplace(pos, value);
    }

    iterator insert(const_iterator pos, T&& value)
    {
        return emplace(pos, vx::move(value));
    }

    // returns an iterator to the first inserted element, or pos if nothing was inserted
    iterator insert(const_iterator pos, size_type count, const T& value)
    {
        insert_op op(m_allocator());
        VX_VERIFY(op.append_n(count, value));
        return iterator(op.attach(pos.link()));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    iterator insert(const_iterator pos, IT first, IT last)
    {
        insert_op op(m_allocator());
        VX_VERIFY(op.append_range(vx::move(first), last));
        return iterator(op.attach(pos.link()));
    }

    iterator insert(const_iterator pos, std::initializer_list<T> init)
    {
        return insert(pos, init.begin(), init.end());
    }

    expected<iterator, error> insert_checked(const_iterator pos, const T& value)
    {
        return emplace_checked(pos, value);
    }

    expected<iterator, error> insert_checked(const_iterator pos, T&& value)
    {
        return emplace_checked(pos, vx::move(value));
    }

    expected<iterator, error> insert_checked(const_iterator pos, size_type count, const T& value)
    {
        insert_op op(m_allocator());
        const success ok = op.append_n(count, value);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return iterator(op.attach(pos.link()));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    expected<iterator, error> insert_checked(const_iterator pos, IT first, IT last)
    {
        insert_op op(m_allocator());
        const success ok = op.append_range(vx::move(first), last);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return iterator(op.attach(pos.link()));
    }

    expected<iterator, error> insert_checked(const_iterator pos, std::initializer_list<T> init)
    {
        return insert_checked(pos, init.begin(), init.end());
    }

    //=========================================================================
    // emplace / push at the ends
    //=========================================================================

    template <typename... Args>
    expected<iterator, error> emplace_back(Args&&... args)
    {
        return emplace_checked(end(), vx::forward<Args>(args)...);
    }

    template <typename... Args>
    expected<iterator, error> emplace_front(Args&&... args)
    {
        return emplace_checked(begin(), vx::forward<Args>(args)...);
    }

    expected<iterator, error> push_back(const T& value)
    {
        return emplace_checked(end(), value);
    }

    expected<iterator, error> push_back(T&& value)
    {
        return emplace_checked(end(), vx::move(value));
    }

    expected<iterator, error> push_front(const T& value)
    {
        return emplace_checked(begin(), value);
    }

    expected<iterator, error> push_front(T&& value)
    {
        return emplace_checked(begin(), vx::move(value));
    }

    //=========================================================================
    // erase / pop
    //=========================================================================

    iterator erase(const_iterator pos) noexcept
    {
        VX_ASSERT(pos.link() != m_data().sentinel());
        const link_ptr next = pos.link()->next;
        node_base::unlink(pos.link());
        node::free_node(m_allocator(), pos.link());
        return iterator(next);
    }

    iterator erase(const_iterator first, const_iterator last) noexcept
    {
        erase_range(first.link(), last.link());
        return iterator(last.link());
    }

    void pop_front() noexcept
    {
        VX_ASSERT(!empty());
        erase(begin());
    }

    void pop_back() noexcept
    {
        VX_ASSERT(!empty());
        erase(const_iterator(m_data().head.prev));
    }

    //=========================================================================
    // resize
    //=========================================================================

private:

    template <typename... Args>
    success resize_impl(size_type new_size, const Args&... args)
    {
        const link_ptr end_node = m_data().sentinel();
        link_ptr cur = m_data().head.next;

        // walk until we've passed new_size elements or hit the end
        for (; cur != end_node && new_size > 0; cur = cur->next)
        {
            --new_size;
        }

        if (cur == end_node)
        {
            // too short, or exact when new_size is now 0
            return insert_n(end_node, new_size, args...);
        }

        // too long: cur is the first element to drop
        erase_range(cur, end_node);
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

    void swap(basic_list& other) noexcept
    {
        vx::swap(m_allocator(), other.m_allocator());
        m_data().swap(other.m_data());
    }

    //=========================================================================
    // merge
    //=========================================================================

private:

    // merge in the elements of other; both lists must be ordered by pred
    template <typename Pred>
    void merge_impl(basic_list& other, Pred& pred)
    {
        VX_ASSERT(allocators_compatible(other));

        if (this == &other || other.empty())
        {
            return;
        }

        if (empty())
        {
            m_data().take(other.m_data());
            return;
        }

        const link_ptr sentinel = m_data().sentinel();
        const link_ptr first = m_data().head.next;
        const link_ptr other_first = other.m_data().head.next;

        // if nothing in other belongs before our last element, appending is enough
        const bool already_ordered = !pred(node::val(other_first), node::val(m_data().head.prev));

        // move all of other to the end of *this; this leaves other's sentinel self-linked
        node_base::splice(sentinel, other_first, other.m_data().sentinel());

        if (!already_ordered)
        {
            node::inplace_merge(first, other_first, sentinel, pred);
        }
    }

public:

    void merge(basic_list& other)
    {
        vx::less<> pred;
        merge_impl(other, pred);
    }

    void merge(basic_list&& other)
    {
        merge(other);
    }

    template <typename Pred>
    void merge(basic_list& other, Pred pred)
    {
        merge_impl(other, pred);
    }

    template <typename Pred>
    void merge(basic_list&& other, Pred pred)
    {
        merge_impl(other, pred);
    }

    //=========================================================================
    // splice (all O(1), including ranges from another list)
    //=========================================================================

    // move all of other before pos
    void splice(const_iterator pos, basic_list& other) noexcept
    {
        VX_ASSERT(allocators_compatible(other));
        VX_ASSERT(this != &other);

        if (!other.empty())
        {
            node_base::splice(pos.link(), other.m_data().head.next, other.m_data().sentinel());
        }
    }

    void splice(const_iterator pos, basic_list&& other) noexcept
    {
        splice(pos, other);
    }

    // move the element it (of other) before pos
    void splice(const_iterator pos, basic_list& other, const_iterator it) noexcept
    {
        VX_ASSERT(allocators_compatible(other));
        VX_UNUSED(other); // only checked by the assert
        VX_ASSERT(it.link() != other.m_data().sentinel());

        const link_ptr next = it.link()->next;

        // otherwise it is already in place
        if (pos.link() != it.link() && pos.link() != next)
        {
            node_base::splice(pos.link(), it.link(), next);
        }
    }

    void splice(const_iterator pos, basic_list&& other, const_iterator it) noexcept
    {
        splice(pos, other, it);
    }

    // move [first, last) of other before pos. If other is *this, pos must not be in the range.
    void splice(const_iterator pos, basic_list& other, const_iterator first, const_iterator last) noexcept
    {
        VX_ASSERT(allocators_compatible(other));
        VX_UNUSED(other); // only checked by the assert

        if (first != last && pos != first && pos != last)
        {
            node_base::splice(pos.link(), first.link(), last.link());
        }
    }

    void splice(const_iterator pos, basic_list&& other, const_iterator first, const_iterator last) noexcept
    {
        splice(pos, other, first, last);
    }

    //=========================================================================
    // remove / unique
    //=========================================================================

private:

    // Removed nodes are unlinked right away but freed only when this is destroyed,
    // so the predicate (or the value passed to remove) may refer to them until then.
    struct remove_op
    {
        explicit remove_op(basic_list& list) noexcept
            : m_list(list), m_pending(nullptr)
        {}

        remove_op(const remove_op&) = delete;
        remove_op& operator=(const remove_op&) = delete;

        // unlink n from the list and park it; returns n's successor
        link_ptr transfer(link_ptr n) noexcept
        {
            const link_ptr next = n->next;
            node_base::unlink(n);
            n->next = m_pending; // the pending chain is singly linked through next
            m_pending = n;
            return next;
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

        basic_list& m_list;
        link_ptr m_pending;
    };

public:

    // erase each element satisfying pred; returns the number removed
    template <typename Pred>
    size_type remove_if(Pred pred)
    {
        remove_op op(*this);
        size_type removed = 0;
        const link_ptr end_node = m_data().sentinel();

        for (link_ptr cur = m_data().head.next; cur != end_node;)
        {
            if (pred(node::val(cur)))
            {
                cur = op.transfer(cur);
                ++removed;
            }
            else
            {
                cur = cur->next;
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
        const link_ptr end_node = m_data().sentinel();

        link_ptr first = m_data().head.next;
        link_ptr after = first->next;
        while (after != end_node)
        {
            if (pred(node::val(first), node::val(after)))
            {
                after = op.transfer(after);
                ++removed;
            }
            else
            {
                first = after;
                after = after->next;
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
        link_ptr first = m_data().head.next;
        node::sort(first, count(), pred);
    }

    void reverse() noexcept
    {
        node_base::reverse(m_data().sentinel());
    }
};

//=========================================================================
// non-member functions
//=========================================================================

template <typename T, typename Allocator>
void swap(basic_list<T, Allocator>& a, basic_list<T, Allocator>& b) noexcept
{
    a.swap(b);
}

template <typename T, typename Allocator>
bool operator==(const basic_list<T, Allocator>& lhs, const basic_list<T, Allocator>& rhs)
{
    return range::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, typename Allocator>
bool operator!=(const basic_list<T, Allocator>& lhs, const basic_list<T, Allocator>& rhs)
{
    return !(lhs == rhs);
}

template <typename T, typename Allocator>
bool operator<(const basic_list<T, Allocator>& lhs, const basic_list<T, Allocator>& rhs)
{
    return range::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, typename Allocator>
bool operator>(const basic_list<T, Allocator>& lhs, const basic_list<T, Allocator>& rhs)
{
    return rhs < lhs;
}

template <typename T, typename Allocator>
bool operator<=(const basic_list<T, Allocator>& lhs, const basic_list<T, Allocator>& rhs)
{
    return !(rhs < lhs);
}

template <typename T, typename Allocator>
bool operator>=(const basic_list<T, Allocator>& lhs, const basic_list<T, Allocator>& rhs)
{
    return !(lhs < rhs);
}

//=========================================================================

template <typename T>
using list = basic_list<T, mem::default_allocator<T>>;

} // namespace vx
