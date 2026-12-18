#pragma once

#include "vertex/core/bit.hpp"
#include "vertex/core/lifetime.hpp"
#include "vertex/core/utility.hpp"

namespace vx {

#define VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK() \
    static_assert(sizeof(T) <= size, "size too small"); \
    static_assert(alignof(T) <= alignment, "alignment too small")

template <size_t Size, size_t Alignment>
class aligned_storage
{
    static_assert(Size > 0, "size too small");
    static_assert(bit::is_pow2(Alignment), "alignment must be power of 2");
    static_assert(Alignment > 0, "alignment size too small");

public:

    static constexpr size_t size = Size;
    static constexpr size_t alignment = Alignment;

private:

    alignas(alignment) unsigned char m_storage[size];

public:

    aligned_storage() noexcept = default;
    ~aligned_storage() noexcept = default;

    aligned_storage(const aligned_storage&) = delete;
    aligned_storage(aligned_storage&&) noexcept = delete;

    aligned_storage& operator=(const aligned_storage&) = delete;
    aligned_storage& operator=(aligned_storage&&) noexcept = delete;

    template <typename T>
    explicit aligned_storage(T&& value) noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK();
        construct<T>(vx::move(value));
    }

    template <typename T, typename... Args>
    void construct(Args&&... args)
    {
        VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK();
        mem::construct_in_place<T>(ptr<T>(), vx::forward<Args>(args)...);
    }

    template <typename T>
    void destroy() noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK();
        mem::destroy_in_place(ptr<T>());
    }

    template <typename T>
    T* ptr() noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK();
        return reinterpret_cast<T*>(m_storage);
    }

    template <typename T>
    const T* ptr() const noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK();
        return reinterpret_cast<const T*>(m_storage);
    }

    template <typename T>
    T& get() noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK();
        return *ptr<T>();
    }

    template <typename T>
    const T& get() const noexcept
    {
        VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK();
        return *ptr<T>();
    }
};

#undef VX_DETAIL_ALIGNED_STORAGE_SIZE_CHECK

} // namespace vx
