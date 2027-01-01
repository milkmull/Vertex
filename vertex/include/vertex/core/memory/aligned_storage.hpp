#pragma once

#include "vertex/core/memory/object_lifetime.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/decay.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace mem {

#define VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK() \
    static_assert(supports<T>::value, "T does not fit in this aligned_storage (size or alignment too small)")

template <size_t Size, size_t Alignment>
class aligned_storage
{
    static_assert(Size > 0, "size too small");
    static_assert(mem::is_valid_alignment(Alignment), "alignment must be power of 2");

public:

    static constexpr size_t size = Size;
    static constexpr size_t alignment = Alignment;

    template <typename T>
    struct supports : traits::bool_constant<(sizeof(T) <= Size) && (alignof(T) <= Alignment)>
    {};

private:

    alignas(alignment) unsigned char m_storage[size];

public:

    aligned_storage() noexcept = default;
    ~aligned_storage() noexcept = default;

    aligned_storage(const aligned_storage&) = delete;
    aligned_storage(aligned_storage&&) noexcept = delete;

    aligned_storage& operator=(const aligned_storage&) = delete;
    aligned_storage& operator=(aligned_storage&&) noexcept = delete;

    // T is a reference for an lvalue, so what gets stored is the decayed type. Never
    // another aligned_storage: that would be a copy, which is deleted.
    template <typename T, VX_REQUIRES(!traits::is_same<aligned_storage, typename traits::decay<T>::type>::value)>
    explicit aligned_storage(T&& value) noexcept
    {
        construct<typename traits::decay<T>::type>(vx::forward<T>(value));
    }

    template <typename T, typename... Args>
    void construct(Args&&... args)
    {
        VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK();
        mem::construct_in_place<T>(ptr<T>(), vx::forward<Args>(args)...);
    }

    template <typename T>
    void destroy() noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK();
        mem::destroy_in_place(ptr<T>());
    }

    template <typename T>
    T* ptr() noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK();
        return reinterpret_cast<T*>(m_storage);
    }

    template <typename T>
    const T* ptr() const noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK();
        return reinterpret_cast<const T*>(m_storage);
    }

    template <typename T>
    T& get() noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK();
        return *ptr<T>();
    }

    template <typename T>
    const T& get() const noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK();
        return *ptr<T>();
    }
};

#undef VX_DETAIL_ALIGNED_STORAGE_TYPE_CHECK

} // namespace mem
} // namespace vx
