#pragma once

#include "vertex/config/warnings.hpp"

//=============================================================================
// scoped flag enum
//=============================================================================

// clang-format off

#define VX_FLAGS_UT_DECLARE_BEGIN(name, ut) \
struct name \
{ \
    using underlying_type = ut; \
\
    VX_WARNING_PUSH() \
    VX_WARNING_DISABLE("-Wuninitialized", 26495) \
    name() noexcept = default; \
    VX_WARNING_POP() \
\
    constexpr explicit name(underlying_type x) noexcept : m_value(x) {} \
    constexpr explicit operator underlying_type() const noexcept { return m_value; } \
\
private: \
\
    underlying_type m_value; \
\
public: \
\
    enum enum_type : underlying_type

#define VX_FLAGS_DECLARE_BEGIN(name) VX_FLAGS_UT_DECLARE_BEGIN(name, int)

#define VX_FLAGS_DECLARE_END(name) \
; \
\
constexpr name(enum_type x) noexcept : m_value(static_cast<underlying_type>(x)) {} \
constexpr explicit operator enum_type() const noexcept {return static_cast<enum_type>(m_value); } \
constexpr underlying_type raw() const noexcept { return m_value; } \
\
constexpr explicit operator bool() const noexcept { return !!m_value; } \
\
friend constexpr bool operator==(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value) == static_cast<enum_type>(rhs.m_value); } \
friend constexpr bool operator!=(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value) != static_cast<enum_type>(rhs.m_value); } \
friend constexpr bool operator<(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value) < static_cast<enum_type>(rhs.m_value); } \
friend constexpr bool operator<=(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value) <= static_cast<enum_type>(rhs.m_value); } \
friend constexpr bool operator>(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value) > static_cast<enum_type>(rhs.m_value); } \
friend constexpr bool operator>=(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value) >= static_cast<enum_type>(rhs.m_value); } \
\
friend constexpr bool operator!(name lhs) noexcept { return !static_cast<underlying_type>(lhs.m_value); } \
\
friend constexpr enum_type operator|(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value | rhs.m_value); } \
friend constexpr enum_type operator|(enum_type lhs, enum_type rhs) noexcept { return static_cast<enum_type>(static_cast<underlying_type>(lhs) | static_cast<underlying_type>(rhs)); } \
\
friend constexpr enum_type operator&(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value & rhs.m_value); } \
friend constexpr enum_type operator&(enum_type lhs, enum_type rhs) noexcept { return static_cast<enum_type>(static_cast<underlying_type>(lhs) & static_cast<underlying_type>(rhs)); } \
\
friend constexpr enum_type operator^(name lhs, name rhs) noexcept { return static_cast<enum_type>(lhs.m_value ^ rhs.m_value); } \
friend constexpr enum_type operator^(enum_type lhs, enum_type rhs) noexcept { return static_cast<enum_type>(static_cast<underlying_type>(lhs) ^ static_cast<underlying_type>(rhs)); } \
\
friend constexpr enum_type operator~(name lhs) noexcept { return static_cast<enum_type>(~lhs.m_value); } \
friend constexpr enum_type operator~(enum_type lhs) noexcept { return static_cast<enum_type>(~static_cast<underlying_type>(lhs)); } \
\
friend constexpr name& operator|=(name& lhs, name rhs) noexcept { lhs = lhs | rhs; return lhs; } \
friend constexpr name& operator|=(name& lhs, enum_type rhs) noexcept { lhs = lhs | rhs; return lhs; } \
\
friend constexpr name& operator&=(name& lhs, name rhs) noexcept { lhs = lhs & rhs; return lhs; } \
friend constexpr name& operator&=(name& lhs, enum_type rhs) noexcept { lhs = lhs & rhs; return lhs; } \
\
friend constexpr name& operator^=(name& lhs, name rhs) noexcept { lhs = lhs ^ rhs; return lhs; } \
friend constexpr name& operator^=(name& lhs, enum_type rhs) noexcept { lhs = lhs ^ rhs; return lhs; } \
};

// clang-format on

#define VX_FLAGS_UT(name, ut, ...) \
    VX_FLAGS_UT_DECLARE_BEGIN(name, ut){ __VA_ARGS__ } VX_FLAGS_DECLARE_END(name)

#define VX_FLAGS(name, ...) VX_FLAGS_UT(name, int, __VA_ARGS__)

#define VX_BIT(x) (1 << ((x) + 1))
