#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_function.hpp"

//=========================================================================
// is_member_function_pointer<T>
//
// True if T is a pointer to a non-static member function, with any
// cv-qualifier on the pointer itself. This includes member functions that are
// variadic, cv-qualified, ref-qualified, or noexcept.
// False for pointers to data members, plain function pointers, and anything
// else.
//
// How it works
// ------------
// Every pointer to member has the form `M C::*`, where C is the class and M
// is the type of the member. For a data member, M is an object type. For a
// member function, M is a function type, and that includes any trailing
// qualifiers: `void (C::*)() const &` has M = `void() const &`.
//
// So a single partial specialization on `M C::*` deduces the member type,
// and is_function<M> answers the question. No per-qualifier specializations
// are needed, because is_function already handles every function type shape.
//
// The pointer itself can also be cv-qualified (`void (C::*const)()`), so the
// three cv variants are forwarded to the unqualified case.
//=========================================================================

namespace vx {
namespace traits {
namespace detail {

template <typename T>
struct is_member_function_pointer_impl : public bool_constant<false>
{};

template <typename M, typename C>
struct is_member_function_pointer_impl<M C::*> : public is_function<M>
{};

} // namespace detail

//=========================================================================

template <typename T>
struct is_member_function_pointer : public detail::is_member_function_pointer_impl<T>
{};

//=========================================================================

template <typename T>
struct is_member_function_pointer<const T> : public detail::is_member_function_pointer_impl<T>
{};

template <typename T>
struct is_member_function_pointer<volatile T> : public detail::is_member_function_pointer_impl<T>
{};

template <typename T>
struct is_member_function_pointer<const volatile T> : public detail::is_member_function_pointer_impl<T>
{};

} // namespace traits
} // namespace vx
