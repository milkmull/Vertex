#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/float/float_traits.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/str_access.hpp"
#include "vertex/core/string_convert/_common/convert_helpers.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_floating_point.hpp"
#include "vertex/core/traits/is_integral.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_signed.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace strconv {

namespace detail {

enum : uint32_t
{
    precision_unspecified = static_cast<uint32_t>(-1),

    float_fixed_default_precision = 6,
    float_scientific_default_precision = 6,

    max_float_precision = 1'000'000
};

} // namespace detail

//==============================================================================
// result types
//==============================================================================

enum class to_string_error
{
    none,
    buffer_too_small,
    precision_too_large, // only returned for float,
    allocation_failed
};

struct to_string_result
{
    size_t count;
    to_string_error err;
};

//==============================================================================
// hex
//==============================================================================

template <typename C = char, VX_REQUIRES(traits::is_char<C>::value)>
to_string_result to_hex_string(const void* data, const size_t size, C* buf, const size_t buf_size, const bool uppercase = false) noexcept
{
    const size_t needed = 2 * size;
    if (!buf || buf_size < needed)
    {
        return { 0, to_string_error::buffer_too_small };
    }

    const uint8_t* bytes = static_cast<const uint8_t*>(data);

    for (size_t i = 0; i < needed; ++i)
    {
        const uint8_t byte = bytes[i / 2];
        const uint32_t d = (i & 1) ? byte & 0xF : byte >> 4; // high nibble first
        buf[i] = detail::digit_char<C>(d, uppercase);
    }

    return { needed, to_string_error::none };
}

template <typename S, VX_REQUIRES(traits::is_mutable_string_like<S>::value)>
to_string_result to_hex_string(const void* data, const size_t size, S& out) noexcept
{
    using C = typename S::value_type;
    if (str::try_resize(out, 2 * size) != err::none)
    {
        return { 0, to_string_error::allocation_failed };
    }
    return to_hex_string<C>(data, size, str::mutable_data(out), out.size());
}

//==============================================================================
// integer
//==============================================================================

struct integer_to_string_format_options
{
    int base = 10;
    bool uppercase = false;
    bool force_sign = false;
};

//==============================================================================

template <typename I>
struct integer_buffer_traits
{
    // Number of binary digits required.
    static constexpr size_t max_precision = sizeof(I) * CHAR_BIT;

    // +1 for sign.
    static constexpr size_t buffer_size = max_precision + (traits::is_signed<I>::value ? 1 : 0);
};

//==============================================================================

namespace detail {

// splits an integer into its magnitude and the sign character to write (or 0)
template <typename I>
VX_FORCE_INLINE constexpr uint64_t split_sign(I value, bool force_sign, char& sign) noexcept
{
    uint64_t magnitude = static_cast<uint64_t>(value);
    sign = force_sign ? '+' : 0;

    if constexpr (traits::is_signed<I>::value)
    {
        if (value < 0)
        {
            magnitude = ~magnitude + 1;
            sign = '-';
        }
    }

    return magnitude;
}

// one copy per character type serves every integer type
template <typename C>
VX_NO_INLINE constexpr to_string_result write_base10_core(uint64_t magnitude, char sign, C* buf, const size_t buf_size) noexcept
{
    const size_t needed = static_cast<size_t>(sign != 0) + digit_count10(magnitude);
    if (buf_size < needed)
    {
        return { 0, to_string_error::buffer_too_small };
    }

    write_decimal_backward(buf + needed, magnitude);

    if (sign)
    {
        buf[0] = static_cast<C>(sign);
    }

    return { needed, to_string_error::none };
}

// any base, and the prefix
template <typename C>
VX_NO_INLINE constexpr to_string_result write_integer_core(
    uint64_t magnitude,
    char sign,
    uint32_t base,
    bool uppercase,
    bool prefix,
    C* buf,
    const size_t buf_size) noexcept
{
    VX_ASSERT(2 <= base);
#if defined(VX_STRING_CONVERT_BASE_36_SUPPORT)
    VX_ASSERT(base <= 36);
#else
    VX_ASSERT(base <= 16);
#endif

    size_t digits = 1;
    int shift = 0; // non-zero for a power of two base, which needs no division

    if ((base & (base - 1)) == 0)
    {
        shift = bit::countr_zero_nz(base);
        digits = static_cast<size_t>((width_nz(magnitude | 1) + shift - 1) / shift);
    }
    else
    {
        for (uint64_t v = magnitude; v >= base; v /= base)
        {
            ++digits;
        }
    }

    const size_t prefix_size = !prefix ? 0 : (base == 16 || base == 2) ? 2 : (base == 8 ? 1 : 0);
    const size_t needed = static_cast<size_t>(sign != 0) + prefix_size + digits;
    if (buf_size < needed)
    {
        return { 0, to_string_error::buffer_too_small };
    }

    C* p = buf + needed;

    if (shift)
    {
        for (uint64_t v = magnitude; digits; --digits, v >>= shift)
        {
            *--p = digit_char<C>(static_cast<uint32_t>(v) & (base - 1), uppercase);
        }
    }
    else
    {
        for (uint64_t v = magnitude; digits; --digits, v /= base)
        {
            *--p = digit_char<C>(static_cast<uint32_t>(v % base), uppercase);
        }
    }

    if (sign)
    {
        buf[0] = static_cast<C>(sign);
    }

    if (prefix_size)
    {
        C* const start = buf + (sign != 0);
        start[0] = static_cast<C>('0');

        if (prefix_size == 2) // the octal prefix is only the '0'
        {
            start[1] = cased<C>(base == 16 ? 'x' : 'b', uppercase);
        }
    }

    return { needed, to_string_error::none };
}

} // namespace detail

template <typename I, bool Prefix = false, typename C = char, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_char<C>::value)>
constexpr to_string_result write_integer(I value, C* buf, const size_t buf_size, const integer_to_string_format_options& fmt = {}) noexcept
{
    char sign = 0;
    const uint64_t magnitude = detail::split_sign(value, fmt.force_sign, sign);

    // usually known at compile time, so only the routine needed gets linked
    if (fmt.base == 10 && !Prefix)
    {
        return detail::write_base10_core<C>(magnitude, sign, buf, buf_size);
    }

    return detail::write_integer_core<C>(magnitude, sign, static_cast<uint32_t>(fmt.base), fmt.uppercase, Prefix, buf, buf_size);
}

template <typename I, typename C = char, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_char<C>::value)>
constexpr to_string_result write_integer_base10(I value, C* buf, const size_t buf_size, const bool force_sign = false) noexcept
{
    char sign = 0;
    const uint64_t magnitude = detail::split_sign(value, force_sign, sign);
    return detail::write_base10_core<C>(magnitude, sign, buf, buf_size);
}

//==============================================================================
// float
//==============================================================================

template <typename C = char>
struct float_to_string_format_options
{
    float_format format = float_format::general;
    uint32_t precision = detail::precision_unspecified;

    static_assert(traits::is_char<C>::value, "C must be a character type");
    C decimal_point = static_cast<C>('.');

    bool uppercase = false;
    bool force_sign = false;
    bool force_exp_sign = false;
    bool round = true;
};

//==============================================================================

template <typename F>
struct float_buffer_traits
{
    using traits = float_traits<F>;

    // Smallest subnormal is radix^(min_exponent - digits); the number of
    // fractional decimal digits it needs is digits - min_exponent
    // (min_exponent is negative).
    static constexpr size_t max_precision =
        static_cast<size_t>(traits::digits) -
        static_cast<size_t>(traits::min_exponent);

    // +3 for: sign, the ones-place digit not covered by max_exponent10, and
    // the decimal point.
    static constexpr size_t buffer_size =
        max_precision +
        static_cast<size_t>(traits::max_exponent10) + 3;
};

//==============================================================================
// float writing
//
// A value is m * 2^e2. Up to 17 digits are produced directly from the 128 bit
// powers of 5; anything longer, or too close to a tie to call, generates the
// exact digits with a big integer. Both feed the same text writer.
//==============================================================================

namespace detail {

// text of an infinity or nan
template <typename C>
constexpr size_t write_nonfinite(
    bool negative,
    uint64_t mantissa,
    const float_layout& layout,
    C* buf,
    const size_t buf_size,
    bool uppercase) noexcept
{
    const char* text = "inf";

    if (mantissa)
    {
        text = "nan";

#if defined(VX_STRING_CONVERT_IND_NAN_SUPPORT)

        if (negative && mantissa == layout.quiet_bit())
        {
            text = "nan(ind)";
        }

#endif

#if defined(VX_STRING_CONVERT_SNAN_SUPPORT)

        if (!(mantissa & layout.quiet_bit()))
        {
            text = "nan(snan)";
        }

#endif
    }

    VX_UNUSED(negative);
    VX_UNUSED(layout);

    size_t n = 0;

    for (; text[n]; ++n)
    {
        if (n == buf_size)
        {
            return 0;
        }

        const char c = text[n];
        buf[n] = c >= 'a' ? cased<C>(c, uppercase) : static_cast<C>(c);
    }

    return n;
}

template <typename C>
constexpr size_t write_float_hex(
    uint64_t mantissa,
    int e_field,
    const float_layout& layout,
    C* buf,
    const size_t buf_size,
    const float_to_string_format_options<C>& fmt) noexcept
{
    const int hex_digits = (layout.mantissa_bits + 3) / 4;
    const size_t precision = fmt.precision == precision_unspecified ? static_cast<size_t>(hex_digits) : fmt.precision;

    const int exponent = e_field ? e_field - layout.bias() : (mantissa ? 1 - layout.bias() : 0);
    const uint32_t abs_exponent = static_cast<uint32_t>(exponent < 0 ? -exponent : exponent);
    const char exponent_sign = exponent < 0 ? '-' : (fmt.force_exp_sign ? '+' : 0);

    const size_t exponent_size = 1 + static_cast<size_t>(exponent_sign != 0) + digit_count10(abs_exponent);
    const size_t needed = 1 + static_cast<size_t>(precision > 0) + precision + exponent_size;
    if (buf_size < needed)
    {
        return 0;
    }

    // the leading digit and the fraction as one integer
    uint64_t value = (static_cast<uint64_t>(e_field != 0) << (hex_digits * 4)) | (mantissa << (hex_digits * 4 - layout.mantissa_bits));
    int kept = hex_digits;

    if (precision < static_cast<size_t>(hex_digits))
    {
        kept = static_cast<int>(precision);
        const int dropped = (hex_digits - kept) * 4;
        const uint64_t rest = value & ((uint64_t{ 1 } << dropped) - 1);
        const uint64_t half = uint64_t{ 1 } << (dropped - 1);

        value >>= dropped;
        value += fmt.round && (rest > half || (rest == half && (value & 1)));
    }

    C* p = buf;
    *p++ = static_cast<C>('0' + (value >> (kept * 4)));

    if (precision > 0)
    {
        *p++ = fmt.decimal_point;

        for (int i = kept; i-- > 0;)
        {
            *p++ = digit_char<C>(static_cast<uint32_t>(value >> (i * 4)) & 0xF, fmt.uppercase);
        }

        for (size_t i = static_cast<size_t>(kept); i < precision; ++i)
        {
            *p++ = static_cast<C>('0');
        }
    }

    *p++ = cased<C>('p', fmt.uppercase);

    if (exponent_sign)
    {
        *p = static_cast<C>(exponent_sign);
    }

    write_decimal_backward(buf + needed, abs_exponent);
    return needed;
}

// out = m * 2^e2 * 10^k, rounded to nearest (or down). Needs m != 0 and a result
// below 10^18. Returns false when the approximation can't decide it.
constexpr bool try_scale(uint64_t m, int e2, int k, bool round, uint64_t& out) noexcept
{
    const int lz = bit::countl_zero_nz(m);
    const pow5_approx p = pow5_128(k);
    const uint128_parts h = multiply_high(m << lz, p);

    // number of fraction bits in h, at least 65 given the limit on the result
    const int shift = lz + 63 - p.exponent - e2 - k;

    uint64_t integer = 0;
    uint64_t fraction = 0; // in units of 2^-64

    if (shift < 128)
    {
        integer = h.hi >> (shift - 64);
        fraction = (h.hi << (128 - shift)) | (h.lo >> (shift - 64));
    }
    else if (shift < 192)
    {
        fraction = h.hi >> (shift - 128);
    }

    // far wider than the error of the approximation
    constexpr uint64_t margin = 64;
    constexpr uint64_t half = uint64_t{ 1 } << 63;

    if (round)
    {
        if (fraction - (half - margin) <= 2 * margin)
        {
            return false;
        }

        out = integer + (fraction > half);
    }
    else
    {
        if (fraction + margin <= 2 * margin)
        {
            return false;
        }

        out = integer;
    }

    return true;
}

// Writes the exact digits of m * 2^e2 (m != 0), starting at the first non-zero
// one, until there are max_count of them or the place 10^last has been passed.
// e10 is the place of digits[0], and more is set if anything non-zero follows.
constexpr int exact_digits(uint64_t m, int e2, int max_count, int64_t last, char* digits, int& e10, bool& more) noexcept
{
    int count = 0;
    big_int number{};
    const int fraction_bits = e2 < 0 ? -e2 : 0;
    const uint64_t integer = e2 >= 0 ? m : (fraction_bits < 64 ? m >> fraction_bits : 0);

    // integer part, 9 digits at a time from the right
    number.limbs[0] = static_cast<uint32_t>(integer);
    number.limbs[1] = static_cast<uint32_t>(integer >> 32);
    number.used = 2;
    number.trim();

    if (e2 > 0)
    {
        number.shift_left(e2);
    }

    uint32_t chunks[36] = {};
    int chunk_count = 0;

    while (number.used)
    {
        chunks[chunk_count++] = number.divide(1000000000u);
    }

    for (int i = chunk_count; i-- > 0;)
    {
        const int width = i == chunk_count - 1 ? static_cast<int>(digit_count10(chunks[i])) : 9;

        for (int j = 0; j < width; ++j)
        {
            digits[count + j] = '0';
        }
        write_decimal_backward(digits + count + width, chunks[i]);
        count += width;
    }

    e10 = count - 1;

    // fraction, 9 digits at a time from the left
    const uint64_t fraction = e2 >= 0 ? 0 : (fraction_bits < 64 ? m - (integer << fraction_bits) : m);

    number.limbs[0] = static_cast<uint32_t>(fraction);
    number.limbs[1] = static_cast<uint32_t>(fraction >> 32);
    number.used = 2;
    number.trim();

    int64_t place = -1;

    while (number.used && count < max_count && place >= last)
    {
        number.multiply_add(1000000000u, 0);
        uint32_t chunk = number.take_above(static_cast<uint32_t>(fraction_bits));

        char text[9] = {};
        for (int j = 9; j-- > 0;)
        {
            text[j] = static_cast<char>('0' + chunk % 10);
            chunk /= 10;
        }

        for (int j = 0; j < 9; ++j, --place)
        {
            if (count || text[j] != '0')
            {
                if (!count)
                {
                    e10 = static_cast<int>(place);
                }
                digits[count++] = text[j];
            }
        }
    }

    if (!count)
    {
        e10 = static_cast<int>(last - 1); // everything is below the places asked for
    }

    more = number.used != 0;
    return count;
}

// digits[0, count) with digits[0] in place 10^e10, everything else zero
template <typename C>
constexpr size_t write_digits_as_decimal(
    const char* digits,
    int count,
    int e10,
    bool scientific,
    const size_t precision,
    C* buf,
    const size_t buf_size,
    const float_to_string_format_options<C>& fmt) noexcept
{
    const int int_size = scientific || e10 < 0 ? 1 : e10 + 1;

    const uint32_t abs_exponent = static_cast<uint32_t>(e10 < 0 ? -e10 : e10);
    const char exponent_sign = e10 < 0 ? '-' : (fmt.force_exp_sign ? '+' : 0);
    const size_t exponent_size = scientific ? 1 + static_cast<size_t>(exponent_sign != 0) + digit_count10(abs_exponent) : 0;

    const size_t needed = static_cast<size_t>(int_size) + static_cast<size_t>(precision > 0) + precision + exponent_size;
    if (buf_size < needed)
    {
        return 0;
    }

    // index of the digit that goes in the first position, negative for "0.00..."
    int64_t index = scientific || e10 >= 0 ? 0 : e10;

    C* p = buf;

    for (int i = 0; i < int_size; ++i, ++index)
    {
        *p++ = static_cast<C>(static_cast<uint64_t>(index) < static_cast<uint64_t>(count) ? digits[index] : '0');
    }

    if (precision > 0)
    {
        *p++ = fmt.decimal_point;

        for (size_t i = 0; i < precision; ++i, ++index)
        {
            *p++ = static_cast<C>(static_cast<uint64_t>(index) < static_cast<uint64_t>(count) ? digits[index] : '0');
        }
    }

    if (scientific)
    {
        *p++ = cased<C>('e', fmt.uppercase);

        if (exponent_sign)
        {
            *p = static_cast<C>(exponent_sign);
        }

        write_decimal_backward(buf + needed, abs_exponent);
    }

    return needed;
}

// any number of digits, through the big integer. Slower, so it is only used when
// the 128 bit path can't be.
template <typename C>
VX_NO_INLINE constexpr size_t write_float_exact(
    uint64_t m,
    int e2,
    bool scientific,
    const size_t precision,
    C* buf,
    const size_t buf_size,
    const float_to_string_format_options<C>& fmt) noexcept
{
    char digits[800] = {};

    const int64_t last = scientific ? -2000 : -static_cast<int64_t>(precision) - 1;
    const int max_count = scientific && precision < 798 ? static_cast<int>(precision) + 2 : 800;

    int e10 = 0;
    bool more = false;
    int count = exact_digits(m, e2, max_count, last, digits, e10, more);

    // number of leading digits that survive
    const int64_t keep = static_cast<int64_t>(precision) + 1 + (scientific ? 0 : e10);

    if (keep < count)
    {
        bool up = false;

        if (fmt.round && keep >= 0)
        {
            const char next = digits[keep];
            up = next > '5';

            if (next == '5')
            {
                for (int64_t i = keep + 1; i < count && !more; ++i)
                {
                    more = digits[i] != '0';
                }

                // exact tie goes to even
                up = more || (keep && (digits[keep - 1] & 1));
            }
        }

        count = keep > 0 ? static_cast<int>(keep) : 0;

        if (up)
        {
            int i = count;
            while (i && digits[i - 1] == '9')
            {
                digits[--i] = '0';
            }

            if (i)
            {
                ++digits[i - 1];
            }
            else
            {
                // 999... became 1000...
                digits[0] = '1';
                count = count ? count : 1;
                ++e10;
            }
        }
    }

    return write_digits_as_decimal(digits, count, e10, scientific, precision, buf, buf_size, fmt);
}

// fixed or scientific
template <typename C>
constexpr size_t write_float_decimal(
    uint64_t m,
    int e2,
    bool scientific,
    C* buf,
    const size_t buf_size,
    const float_to_string_format_options<C>& fmt) noexcept
{
    const size_t precision = fmt.precision == precision_unspecified
        ? (scientific ? float_scientific_default_precision : float_fixed_default_precision)
        : fmt.precision;

    // no buffer this small can work, and bounding precision keeps the math in range
    if (buf_size < precision)
    {
        return 0;
    }

    // integer and fraction digits of the 128 bit path
    char digits[40] = { '0' };
    char* const end = digits + 40;
    const char* first = digits;
    int count = 1;
    int e10 = 0;

    if (m == 0)
    {
        return write_digits_as_decimal(first, count, e10, scientific, precision, buf, buf_size, fmt);
    }

    if (!scientific)
    {
        // the integer part must fit in 64 bits
        if (precision > 17 || e2 > 11)
        {
            return write_float_exact(m, e2, scientific, precision, buf, buf_size, fmt);
        }

        uint64_t integer = e2 >= 0 ? m << e2 : (e2 > -64 ? m >> -e2 : 0);
        const uint64_t fraction = e2 >= 0 ? 0 : (e2 > -64 ? m - (integer << -e2) : m);
        uint64_t scaled = 0;

        if (fraction != 0)
        {
            // ties go to even, which for no fraction digits depends on the integer
            if (!try_scale(fraction, e2, static_cast<int>(precision), fmt.round, scaled))
            {
                return write_float_exact(m, e2, scientific, precision, buf, buf_size, fmt);
            }

            if (scaled == (precision ? pow10_table[precision] : 1))
            {
                ++integer;
                scaled = 0;
            }
        }

        char* p = write_decimal_backward(end, scaled);

        if (integer != 0)
        {
            while (static_cast<size_t>(end - p) < precision)
            {
                *--p = '0';
            }

            // with no fraction digits, the lone '0' of scaled is not wanted
            p = write_decimal_backward(precision ? p : end, integer);
        }

        first = p;
        count = static_cast<int>(end - p);
        e10 = count - 1 - static_cast<int>(precision);
    }
    else
    {
        if (precision > 16)
        {
            return write_float_exact(m, e2, scientific, precision, buf, buf_size, fmt);
        }

        // floor(log10(value)) is estimate or estimate + 1
        const int estimate = ((e2 + width_nz(m) - 1) * 315653) >> 20;
        int k = static_cast<int>(precision) - estimate;
        uint64_t scaled = 0;
        bool ok = try_scale(m, e2, k, fmt.round, scaled);

        if (ok && scaled >= pow10_table[precision + 1])
        {
            --k;
            ok = try_scale(m, e2, k, fmt.round, scaled);
        }

        if (!ok)
        {
            return write_float_exact(m, e2, scientific, precision, buf, buf_size, fmt);
        }

        first = write_decimal_backward(end, scaled);
        count = static_cast<int>(end - first);
        e10 = count - 1 - k;
    }

    return write_digits_as_decimal(first, count, e10, scientific, precision, buf, buf_size, fmt);
}

// one copy per character type serves float and double
template <typename C>
VX_NO_INLINE constexpr to_string_result write_float_core(
    uint64_t bits,
    const float_layout& layout,
    float_format format,
    bool prefix,
    C* buf,
    const size_t buf_size,
    const float_to_string_format_options<C>& fmt) noexcept
{
    const bool negative = (bits & layout.sign_bit()) != 0;
    const uint64_t mantissa = bits & (layout.implicit_bit() - 1);
    const int max_e_field = (1 << layout.exponent_bits) - 1;
    const int e_field = static_cast<int>(bits >> layout.mantissa_bits) & max_e_field;

    const char sign = negative ? '-' : (fmt.force_sign ? '+' : 0);
    size_t n = 0;

    if (buf_size < static_cast<size_t>(sign != 0) + (prefix ? 2 : 0))
    {
        return { 0, to_string_error::buffer_too_small };
    }

    if (sign)
    {
        buf[n++] = static_cast<C>(sign);
    }

    if (prefix)
    {
        buf[n++] = static_cast<C>('0');
        buf[n++] = cased<C>('x', fmt.uppercase);
    }

    size_t body = 0;

    if (e_field == max_e_field)
    {
        body = write_nonfinite(negative, mantissa, layout, buf + n, buf_size - n, fmt.uppercase);
    }
    else
    {
        if (format == float_format::general)
        {
            // scientific for values of about 10^6 and up, or below about 10^-5
            const int e2 = e_field - layout.bias();
            const bool large_or_small = e_field ? (e2 >= 20 || e2 <= -17) : mantissa != 0;
            format = large_or_small ? float_format::scientific : float_format::fixed;
        }

        if (format == float_format::hex)
        {
            body = write_float_hex(mantissa, e_field, layout, buf + n, buf_size - n, fmt);
        }
        else
        {
            const uint64_t m = e_field ? mantissa | layout.implicit_bit() : mantissa;
            const int e2 = (e_field ? e_field : 1) - layout.bias() - layout.mantissa_bits;

            body = write_float_decimal(m, e2, format == float_format::scientific, buf + n, buf_size - n, fmt);
        }
    }

    if (body == 0)
    {
        return { 0, to_string_error::buffer_too_small };
    }

    return { n + body, to_string_error::none };
}

template <typename F, typename C>
VX_FORCE_INLINE constexpr to_string_result write_float_as(
    const F value,
    float_format format,
    bool prefix,
    C* buf,
    const size_t buf_size,
    const float_to_string_format_options<C>& fmt) noexcept
{
    static_assert((!traits::is_same<F, long double>::value), "long double not supported");

    const uint64_t bits = bit::bit_cast<typename float_traits<F>::uint_type>(value);
    return write_float_core<C>(bits, float_layout_of<F>::value, format, prefix, buf, buf_size, fmt);
}

} // namespace detail

//==============================================================================
// general
//==============================================================================

template <typename F, typename C = char, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
constexpr to_string_result write_float_fixed(const F value, C* buf, size_t buf_size, const float_to_string_format_options<C>& fmt = {}) noexcept
{
    return detail::write_float_as(value, float_format::fixed, false, buf, buf_size, fmt);
}

template <typename F, typename C = char, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
constexpr to_string_result write_float_scientific(const F value, C* buf, size_t buf_size, const float_to_string_format_options<C>& fmt = {}) noexcept
{
    return detail::write_float_as(value, float_format::scientific, false, buf, buf_size, fmt);
}

template <typename F, bool Prefix = false, typename C = char, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
constexpr to_string_result write_float_hex(const F value, C* buf, size_t buf_size, const float_to_string_format_options<C>& fmt = {}) noexcept
{
    return detail::write_float_as(value, float_format::hex, Prefix, buf, buf_size, fmt);
}

template <typename F, bool Prefix = false, typename C = char, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
constexpr to_string_result write_float(const F value, C* buf, size_t buf_size, const float_to_string_format_options<C>& fmt = {}) noexcept
{
    if (fmt.precision != detail::precision_unspecified && fmt.precision > detail::max_float_precision)
    {
        return { 0, to_string_error::precision_too_large };
    }

    return detail::write_float_as(value, fmt.format, Prefix, buf, buf_size, fmt);
}

//==============================================================================
// to string
//==============================================================================

template <typename I, typename C, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_char<C>::value)>
constexpr to_string_result to_string(I value, C* buf, size_t buf_size, const integer_to_string_format_options& fmt = {}) noexcept
{
    return write_integer(value, buf, buf_size, fmt);
}

template <typename I, typename S, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_mutable_string_like<S>::value)>
to_string_result to_string(I value, S& out, const integer_to_string_format_options& fmt = {}) noexcept
{
    using C = typename S::value_type;

    C buf[65] = {}; // 64 binary digits and a sign
    const size_t count = write_integer(value, buf, 65, fmt).count;

    if (str::try_resize(out, count) != err::none)
    {
        return { 0, to_string_error::allocation_failed };
    }

    for (size_t i = 0; i < count; ++i)
    {
        out[i] = buf[i];
    }

    return { count, to_string_error::none };
}

//==============================================================================

template <typename F, typename C, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
constexpr to_string_result to_string(F value, C* buf, size_t buf_size, const float_to_string_format_options<C>& fmt = {}) noexcept
{
    return write_float(value, buf, buf_size, fmt);
}

template <typename F, typename S, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_mutable_string_like<S>::value)>
to_string_result to_string(F value, S& out, const float_to_string_format_options<typename S::value_type>& fmt = {}) noexcept
{
    using C = typename S::value_type;

    size_t buf_size = 24;
    if (str::try_resize(out, buf_size) != err::none)
    {
        return { 0, to_string_error::allocation_failed };
    }

    to_string_result res = to_string<F, C>(value, str::mutable_data(out), buf_size, fmt);
    if (res.err == to_string_error::precision_too_large)
    {
        return res;
    }

    while (res.err == to_string_error::buffer_too_small)
    {
        buf_size *= 2;
        if (str::try_resize(out, buf_size) != err::none)
        {
            return { 0, to_string_error::allocation_failed };
        }
        res = to_string<F, C>(value, str::mutable_data(out), buf_size, fmt);
    }

    if (str::try_resize(out, res.count) != err::none)
    {
        return { 0, to_string_error::allocation_failed };
    }
    return res;
}

} // namespace strconv
} // namespace vx
