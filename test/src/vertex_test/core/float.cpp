#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

#include "vertex/core/float.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

#define VX_TEST_CHK(id, ...) \
    do \
    { \
        if (!(__VA_ARGS__)) \
        { \
            return id; \
        } \
    } while (0)

//=========================================================================
// reference model (independent literals, not read from float_traits)
//=========================================================================

template <typename F>
struct ref
{
    using U = typename float_bits<F>::uint_type;

    static constexpr int mant()
    { return std::is_same<F, float>::value ? 23 : 52; }
    static constexpr int ebits()
    { return std::is_same<F, float>::value ? 8 : 11; }
    static constexpr int bias()
    { return std::is_same<F, float>::value ? 127 : 1023; }

    static constexpr U sign()
    { return U(1) << (mant() + ebits()); }
    static constexpr U infexp()
    { return (U(1) << ebits()) - 1; }
    static constexpr U mantmask()
    { return (U(1) << mant()) - 1; }
    static constexpr U qbit()
    { return U(1) << (mant() - 1); }

    static constexpr U make(const bool neg, const U e, const U m)
    {
        return (neg ? sign() : U(0)) | (e << mant()) | m;
    }
};

// Always pass the exact uint_type: float_bits<float>(0) is ambiguous
// (int converts to both float and uint32_t).
template <typename F>
constexpr float_bits<F> mk(const typename ref<F>::U v)
{
    return float_bits<F>(v);
}

// cls: 0 zero, 1 subnormal, 2 normal, 3 inf, 4 quiet nan, 5 signaling nan
template <typename F>
constexpr bool matches(const float_bits<F> b, const int cls, const bool neg)
{
    return b.is_zero() == (cls == 0) && b.is_subnormal() == (cls == 1) && b.is_normal() == (cls == 2) &&
        b.is_inf() == (cls == 3) && b.is_nan() == (cls >= 4) && b.is_quiet_nan() == (cls == 4) &&
        b.is_signaling_nan() == (cls == 5) && b.is_finite() == (cls <= 2) && b.sign() == neg &&
        b.is_negative() == neg;
}

//=========================================================================
// float_traits: literal values
//=========================================================================

VX_STATIC_CHECK((std::is_same<float_traits<float>::uint_type, std::uint32_t>::value));
VX_STATIC_CHECK((std::is_same<float_traits<double>::uint_type, std::uint64_t>::value));

VX_STATIC_CHECK(float_traits<float>::sign_bits == 1u);
VX_STATIC_CHECK(float_traits<float>::total_bits == 32u);
VX_STATIC_CHECK(float_traits<float>::full_mantissa_bits == 24u);
VX_STATIC_CHECK(float_traits<float>::mantissa_bits == 23u);
VX_STATIC_CHECK(float_traits<float>::exponent_bits == 8u);
VX_STATIC_CHECK(float_traits<float>::exponent_bias == 127);
VX_STATIC_CHECK(float_traits<float>::inf_nan_exponent == 0xFFu);
VX_STATIC_CHECK(float_traits<float>::sign_bit_shift == 31u);
VX_STATIC_CHECK(float_traits<float>::exponent_field_shift == 23u);
VX_STATIC_CHECK(float_traits<float>::mantissa_field_shift == 0u);
VX_STATIC_CHECK(float_traits<float>::sign_bit_mask == 0x80000000u);
VX_STATIC_CHECK(float_traits<float>::exponent_field_mask == 0x7F800000u);
VX_STATIC_CHECK(float_traits<float>::mantissa_field_mask == 0x007FFFFFu);
VX_STATIC_CHECK(float_traits<float>::mantissa_with_implicit_bit_mask == 0x00FFFFFFu);
VX_STATIC_CHECK(float_traits<float>::quiet_nan_bit_mask == 0x00400000u);
VX_STATIC_CHECK(!float_traits<float>::has_explicit_leading_bit);

VX_STATIC_CHECK(float_traits<double>::sign_bits == 1u);
VX_STATIC_CHECK(float_traits<double>::total_bits == 64u);
VX_STATIC_CHECK(float_traits<double>::full_mantissa_bits == 53u);
VX_STATIC_CHECK(float_traits<double>::mantissa_bits == 52u);
VX_STATIC_CHECK(float_traits<double>::exponent_bits == 11u);
VX_STATIC_CHECK(float_traits<double>::exponent_bias == 1023);
VX_STATIC_CHECK(float_traits<double>::inf_nan_exponent == 0x7FFu);
VX_STATIC_CHECK(float_traits<double>::sign_bit_shift == 63u);
VX_STATIC_CHECK(float_traits<double>::exponent_field_shift == 52u);
VX_STATIC_CHECK(float_traits<double>::mantissa_field_shift == 0u);
VX_STATIC_CHECK(float_traits<double>::sign_bit_mask == 0x8000000000000000ull);
VX_STATIC_CHECK(float_traits<double>::exponent_field_mask == 0x7FF0000000000000ull);
VX_STATIC_CHECK(float_traits<double>::mantissa_field_mask == 0x000FFFFFFFFFFFFFull);
VX_STATIC_CHECK(float_traits<double>::mantissa_with_implicit_bit_mask == 0x001FFFFFFFFFFFFFull);
VX_STATIC_CHECK(float_traits<double>::quiet_nan_bit_mask == 0x0008000000000000ull);
VX_STATIC_CHECK(!float_traits<double>::has_explicit_leading_bit);

// inherits numeric_limits
VX_STATIC_CHECK((std::is_base_of<std::numeric_limits<float>, float_traits<float>>::value));
VX_STATIC_CHECK((std::is_base_of<std::numeric_limits<double>, float_traits<double>>::value));
VX_STATIC_CHECK((std::is_same<float_traits<float>::base, std::numeric_limits<float>>::value));
VX_STATIC_CHECK(float_traits<float>::digits == 24);
VX_STATIC_CHECK(float_traits<double>::digits == 53);
VX_STATIC_CHECK(float_traits<float>::is_iec559);

// internal consistency, generic over the type
template <typename F>
constexpr int traits_scenario()
{
    using T = float_traits<F>;
    using L = std::numeric_limits<F>;
    using U = typename T::uint_type;

    VX_TEST_CHK(1, T::sign_bits + T::exponent_bits + T::mantissa_bits == T::total_bits);
    VX_TEST_CHK(2, T::total_bits == sizeof(F) * 8);
    VX_TEST_CHK(3, static_cast<U>(T::sign_bit_mask | T::exponent_field_mask | T::mantissa_field_mask) == static_cast<U>(~U(0)));
    VX_TEST_CHK(4, (T::sign_bit_mask & T::exponent_field_mask) == 0);
    VX_TEST_CHK(5, (T::sign_bit_mask & T::mantissa_field_mask) == 0);
    VX_TEST_CHK(6, (T::exponent_field_mask & T::mantissa_field_mask) == 0);
    VX_TEST_CHK(7, (T::exponent_field_mask >> T::exponent_field_shift) == T::inf_nan_exponent);
    VX_TEST_CHK(8, T::quiet_nan_bit_mask == ((T::mantissa_field_mask >> 1) + 1));
    VX_TEST_CHK(9, (T::quiet_nan_bit_mask & T::mantissa_field_mask) == T::quiet_nan_bit_mask);
    VX_TEST_CHK(10, T::mantissa_with_implicit_bit_mask == static_cast<U>((T::mantissa_field_mask << 1) | 1));
    VX_TEST_CHK(11, T::full_mantissa_bits == static_cast<size_t>(L::digits));
    VX_TEST_CHK(12, T::exponent_bias == L::max_exponent - 1);
    VX_TEST_CHK(13, L::min_exponent == 2 - T::exponent_bias);
    VX_TEST_CHK(14, T::sign_bit_shift == T::total_bits - 1);
    return 0;
}

VX_STATIC_CHECK(traits_scenario<float>() == 0);
VX_STATIC_CHECK(traits_scenario<double>() == 0);

//=========================================================================
// float_bits: type properties
//=========================================================================

VX_STATIC_CHECK((std::is_same<float_bits<float>::uint_type, std::uint32_t>::value));
VX_STATIC_CHECK((std::is_same<float_bits<double>::uint_type, std::uint64_t>::value));
VX_STATIC_CHECK((std::is_same<float_bits<float>::traits, float_traits<float>>::value));

VX_STATIC_CHECK(sizeof(float_bits<float>) == sizeof(float));
VX_STATIC_CHECK(sizeof(float_bits<double>) == sizeof(double));
VX_STATIC_CHECK(std::is_standard_layout<float_bits<float>>::value);
VX_STATIC_CHECK(std::is_trivially_copyable<float_bits<float>>::value);
VX_STATIC_CHECK(std::is_trivially_copyable<float_bits<double>>::value);
VX_STATIC_CHECK(std::is_nothrow_default_constructible<float_bits<float>>::value);
VX_STATIC_CHECK((std::is_nothrow_constructible<float_bits<float>, float>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<float_bits<float>, std::uint32_t>::value));

// both converting constructors are explicit
VX_STATIC_CHECK((!std::is_convertible<float, float_bits<float>>::value));
VX_STATIC_CHECK((!std::is_convertible<std::uint32_t, float_bits<float>>::value));
VX_STATIC_CHECK((!std::is_convertible<double, float_bits<double>>::value));
VX_STATIC_CHECK((!std::is_convertible<std::uint64_t, float_bits<double>>::value));

// accessor types
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const float_bits<float>&>().sign()), bool>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const float_bits<float>&>().exponent()), std::uint32_t>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const float_bits<double>&>().mantissa()), std::uint64_t>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const float_bits<float>&>().unbiased_exponent()), int>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const float_bits<float>&>().true_exponent()), int>::value));
VX_STATIC_CHECK(noexcept(std::declval<const float_bits<float>&>().is_nan()));
VX_STATIC_CHECK(noexcept(std::declval<const float_bits<float>&>().true_exponent()));

// default construction is constexpr and zero
constexpr float_bits<float> k_default_f{};
constexpr float_bits<double> k_default_d{};
VX_STATIC_CHECK(k_default_f.bits == 0 && k_default_f.is_zero() && !k_default_f.sign());
VX_STATIC_CHECK(k_default_d.bits == 0 && k_default_d.is_zero() && !k_default_d.sign());

//=========================================================================
// float_bits: constexpr scenarios (built from bit patterns)
//=========================================================================

template <typename F>
constexpr int pattern_scenario()
{
    using R = ref<F>;
    using U = typename R::U;
    const U maxexp = R::infexp() - 1;
    const U bias = static_cast<U>(R::bias());

    VX_TEST_CHK(1, matches<F>(mk<F>(R::make(false, 0, 0)), 0, false));
    VX_TEST_CHK(2, matches<F>(mk<F>(R::make(true, 0, 0)), 0, true));
    VX_TEST_CHK(3, matches<F>(mk<F>(R::make(false, 0, 1)), 1, false));
    VX_TEST_CHK(4, matches<F>(mk<F>(R::make(false, 0, R::mantmask())), 1, false));
    VX_TEST_CHK(5, matches<F>(mk<F>(R::make(false, 0, R::qbit())), 1, false)); // quiet bit alone is not a nan
    VX_TEST_CHK(6, matches<F>(mk<F>(R::make(true, 0, 1)), 1, true));
    VX_TEST_CHK(7, matches<F>(mk<F>(R::make(false, 1, 0)), 2, false));
    VX_TEST_CHK(8, matches<F>(mk<F>(R::make(false, bias, 0)), 2, false));
    VX_TEST_CHK(9, matches<F>(mk<F>(R::make(false, maxexp, R::mantmask())), 2, false));
    VX_TEST_CHK(10, matches<F>(mk<F>(R::make(true, bias, 0)), 2, true));
    VX_TEST_CHK(11, matches<F>(mk<F>(R::make(false, R::infexp(), 0)), 3, false));
    VX_TEST_CHK(12, matches<F>(mk<F>(R::make(true, R::infexp(), 0)), 3, true));
    VX_TEST_CHK(13, matches<F>(mk<F>(R::make(false, R::infexp(), R::qbit())), 4, false));
    VX_TEST_CHK(14, matches<F>(mk<F>(R::make(false, R::infexp(), R::mantmask())), 4, false));
    VX_TEST_CHK(15, matches<F>(mk<F>(R::make(true, R::infexp(), R::qbit())), 4, true));
    VX_TEST_CHK(16, matches<F>(mk<F>(R::make(false, R::infexp(), 1)), 5, false));
    VX_TEST_CHK(17, matches<F>(mk<F>(R::make(false, R::infexp(), R::qbit() - 1)), 5, false));
    VX_TEST_CHK(18, matches<F>(mk<F>(R::make(true, R::infexp(), 1)), 5, true));
    return 0;
}

template <typename F>
constexpr int fields_scenario()
{
    using R = ref<F>;
    using U = typename R::U;
    const int bias = R::bias();
    const U ubias = static_cast<U>(bias);
    const U maxexp = R::infexp() - 1;

    // 1.0: exponent field == bias, unbiased 0
    const float_bits<F> one = mk<F>(R::make(false, ubias, 0));
    VX_TEST_CHK(1, one.exponent() == ubias && one.mantissa() == 0);
    VX_TEST_CHK(2, one.unbiased_exponent() == 0 && one.true_exponent() == 0);

    // 2.0 and 0.5
    VX_TEST_CHK(3, mk<F>(R::make(false, ubias + 1, 0)).unbiased_exponent() == 1);
    VX_TEST_CHK(4, mk<F>(R::make(false, ubias - 1, 0)).unbiased_exponent() == -1);

    // smallest normal
    const float_bits<F> minn = mk<F>(R::make(false, 1, 0));
    VX_TEST_CHK(5, minn.exponent() == 1);
    VX_TEST_CHK(6, minn.unbiased_exponent() == 1 - bias && minn.true_exponent() == 1 - bias);

    // largest normal
    const float_bits<F> maxn = mk<F>(R::make(false, maxexp, R::mantmask()));
    VX_TEST_CHK(7, maxn.exponent() == maxexp && maxn.mantissa() == R::mantmask());
    VX_TEST_CHK(8, maxn.unbiased_exponent() == bias && maxn.true_exponent() == bias);

    // subnormals use the minimum normal exponent for scaling
    const float_bits<F> sub = mk<F>(R::make(false, 0, 1));
    VX_TEST_CHK(9, sub.exponent() == 0 && sub.mantissa() == 1);
    VX_TEST_CHK(10, sub.unbiased_exponent() == -bias);
    VX_TEST_CHK(11, sub.true_exponent() == 1 - bias);
    VX_TEST_CHK(12, mk<F>(R::make(false, 0, R::mantmask())).true_exponent() == 1 - bias);

    // zero is not subnormal, so true_exponent() == unbiased (-bias), not 1 - bias.
    // Pinned as current behavior; see the notes.
    const float_bits<F> zero = mk<F>(R::make(false, 0, 0));
    VX_TEST_CHK(13, zero.exponent() == 0 && zero.mantissa() == 0);
    VX_TEST_CHK(14, zero.unbiased_exponent() == -bias && zero.true_exponent() == -bias);

    // inf / nan
    const float_bits<F> inf = mk<F>(R::make(false, R::infexp(), 0));
    VX_TEST_CHK(15, inf.exponent() == R::infexp() && inf.mantissa() == 0);
    VX_TEST_CHK(16, inf.unbiased_exponent() == bias + 1);
    VX_TEST_CHK(17, mk<F>(R::make(false, R::infexp(), 1)).mantissa() == 1);
    VX_TEST_CHK(18, mk<F>(R::make(false, R::infexp(), R::qbit())).mantissa() == R::qbit());

    // the sign leaves exponent and mantissa alone, and each field is independent
    const float_bits<F> neg = mk<F>(R::make(true, 5, 7));
    VX_TEST_CHK(19, neg.sign() && neg.exponent() == 5 && neg.mantissa() == 7);
    VX_TEST_CHK(20, neg.bits == R::make(true, 5, 7));
    const float_bits<F> pos = mk<F>(R::make(false, 5, 7));
    VX_TEST_CHK(21, !pos.sign() && pos.exponent() == 5 && pos.mantissa() == 7);
    VX_TEST_CHK(22, mk<F>(R::make(false, 0x2A, 0)).mantissa() == 0);
    VX_TEST_CHK(23, mk<F>(R::make(false, 0, R::mantmask())).exponent() == 0);
    VX_TEST_CHK(24, mk<F>(R::make(true, 0, 0)).bits == R::sign());
    return 0;
}

VX_STATIC_CHECK(pattern_scenario<float>() == 0);
VX_STATIC_CHECK(pattern_scenario<double>() == 0);
VX_STATIC_CHECK(fields_scenario<float>() == 0);
VX_STATIC_CHECK(fields_scenario<double>() == 0);

//=========================================================================
// runtime: real values
//=========================================================================

template <typename F>
int limits_scenario()
{
    using R = ref<F>;
    using U = typename R::U;
    using L = std::numeric_limits<F>;
    const U bias = static_cast<U>(R::bias());
    const U maxn = R::make(false, R::infexp() - 1, R::mantmask());

    VX_TEST_CHK(1, float_bits<F>(F(1)).bits == R::make(false, bias, 0));
    VX_TEST_CHK(2, float_bits<F>(F(-1)).bits == R::make(true, bias, 0));
    VX_TEST_CHK(3, float_bits<F>(F(2)).bits == R::make(false, bias + 1, 0));
    VX_TEST_CHK(4, float_bits<F>(F(0.5)).bits == R::make(false, bias - 1, 0));
    VX_TEST_CHK(5, float_bits<F>(F(3)).bits == R::make(false, bias + 1, R::qbit()));

    const F zero = F(0);
    VX_TEST_CHK(6, float_bits<F>(zero).bits == 0);
    VX_TEST_CHK(7, float_bits<F>(-zero).bits == R::sign());

    VX_TEST_CHK(8, float_bits<F>(L::infinity()).bits == R::make(false, R::infexp(), 0));
    VX_TEST_CHK(9, float_bits<F>(-L::infinity()).bits == R::make(true, R::infexp(), 0));
    VX_TEST_CHK(10, float_bits<F>(L::max()).bits == maxn);
    VX_TEST_CHK(11, float_bits<F>(L::lowest()).bits == (R::sign() | maxn));
    VX_TEST_CHK(12, float_bits<F>(L::min()).bits == R::make(false, 1, 0));
    VX_TEST_CHK(13, float_bits<F>(L::denorm_min()).bits == 1);
    VX_TEST_CHK(14, float_bits<F>(L::epsilon()).bits == R::make(false, bias - static_cast<U>(R::mant()), 0));

    const float_bits<F> qnan(L::quiet_NaN());
    VX_TEST_CHK(15, qnan.is_nan() && qnan.is_quiet_nan() && !qnan.is_signaling_nan());
    VX_TEST_CHK(16, !qnan.is_inf() && !qnan.is_finite() && !qnan.is_normal() && !qnan.is_zero());

    VX_TEST_CHK(17, float_bits<F>(L::infinity()).is_inf() && float_bits<F>(L::max()).is_finite());
    VX_TEST_CHK(18, float_bits<F>(L::denorm_min()).is_subnormal());
    VX_TEST_CHK(19, float_bits<F>(L::min()).is_normal());
    VX_TEST_CHK(20, float_bits<F>(-zero).is_zero() && float_bits<F>(-zero).is_negative());
    return 0;
}

//=========================================================================
// runtime: sweep every exponent against the C library
//=========================================================================

template <typename F>
int sweep_scenario()
{
    using R = ref<F>;
    using U = typename R::U;

    const U mantissas[] = { 0, 1, 2, R::qbit() - 1, R::qbit(), R::qbit() + 1, R::mantmask() - 1, R::mantmask() };

    int id = 0;
    U fail_e = 0;
    U fail_m = 0;
    bool fail_neg = false;

    for (int s = 0; s < 2 && id == 0; ++s)
    {
        const bool neg = (s == 1);
        for (U e = 0; e <= R::infexp() && id == 0; ++e)
        {
            for (const U m : mantissas)
            {
                const U bits = R::make(neg, e, m);
                const float_bits<F> fb = mk<F>(bits);

                F x;
                std::memcpy(&x, &bits, sizeof(x));

                const int cls = (e == 0) ? (m == 0 ? 0 : 1)
                    : (e == R::infexp()) ? (m == 0 ? 3 : ((m & R::qbit()) ? 4 : 5))
                                         : 2;

                int fail = 0;
                if (fb.bits != bits)
                    fail = 1;
                else if (fb.sign() != neg)
                    fail = 2;
                else if (fb.exponent() != e)
                    fail = 3;
                else if (fb.mantissa() != m)
                    fail = 4;
                else if (fb.unbiased_exponent() != static_cast<int>(e) - R::bias())
                    fail = 5;
                else if (!matches<F>(fb, cls, neg))
                    fail = 6;
                else
                {
                    const int fc = std::fpclassify(x);
                    const int expected_fc = cls == 0 ? FP_ZERO : cls == 1 ? FP_SUBNORMAL
                        : cls == 2                                        ? FP_NORMAL
                        : cls == 3                                        ? FP_INFINITE
                                                                          : FP_NAN;
                    if (fc != expected_fc)
                        fail = 7;
                    else if (std::signbit(x) != neg)
                        fail = 8;
                    else if (cls == 1 || cls == 2)
                    {
                        // |x| == significand * 2^(true_exponent - mantissa_bits)
                        const U sig = m | (cls == 2 ? (U(1) << R::mant()) : U(0));
                        const double expected = std::ldexp(static_cast<double>(sig), fb.true_exponent() - R::mant());
                        if (static_cast<double>(std::fabs(x)) != expected)
                            fail = 9;
                        else if (cls == 2 && std::ilogb(x) != fb.true_exponent())
                            fail = 10;
                    }

                    // the F constructor agrees with the uint constructor (nan skipped: not
                    // every platform preserves nan payloads when passing floating values)
                    if (fail == 0 && cls <= 3 && float_bits<F>(x).bits != bits)
                        fail = 11;
                }

                if (fail != 0)
                {
                    id = fail;
                    fail_e = e;
                    fail_m = m;
                    fail_neg = neg;
                    break;
                }
            }
        }
    }

    if (id != 0)
    {
        VX_MESSAGE("  sweep<%s> check %d: neg=%d exponent=%llu mantissa=%llu",
            sizeof(F) == 4 ? "float" : "double",
            id,
            fail_neg ? 1 : 0,
            static_cast<unsigned long long>(fail_e),
            static_cast<unsigned long long>(fail_m));
    }
    return id;
}

template <typename F>
int run_limits(const char* name)
{
    const int r = limits_scenario<F>();
    if (r != 0)
    {
        VX_MESSAGE("  limits_scenario<%s> failed at check %d", name, r);
    }
    return r;
}

} // namespace

//=========================================================================
// tests
//=========================================================================

VX_TEST_CASE(float_traits_consistency)
{
    VX_SECTION("float");
    VX_CHECK(traits_scenario<float>() == 0);

    VX_SECTION("double");
    VX_CHECK(traits_scenario<double>() == 0);
}

VX_TEST_CASE(float_bits_patterns)
{
    VX_SECTION("classification, float");
    VX_CHECK(pattern_scenario<float>() == 0);

    VX_SECTION("classification, double");
    VX_CHECK(pattern_scenario<double>() == 0);

    VX_SECTION("fields, float");
    VX_CHECK(fields_scenario<float>() == 0);

    VX_SECTION("fields, double");
    VX_CHECK(fields_scenario<double>() == 0);
}

VX_TEST_CASE(float_bits_real_values)
{
    VX_SECTION("known encodings");
    {
        VX_CHECK(float_bits<float>(1.0f).bits == 0x3F800000u);
        VX_CHECK(float_bits<float>(-2.0f).bits == 0xC0000000u);
        VX_CHECK(float_bits<float>(0.15625f).bits == 0x3E200000u);
        VX_CHECK(float_bits<double>(1.0).bits == 0x3FF0000000000000ull);
        VX_CHECK(float_bits<double>(-2.0).bits == 0xC000000000000000ull);
        VX_CHECK(float_bits<double>(0.15625).bits == 0x3FC4000000000000ull);
    }

    VX_SECTION("float limits");
    VX_CHECK(run_limits<float>("float") == 0);

    VX_SECTION("double limits");
    VX_CHECK(run_limits<double>("double") == 0);

    VX_SECTION("bits is a public, writable member");
    {
        float_bits<float> b;
        VX_CHECK(b.is_zero());

        b.bits = 0x7F800000u;
        VX_CHECK(b.is_inf());

        b.bits = 0xFF800000u;
        VX_CHECK(b.is_inf() && b.sign());

        b.bits = 0x3F800000u;
        VX_CHECK(b.is_normal() && b.true_exponent() == 0);
    }

    VX_SECTION("copy and assignment keep the bits");
    {
        const float_bits<double> a(1.5);
        float_bits<double> b(a);
        VX_CHECK(b.bits == a.bits);

        float_bits<double> c;
        c = a;
        VX_CHECK(c.bits == a.bits);
    }
}

VX_TEST_CASE(float_bits_sweep)
{
    VX_SECTION("float: every exponent, both signs, edge mantissas");
    VX_CHECK(sweep_scenario<float>() == 0);

    VX_SECTION("double: every exponent, both signs, edge mantissas");
    VX_CHECK(sweep_scenario<double>() == 0);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
