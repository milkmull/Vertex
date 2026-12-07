/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2009 Helge Bahmann
 * Copyright (c) 2012 Tim Blechmann
 * Copyright (c) 2014-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/core_arch_ops_msvc_x86.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/cpu/atomic/_common/core_arch_ops_fwd.hpp"
#include "vertex/cpu/atomic/_common/core_ops_cas_based.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct core_arch_ops_msvc_x86_base
{
    static constexpr bool full_cas_based = false;
    static constexpr bool is_always_lock_free = true;

    static VX_FORCE_INLINE void fence_before(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    static VX_FORCE_INLINE void fence_after(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    static VX_FORCE_INLINE void fence_after_load(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        // On x86 and x86_64 there is no need for a hardware barrier,
        // even if seq_cst memory order is requested, because all
        // seq_cst writes are implemented with lock-prefixed operations
        // or xchg which has implied lock prefix. Therefore normal loads
        // are already ordered with seq_cst stores on these architectures.
    }
};

template <size_t Size, bool Signed, typename Derived>
struct core_arch_ops_msvc_x86 : public core_arch_ops_msvc_x86_base
{
    using storage_type = typename storage_traits<Size>::type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment = storage_traits<Size>::alignment;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        if (order != memory_order::seq_cst)
        {
            fence_before(order);
            storage = v;
            fence_after(order);
        }
        else
        {
            Derived::exchange(storage, v, order);
        }
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v = storage;
        fence_after_load(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        using signed_storeage_type = typename traits::make_signed<storage_type>::type;
        return Derived::fetch_add(storage, static_cast<storage_type>(-static_cast<signed_storeage_type>(v)), order);
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        return Derived::compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!Derived::exchange(storage, static_cast<storage_type>(1), order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        store(storage, static_cast<storage_type>(0), order);
    }
};

template <bool Signed>
struct core_arch_ops<4u, Signed> : public core_arch_ops_msvc_x86<4u, Signed, core_arch_ops<4u, Signed>>
{
    using base_type = core_arch_ops_msvc_x86<4u, Signed, core_arch_ops<4u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(&storage, v));
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(&storage, v));
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        storage_type previous = expected;
        storage_type old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(&storage, desired, previous));
        expected = old_val;
        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32)

        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32(&storage, v));

#else

        storage_type res = storage;
        while (!compare_exchange_strong(storage, res, res & v, order, memory_order::relaxed)) {}
        return res;

#endif
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32)

        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32(&storage, v));

#else

        storage_type res = storage;
        while (!compare_exchange_strong(storage, res, res | v, order, memory_order::relaxed)) {}
        return res;

#endif
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32)

        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32(&storage, v));

#else

        storage_type res = storage;
        while (!compare_exchange_strong(storage, res, res ^ v, order, memory_order::relaxed)) {}
        return res;

#endif
    }
};

#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8)

template <bool Signed>
struct core_arch_ops<1u, Signed> : public core_arch_ops_msvc_x86<1u, Signed, core_arch_ops<1u, Signed>>
{
    using base_type = core_arch_ops_msvc_x86<1u, Signed, core_arch_ops<1u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8(&storage, v));
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8(&storage, v));
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        storage_type previous = expected;
        storage_type old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8(&storage, desired, previous));
        expected = old_val;
        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8(&storage, v));
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8(&storage, v));
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8(&storage, v));
    }
};

#elif defined(_M_IX86)

template <bool Signed>
struct core_arch_ops<1u, Signed> : public core_arch_ops_msvc_x86<1u, Signed, core_arch_ops<1u, Signed>>
{
    using base_type = core_arch_ops_msvc_x86<1u, Signed, core_arch_ops<1u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
        {
            mov edx, storage
            movzx eax, v
            lock xadd byte ptr [edx], al
            movzx v, al
        };
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
        {
            mov edx, storage
            movzx eax, v
            xchg byte ptr [edx], al
            movzx v, al
        };
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        base_type::fence_before(success_order);
        bool success;

        // clang-format off
        __asm
        {
            mov esi, expected
            mov edi, storage
            movzx eax, byte ptr [esi]
            movzx edx, desired
            lock cmpexchg byte ptr [edi], dl
            mov byte ptr [esi], al
            sete success

        };
        // clang-format on

        base_type::fence_after(success_order);
        return success;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
        {
            mov edi, storage
            movzx ecx, v
            xor edx, edx
            movzx eax, byte ptr [edi]
            align 16
        again:
            mov dl, al
            and dl, cl
            lock cmpxchg byte ptr [edi], dl
            jne again
            mov v, al
        };
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
        {
            mov edi, storage
            movzx ecx, v
            xor edx, edx
            movzx eax, byte ptr [edi]
            align 16
        again:
            mov dl, al
            or dl, cl
            lock cmpxchg byte ptr [edi], dl
            jne again
            mov v, al
        };
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
        {
            mov edi, storage
            movzx ecx, v
            xor edx, edx
            movzx eax, byte ptr [edi]
            align 16
        again:
            mov dl, al
            xor dl, cl
            lock cmpxchg byte ptr [edi], dl
            jne again
            mov v, al
        };
        // clang-format on

        base_type::fence_after(order);
        return v;
    }
};

#else

template <bool Signed>
struct core_arch_ops<1u, Signed> : public core_arch_ops_msvc_x86<1u, Signed, core_arch_ops<1u, Signed>>
{};

#endif

#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16)

template <bool Signed>
struct core_arch_ops<2u, Signed> : public core_arch_ops_msvc_x86<2u, Signed, core_arch_ops<2u, Signed>>
{
    using base_type = core_arch_ops_msvc_x86<2u, Signed, core_arch_ops<2u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16(&storage, v));
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16(&storage, v));
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        storage_type previous = expected;
        storage_type old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16(&storage, desired, previous));
        expected = old_val;
        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16(&storage, v));
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16(&storage, v));
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16(&storage, v));
    }
};

#elif defined(_M_IX86)

template <bool Signed>
struct core_arch_ops<2u, Signed> : public core_arch_ops_msvc_x86<2u, Signed, core_arch_ops<2u, Signed>>
{
    using base_type = core_arch_ops_msvc_x86<2u, Signed, core_arch_ops<2u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
        {
            mov edx, storage
            movzx eax, v
            lock xadd word ptr [edx], ax
            movzx v, ax
        };
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
        {
            mov edx, storage
            movzx eax, v
            xchg word ptr [edx], ax
            movzx v, ax
        };
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        base_type::fence_before(success_order);
        bool success;

        // clang-format off
        __asm
        {
            mov esi, expected
            mov edi, storage
            movzx eax, word ptr [esi]
            movzx edx, desired
            lock cmpexchg word ptr [edi], dx
            mov byte ptr [esi], ax
            sete success

        };
        // clang-format on

        base_type::fence_after(success_order);
        return success;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
            {
            mov edi, storage
            movzx ecx, v
            xor edx, edx
            movzx eax, word ptr [edi]
            axign 16
        again:
            mov dx, ax
            and dx, cx
            lock cmpxchg word ptr [edi], dx
            jne again
            mov v, ax
            }
        ;
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
            {
            mov edi, storage
            movzx ecx, v
            xor edx, edx
            movzx eax, word ptr [edi]
            axign 16
        again:
            mov dx, ax
            or dx, cx
            lock cmpxchg word ptr [edi], dx
            jne again
            mov v, ax
            }
        ;
        // clang-format on

        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);

        // clang-format off
        __asm
            {
            mov edi, storage
            movzx ecx, v
            xor edx, edx
            movzx eax, word ptr [edi]
            axign 16
        again:
            mov dx, ax
            xor dx, cx
            lock cmpxchg word ptr [edi], dx
            jne again
            mov v, ax
            }
        ;
        // clang-format on

        base_type::fence_after(order);
        return v;
    }
};

#else

template <bool Signed>
struct core_arch_ops<2u, Signed> : public core_arch_ops_msvc_x86<2u, Signed, core_arch_ops<2u, Signed>>
{};

#endif

#if defined(VX_DETAIL_CPU_ATOMIC_X86_HAVE_CMPXCHG8B)

template <bool Signed>
struct msvc_dcas_x86
{
    using storage_type = typename storage_traits<8u>::type;

    static constexpr bool full_cas_based = true;
    static constexpr bool is_always_lock_free = true;

    static constexpr size_t storage_size = 8u;
    static constexpr size_t storage_alignment = 8u;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE bool is_8_byte_aligned(const volatile storage_type* p) noexcept
    {
        return (static_cast<uintptr_t>(p) & 7u) == 0u;
    }

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        volatile storage_type* p = &storage;

        // clang-format off

        if (VX_LIKELY(order != memory_order::seq_cst && is_8_byte_aligned(p)))
        {
    #if defined(_M_IX86_FP) && _M_IX86_FP >= 2

        #if defined(__AVX__)

            __asm
            {
                mov edx, p
                vmovq xmm4, v
                vmovq qword ptr [edx], xmm4
            };

        #else

            __asm
            {
                mov edx, p
                movq xmm4, v
                movq qword ptr [edx], xmm4
            };

        #endif

    #else

            __asm
            {
                mov edx, p
                fild v
                fistp qword ptr [edx]
            };

    #endif
        }
        else
        {
            uint32_t backup;

            __asm
            {
                mov backup, ebx
                mov edi, p
                mov ebx, dword ptr [v]
                mov ecx, dword ptr [v + 4]
                mov eax, dword ptr [edi]
                mov edx, dword ptr [edi + 4]
                align 16
            again:
                lock cmpxchg8b qword ptr [edi]
                jne again
                mov ebx, backup
            };
        }

        // clang-format on

        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    static VX_FORCE_INLINE void load(const volatile storage_type& storage, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        const volatile storage_type* p = &storage;
        storage_type value;

        // clang-format off

        if (VX_LIKELY(is_8_byte_aligned(p)))
        {
    #if defined(_M_IX86_FP) && _M_IX86_FP >= 2

        #if defined(__AVX__)

            __asm
            {
                mov edx, p
                vmovq xmm4, qword ptr [edx]
                vmovq value, xmm4
            };

        #else

            __asm
            {
                mov edx, p
                movq xmm4, qword ptr [edx]
                movq value, xmm4
            };

        #endif

    #else

            __asm
            {
                mov edx, p
                fild qword ptr [edx]
                fistp value
            };

    #endif
        }
        else
        {
            // We don't care for comparison result here; the previous value will be stored into value anyway.
            // Also we don't care for ebx and ecx values, they just have to be equal to eax and edx before cmpxchg8b.
            __asm
            {
                mov edi, p
                mov eax, ebx
                mov edx, ecx
                lock cmpxchg8b qword ptr [edi]
                mov dword ptr [value], eax
                mov dword ptr [value + 4], edx
            };
        }

        // clang-format on

        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        return value;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        // MSVC-11 in 32-bit mode sometimes generates messed up code without compiler barriers,
        // even though the _InterlockedCompareExchange64 intrinsic already provides one.
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        volatile storage_type* p = &storage;
        volatile storage_type* p = &storage;

    #if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64)

        const storage_type old_val = (storage_type)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(p, desired, expected);
        const bool result = (old_val == expected);
        expected = old_val;

    #else

        bool result;
        uint32_t backup;

        // clang-format off
        __asm
        {
            mov backup, ebx
            mov edi, p
            mov esi, expected
            mov ebx, dword ptr [desired]
            mov ecx, dword ptr [desired + 4]
            mov eax, dword ptr [esi]
            mov edx, dword ptr [esi + 4]
            lock cmpxchg8b qword ptr [edi]
            mov dword ptr [esi], eax
            mov dword ptr [esi + 4], edx
            mov ebx, backup
            sete result
        };
            // clang-format on

    #endif

        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        return result;
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        return compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        volatile storage_type* p = &storage;
        uint32_t backup;

        // clang-format off
        __asm
        {
            mov backup, ebx
            mov edi, p
            mov ebx, dword ptr [v]
            mov ecx, dword ptr [v + 4]
            mov eax, dword ptr [edi]
            mov edx, dword ptr [edi + 4]
            align 16
        again:
            lock cmpxchg8b qword ptr [edi]
            jne again
            mov ebx, backup
            mov dword ptr [v], eax
            mov dword ptr [v + 4], edx
        };
        // clang-format on

        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        return v;
    }
};

template <bool Signed>
struct core_arch_ops<8u, Signed> : public core_ops_cas_based<msvc_dcas_x86<Signed>>
{
};

#elif defined(_M_AMD64)

template <bool Signed>
struct core_arch_ops<8u, Signed> : public core_arch_ops_msvc_x86<8u, Signed, core_arch_ops<8u, Signed>>
{
    using base_type = core_arch_ops_msvc_x86<8u, Signed, core_arch_ops<8u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(&storage, v));
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(&storage, v));
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order, memory_order) noexcept
    {
        storage_type previous = expected;
        storage_type old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(&storage, desired, previous));
        expected = old_val;
        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64(&storage, v));
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64(&storage, v));
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order) noexcept
    {
        return static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64(&storage, v));
    }
};

#endif

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
