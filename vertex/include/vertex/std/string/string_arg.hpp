#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/string/cstring.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/is_character.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/traits/remove_cv.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/os/heap.hpp"
#include "vertex/os/native_string.hpp"
#include "vertex/std/string/transcode.hpp"
#include "vertex/std/traits/path_traits.hpp"
#include "vertex/std/traits/string_traits.hpp"

namespace vx {
namespace str {

namespace detail {

// has a data() and a size() that are the characters of a text
template <typename S>
struct has_text : traits::bool_constant<traits::is_string_like<S>::value || traits::is_path<S>::value>
{};

// has a c_str() that returns const C*
template <typename S, typename C, typename = void>
struct has_c_str : traits::false_type
{};

template <typename S, typename C>
struct has_c_str<S, C, traits::void_t<decltype(traits::declval<const S&>().c_str())>> : traits::is_same<decltype(traits::declval<const S&>().c_str()), const C*>
{};

// the character of a pointer, an array or a string, or void
template <typename S, typename = void>
struct char_of
{
    using type = void;
};

template <typename C>
struct char_of<C*>
{
    using type = typename traits::remove_cv<C>::type;
};

template <typename C, size_t N>
struct char_of<C[N]>
{
    using type = typename traits::remove_cv<C>::type;
};

template <typename S>
struct char_of<S, traits::void_t<typename S::value_type>>
{
    using type = typename S::value_type;
};

template <typename C>
struct characters
{
    const C* data;
    size_t size;
};

template <typename C>
constexpr characters<C> get_characters(const C* s) noexcept
{
    VX_ASSERT(s);
    return { s, str::length(s) };
}

template <typename S, VX_REQUIRES(has_text<S>::value)>
constexpr characters<typename S::value_type> get_characters(const S& s) noexcept
{
    return { s.data(), s.size() };
}

// has a c_str() and is not a string, such as a std::filesystem::path
template <typename S, VX_REQUIRES(!has_text<S>::value && has_c_str<S, typename S::value_type>::value)>
constexpr characters<typename S::value_type> get_characters(const S& s) noexcept
{
    return get_characters(s.c_str());
}

template <typename C, typename S>
struct is_direct_cstring : traits::bool_constant<has_c_str<S, C>::value || (!has_text<S>::value && traits::is_same<typename char_of<S>::type, C>::value)>
{};

template <typename C, typename S>
struct is_direct_view : traits::is_same<typename char_of<S>::type, C>
{};

//==============================================================================

// A null-terminated copy. On the stack unless it is long.
template <typename C>
class temporary_copy
{
public:

    // the most characters that fit without the heap, including the terminator
    static constexpr size_t stack_capacity = 264;

    temporary_copy(const temporary_copy&) = delete;
    temporary_copy& operator=(const temporary_copy&) = delete;

    explicit operator bool() const noexcept
    {
        return m_error == err::none;
    }

    err::code get_error() const noexcept
    {
        return m_error;
    }

protected:

    template <typename C2>
    temporary_copy(characters<C2> s, bool allow_null) noexcept
    {
        m_error = (!allow_null && str::find_n(s.data, s.size, C2(0))) ? err::invalid_argument : copy(s.data, s.size);
    }

    ~temporary_copy()
    {
        if (m_heap)
        {
            os::heap::deallocate_raw(m_heap);
        }
    }

    const C* m_data = nullptr; // null if there was an error
    size_t m_size = 0;

private:

    // Returns null if there is no memory. size is without the terminator.
    C* get_buffer(size_t size) noexcept
    {
        if (size < stack_capacity)
        {
            return m_stack;
        }

        if (size < mem::max_array_size<C>())
        {
            m_heap = static_cast<C*>(os::heap::allocate((size + 1) * sizeof(C)));
        }
        return m_heap;
    }

    err::code copy(const C* s, size_t size) noexcept
    {
        C* const buffer = get_buffer(size);
        if (!buffer)
        {
            return err::out_of_memory;
        }

        mem::copy(buffer, s, size * sizeof(C));
        buffer[size] = C(0);
        m_data = buffer;
        m_size = size;
        return err::none;
    }

    template <typename C2>
    err::code copy(const C2* s, size_t size) noexcept
    {
        // most fit on the stack, and then the size does not have to be known first
        C* buffer = m_stack;
        auto r = str::transcode(s, size, buffer, stack_capacity - 1);

        if (!r.complete)
        {
            const size_t needed = str::transcode_size<C>(s, size);
            buffer = get_buffer(needed);
            if (!buffer)
            {
                return err::out_of_memory;
            }
            r = str::transcode(s, size, buffer, needed);
        }

        // Don't use the replacement character: it would be the name of something else
        if (r.replaced != 0)
        {
            return err::invalid_data;
        }

        *r.dst_end = C(0);
        m_data = buffer;
        m_size = static_cast<size_t>(r.dst_end - buffer);
        return err::none;
    }

    C* m_heap = nullptr;
    err::code m_error;
    C m_stack[stack_capacity]; // not initialized
};

// Uses the string as it is, so it can't fail
class temporary_direct
{
public:

    constexpr temporary_direct() noexcept = default;
    temporary_direct(const temporary_direct&) = delete;
    temporary_direct& operator=(const temporary_direct&) = delete;

    constexpr explicit operator bool() const noexcept
    {
        return true;
    }

    constexpr err::code get_error() const noexcept
    {
        return err::none;
    }
};

} // namespace detail

} // namespace str

//==============================================================================
// is_string_arg and is_cstring_arg
//==============================================================================
// What string_view_arg and cstring_arg take. Use them to constrain a function that is a template on
// the string, so that a wrong type is an error where the function is called.
//==============================================================================

namespace traits {
namespace detail {

template <typename S, typename = void>
struct is_string_arg_impl : false_type
{};

template <typename S>
struct is_string_arg_impl<S, void_t<decltype(str::detail::get_characters(declval<const S&>()))>> : is_char<typename str::detail::char_of<S>::type>
{};

} // namespace detail

// a pointer, an array, a string, a path, or something else with a value_type and a c_str()
template <typename S>
struct is_string_arg : detail::is_string_arg_impl<S>
{};

// Also takes what only has a c_str(), if that is already a const C*
template <typename S, typename C>
struct is_cstring_arg : bool_constant<is_string_arg<S>::value || str::detail::has_c_str<S, C>::value>
{};

} // namespace traits

namespace str {

//==============================================================================
// cstring_arg and string_view_arg
//==============================================================================
// Give a string of type S to a function that needs characters of type C. Which one to use depends
// on what that function takes:
//
// - cstring_arg has c_str(), for a function that needs a null at the end
// - string_view_arg has data() and size(), for a function that takes a size
//
// They are for functions that are templates on the string:
//
//     template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
//     os::success_info load(const S& name)
//     {
//         const native_cstring_arg<S> arg(name);
//         VX_RET_ERR_IF(!arg, arg.get_error());
//         return os::load(arg.c_str());
//     }
//
// S decides what they are when it is compiled. If it can be used as it is they only point to it.
// Then they can't fail, and the check above is not in the program. Otherwise it is copied to a
// buffer:
//
//                                      cstring_arg          string_view_arg
//     pointer, literal, has c_str()    as it is             as it is
//     string view, path view           copied               as it is
//     other characters                 converted            converted
//
// A copy fails if the heap is out of memory, or if the text can't be converted. For a cstring it
// also fails if there is a null in the text, because that would cut off the rest without notice.
//
// They can point to the string, so they must not live longer. Pointers must not be null.
//==============================================================================

template <typename C, typename S, bool Direct = detail::is_direct_cstring<C, S>::value>
class cstring_arg : public detail::temporary_copy<C>
{
    static_assert(traits::is_cstring_arg<S, C>::value, "S is not a string");

public:

    explicit cstring_arg(const S& s) noexcept
        : detail::temporary_copy<C>(detail::get_characters(s), false)
    {}

    // null if there was an error
    const C* c_str() const noexcept
    {
        return this->m_data;
    }
};

template <typename C, typename S>
class cstring_arg<C, S, true> : public detail::temporary_direct
{
    static_assert(traits::is_cstring_arg<S, C>::value, "S is not a string");

public:

    constexpr explicit cstring_arg(const S& s) noexcept
        : m_data(get(s))
    {}

    constexpr const C* c_str() const noexcept
    {
        return m_data;
    }

private:

    static constexpr const C* get(const C* s) noexcept
    {
        VX_ASSERT(s);
        return s;
    }

    template <typename S2, VX_REQUIRES(detail::has_c_str<S2, C>::value)>
    static constexpr const C* get(const S2& s) noexcept
    {
        return s.c_str();
    }

    const C* m_data;
};

template <typename C, typename S, bool Direct = detail::is_direct_view<C, S>::value>
class string_view_arg : public detail::temporary_copy<C>
{
    static_assert(traits::is_string_arg<S>::value, "S is not a string");

public:

    explicit string_view_arg(const S& s) noexcept
        : detail::temporary_copy<C>(detail::get_characters(s), true)
    {}

    // null if there was an error
    const C* data() const noexcept
    {
        return this->m_data;
    }

    size_t size() const noexcept
    {
        return this->m_size;
    }
};

template <typename C, typename S>
class string_view_arg<C, S, true> : public detail::temporary_direct
{
    static_assert(traits::is_string_arg<S>::value, "S is not a string");

public:

    constexpr explicit string_view_arg(const S& s) noexcept
        : m_characters(detail::get_characters(s))
    {}

    constexpr const C* data() const noexcept
    {
        return m_characters.data;
    }

    constexpr size_t size() const noexcept
    {
        return m_characters.size;
    }

private:

    detail::characters<C> m_characters;
};

} // namespace str

// For functions that call the system. These only convert UTF-8 on Windows.

template <typename S>
using native_cstring_arg = str::cstring_arg<os::native_char, S>;

template <typename S>
using native_view_arg = str::string_view_arg<os::native_char, S>;

} // namespace vx
