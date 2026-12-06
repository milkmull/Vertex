#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/memory.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

template <typename T>
VX_FORCE_INLINE void non_atomic_load(const volatile T& from, T& to) noexcept
{
    to = from;
}

// Raw byte storage for sizes that have no integer type.
template <size_t Size, size_t Alignment = 1>
struct VX_MAY_ALIAS buffer_storage
{
    alignas(Alignment) unsigned char data[Size];

    VX_FORCE_INLINE bool operator!() const noexcept
    {
        return data[0] == 0 && mem::compare(data, data + 1, Size - 1) == 0;
    }

    VX_FORCE_INLINE bool operator==(const buffer_storage& that) const noexcept
    {
        return mem::compare(data, that.data, Size) == 0;
    }

    VX_FORCE_INLINE bool operator!=(const buffer_storage& that) const noexcept
    {
        return mem::compare(data, that.data, Size) != 0;
    }
};

template <size_t Size, size_t Alignment>
VX_FORCE_INLINE void non_atomic_load(const volatile buffer_storage<Size, Alignment>& from, buffer_storage<Size, Alignment>& to) noexcept
{
    mem::copy(to.data, const_cast<const unsigned char*>(from.data), Size);
}

} // namespace detail

template <size_t Size>
struct storage_traits
{
    using type = detail::buffer_storage<Size, 1u>;

    static constexpr size_t native_alignment = 1u;

    // By default, prefer the maximum supported alignment
    static constexpr size_t alignment = mem::max_align;
};

template <>
struct storage_traits<1u>
{
    using type = uint8_t VX_MAY_ALIAS;

    static constexpr size_t native_alignment = alignof(uint8_t);
    static constexpr size_t alignment = 1u;
};

template <>
struct storage_traits<2u>
{
    using type = uint16_t VX_MAY_ALIAS;

    static constexpr size_t native_alignment = alignof(uint16_t);
    static constexpr size_t alignment = 2u;
};

template <>
struct storage_traits<4u>
{
    using type = uint32_t VX_MAY_ALIAS;

    static constexpr size_t native_alignment = alignof(uint32_t);
    static constexpr size_t alignment = 4u;
};

template <>
struct storage_traits<8u>
{
    using type = uint64_t VX_MAY_ALIAS;

    static constexpr size_t native_alignment = alignof(uint64_t);
    static constexpr size_t alignment = 8u;
};

template <>
struct storage_traits<16>
{
    using type = detail::buffer_storage<16, mem::max_align>;

    static constexpr size_t native_alignment = 16;
    static constexpr size_t alignment = 16;
};

// Storage size for a T: odd sizes round up so a native op can be used.
// The padding bytes must be zeroed before a value is copied in, and
// compare-exchange must copy back only sizeof(T) bytes.
template <typename T>
struct storage_size_of
{
    static constexpr size_t size = sizeof(T);
    static constexpr size_t value = (size == 3 ? 4 : (size >= 5 && size <= 7 ? 8 : (size >= 9 && size <= 15 ? 16 : size)));
};

} // namespace atomic
} // namespace cpu
} // namespace vx
