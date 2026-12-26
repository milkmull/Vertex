#pragma once

#include "vertex/core/algorithm/min_max.hpp"
#include "vertex/core/memory/aligned_storage.hpp"
#include "vertex/core/type_traits.hpp"

namespace vx {
namespace mem {

namespace detail {

// Storage sized for the largest member and aligned for the strictest member.
template <typename... Types>
using variant_storage_base = aligned_storage<
    vx::max<size_t>(sizeof(Types)...),
    vx::max<size_t>(alignof(Types)...)>;

} // namespace detail

#define VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK() \
    static_assert(supports<T>::value, "T is not one of variant_storage's Types...")

//=====================================
// variant_storage: an aligned_storage sized to fit any of Types...,
// restricted so only members of that pack can be constructed/read.
//=====================================

template <typename... Types>
class variant_storage : private detail::variant_storage_base<Types...>
{
    static_assert(sizeof...(Types) > 0, "variant_storage requires at least one type");
    using base = detail::variant_storage_base<Types...>;

public:

    using base::alignment;
    using base::size;

    template <typename T>
    struct supports : traits::is_one_of<T, Types...>
    {};

    variant_storage() noexcept = default;
    ~variant_storage() noexcept = default;

    variant_storage(const variant_storage&) = delete;
    variant_storage(variant_storage&&) noexcept = delete;
    variant_storage& operator=(const variant_storage&) = delete;
    variant_storage& operator=(variant_storage&&) noexcept = delete;

    template <typename T, typename... Args>
    void construct(Args&&... args)
    {
        VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK();
        base::template construct<T>(vx::forward<Args>(args)...);
    }

    template <typename T>
    void destroy() noexcept
    {
        VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK();
        base::template destroy<T>();
    }

    template <typename T>
    T* ptr() noexcept
    {
        VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK();
        return base::template ptr<T>();
    }

    template <typename T>
    const T* ptr() const noexcept
    {
        VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK();
        return base::template ptr<T>();
    }

    template <typename T>
    T& get() noexcept
    {
        VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK();
        return base::template get<T>();
    }

    template <typename T>
    const T& get() const noexcept
    {
        VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK();
        return base::template get<T>();
    }
};

#undef VX_DETAIL_VARIANT_STORAGE_TYPE_CHECK

} // namespace mem
} // namespace vx
