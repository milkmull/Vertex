#pragma once

#include <cfloat> // FLT_EVAL_METHOD

#include "vertex/config/attributes.hpp"
#include "vertex/core/float/float_traits.hpp"
#include "vertex/core/hex.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex/core/string_convert/_common/convert_helpers.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_const.hpp"
#include "vertex/core/traits/is_floating_point.hpp"
#include "vertex/core/traits/is_integral.hpp"
#include "vertex/core/traits/is_signed.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace strconv {

// Text to number, with no allocation and no exceptions.
//
// Parsing reads the longest prefix that forms a number and returns how many
// characters that was, so trailing text is not an error. Integers are only
// written on success. Floats are also written on out_of_range, as infinity or
// zero. Characters are compared at their full width, so wide characters that
// merely share a low byte with a digit are not digits. (from_hex_string is
// different: it decodes bytes, and any bad character is an error.)
//
// Integers: see parse_base10_core and parse_integer_core.
// Floats: see "float parsing" below.
//
// The shared math and tables are in _common/convert_helpers.hpp.

//==============================================================================
// result types
//==============================================================================

enum class from_string_error
{
    none,
    invalid_argument,
    out_of_range,
    buffer_too_small // only returned for hex
};

struct from_string_result
{
    size_t count;
    from_string_error err;
};

//==============================================================================
// hex
//==============================================================================

template <typename C = char, VX_REQUIRES(traits::is_char<C>::value)>
constexpr from_string_result from_hex_string(const C* hex, size_t hex_size, void* buf, size_t buf_size) noexcept
{
    const size_t needed = (hex_size + 1) / 2;
    if (buf_size < needed)
    {
        return { 0, from_string_error::buffer_too_small };
    }

    uint8_t* bytes = static_cast<uint8_t*>(buf);

    size_t i = 0;
    size_t j = 0;

    while (i + 1 < hex_size)
    {
        const int hi = hex::value(hex[i++]);
        const int lo = hex::value(hex[i++]);

        if (hi == hex::invalid_value || lo == hex::invalid_value)
        {
            return { 0, from_string_error::invalid_argument };
        }

        bytes[j++] = static_cast<uint8_t>((hi << 4) | lo);
    }

    // Handle a trailing half-byte
    if (i < hex_size)
    {
        const int lo = hex::value(hex[i]);

        if (lo == hex::invalid_value)
        {
            return { 0, from_string_error::invalid_argument };
        }

        bytes[j++] = static_cast<uint8_t>(lo);
    }

    return { needed, from_string_error::none };
}

//==============================================================================
// integer helpers
//==============================================================================

constexpr unsigned char invalid_digit = 255;

namespace detail {

// Value of c as a digit in some base (0-9, then letters as 10-35), or
// invalid_digit. Works on the whole character, so a wide character can't alias a
// digit. The unsigned subtractions turn "in range" into a single comparison, and
// | 0x20 folds uppercase letters to lowercase.
template <typename C>
constexpr uint32_t digit_value(C c) noexcept
{
    // written as two selects, which compile without branches
    const uint32_t digit = static_cast<uint32_t>(c) - '0';
    const uint32_t letter = (static_cast<uint32_t>(c) | 0x20) - 'a';
    const uint32_t other = letter < 26 ? letter + 10 : invalid_digit;

    return digit < 10 ? digit : other;
}

} // namespace detail

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr unsigned char char_to_digit(C c, int base = 10) noexcept
{
    const uint32_t digit = detail::digit_value(c);
    return digit < static_cast<uint32_t>(base) ? static_cast<unsigned char>(digit) : invalid_digit;
}

//==============================================================================
// integer
//==============================================================================

namespace detail {

// Reads the sign. False if there is a '-' that the type can't take.
template <typename C>
VX_FORCE_INLINE constexpr bool read_sign(const C* s, size_t size, size_t& i, bool is_signed, bool& negative) noexcept
{
    if (size != 0 && (s[0] == C('+') || s[0] == C('-')))
    {
        negative = s[0] == C('-');
        ++i;
    }

    return is_signed || !negative;
}

// Stores the result, unless there were no digits or it doesn't fit. max is the
// largest positive value of the type, and a signed type reaches one further on
// the negative side, hence max + negative. The magnitude is negated as unsigned
// to keep the most negative value well defined.
VX_FORCE_INLINE constexpr from_string_result finish_integer(
    size_t i,
    bool any,
    bool overflow,
    uint64_t result,
    uint64_t max,
    bool negative,
    uint64_t& value) noexcept
{
    if (!any)
    {
        return { 0, from_string_error::invalid_argument };
    }

    // when overflowing, the digits are still consumed so that count is right
    if (overflow || result > max + negative)
    {
        return { i, from_string_error::out_of_range };
    }

    value = negative ? ~result + 1 : result;
    return { i, from_string_error::none };
}

// Base 10, by far the most common case, kept separate from the general routine
// so that it is smaller and faster. One copy per character type serves every
// integer type: the type only matters through max and is_signed.
template <typename C>
VX_NO_INLINE constexpr from_string_result parse_base10_core(
    const C* s,
    size_t size,
    uint64_t max,
    bool is_signed,
    bool allow_sign,
    uint64_t& value) noexcept
{
    size_t i = 0;
    bool negative = false;

    if (allow_sign && !read_sign(s, size, i, is_signed, negative))
    {
        return { 0, from_string_error::invalid_argument };
    }

    const size_t start = i;
    uint64_t result = 0;
    bool overflow = false;

    // 19 digits always fit in 64 bits, so the first loop needs no overflow
    // check. The second one only runs for very long input.
    const size_t safe = size - i < 19 ? size : i + 19;

    for (; i < safe; ++i)
    {
        const uint32_t digit = static_cast<uint32_t>(s[i]) - '0';
        if (digit >= 10)
        {
            break;
        }
        result = result * 10 + digit;
    }

    for (; i < size; ++i)
    {
        const uint32_t digit = static_cast<uint32_t>(s[i]) - '0';
        if (digit >= 10)
        {
            break;
        }
        overflow |= result > (~uint64_t{ 0 } - digit) / 10;
        result = result * 10 + digit;
    }

    return finish_integer(i, i != start, overflow, result, max, negative, value);
}

// any base, and the prefix
template <typename C>
VX_NO_INLINE constexpr from_string_result parse_integer_core(
    const C* s,
    size_t size,
    uint64_t max,
    bool is_signed,
    bool allow_sign,
    bool allow_prefix,
    uint32_t base,
    uint64_t& value) noexcept
{
    VX_ASSERT(2 <= base);
#if defined(VX_STRING_CONVERT_BASE_36_SUPPORT)
    VX_ASSERT(base <= 36);
#else
    VX_ASSERT(base <= 16);
#endif

    size_t i = 0;
    bool negative = false;

    if (allow_sign && !read_sign(s, size, i, is_signed, negative))
    {
        return { 0, from_string_error::invalid_argument };
    }

    if (allow_prefix && size - i >= 2 && s[i] == C('0'))
    {
        const C x = str::ascii::to_lower(s[i + 1]);

        if ((base == 2 && x == C('b')) || (base == 16 && x == C('x')))
        {
            i += 2;
        }
    }

    const size_t start = i;
    constexpr uint64_t uint_max = ~uint64_t{ 0 };
    uint64_t result = 0;
    bool overflow = false;

    // result * base overflows exactly when result > max_before. Use a shift for
    // powers of 2, to avoid the division for the common bases.
    const uint64_t max_before = (base & (base - 1)) == 0 ? uint_max >> bit::countr_zero_nz(base) : uint_max / base;

    for (; i < size; ++i)
    {
        const uint32_t digit = digit_value(s[i]);
        if (digit >= base)
        {
            break;
        }
        overflow |= result > max_before;
        result *= base;
        overflow |= result > uint_max - digit;
        result += digit;
    }

    return finish_integer(i, i != start, overflow, result, max, negative, value);
}

template <typename I, typename C>
VX_FORCE_INLINE constexpr from_string_result parse_integer_as(
    const C* s,
    size_t size,
    I& value,
    uint32_t base,
    bool allow_sign) noexcept
{
    constexpr bool is_signed = traits::is_signed<I>::value;
    // all ones in the width of I, less the sign bit for signed types
    constexpr uint64_t max = ~uint64_t{ 0 } >> (64 - sizeof(I) * CHAR_BIT + (is_signed ? 1 : 0));

    uint64_t result = 0;
    // base is usually known at compile time, so only the routine needed gets linked
    const from_string_result res = base == 10
        ? parse_base10_core<C>(s, size, max, is_signed, allow_sign, result)
        : parse_integer_core<C>(s, size, max, is_signed, allow_sign, false, base, result);

    if (res.err == from_string_error::none)
    {
        value = static_cast<I>(result);
    }

    return res;
}

} // namespace detail

template <typename I, typename C = char, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_char<C>::value)>
constexpr from_string_result parse_integer(const C* s, size_t size, I& value, const int base = 10) noexcept
{
    return detail::parse_integer_as(s, size, value, static_cast<uint32_t>(base), true);
}

template <typename I, bool Sign = true, typename C = char, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_char<C>::value)>
constexpr from_string_result parse_integer_base10(const C* s, size_t size, I& value) noexcept
{
    return detail::parse_integer_as(s, size, value, 10, Sign);
}

//==============================================================================
// float
//==============================================================================

template <typename C = char>
struct float_from_string_format_options
{
    float_format format = float_format::general;

    static_assert(traits::is_char<C>::value, "C must be a character type");
    C decimal_point = static_cast<C>('.');
};

//==============================================================================
// float parsing
//
// The result is always the float nearest to the decimal input (ties to even),
// however many digits there are.
//
// The text is read as w * 10^q, where w holds the first 19 significant digits
// (all that fit in 64 bits). Then, cheapest first:
//
//   1. Short inputs: w and 10^-q are both exact floats, so a single hardware
//      division rounds correctly. (Clinger, "How to Read Floating Point Numbers
//      Accurately", https://scholarsbank.uoregon.edu/xmlui/handle/1794/28887)
//
//   2. Otherwise multiply w by a 128 bit approximation of 5^q and round the top
//      bits (decimal_to_float). This is the Eisel-Lemire method, except that
//      5^q is assembled from two small tables instead of one large one, so the
//      error margin is our own.
//      https://nigeltao.github.io/blog/2020/eisel-lemire.html
//      https://arxiv.org/abs/2101.11408
//
//   3. If the product is too close to half way between two floats to call, or
//      digits past the 19th could change it, compare the entire input with that
//      half way point using big integers (round_exactly).
//
//   parse_float_core -> parse_infinity, parse_nan
//                    -> parse_hex_float ------------------> round_to_float
//                    -> parse_decimal_float -> decimal_to_float -> round_to_float
//                                           -> round_exactly
//==============================================================================

namespace detail {

// like from_string_result, plus the IEEE bits of the value
struct float_parse_result
{
    size_t count;
    from_string_error err;
    uint64_t bits;
};

// true if s1 begins with the first size2 characters of the lowercase word s2
template <typename C>
constexpr bool starts_with_case_insensitive(
    const C* s1,
    const size_t size1,
    const C* s2,
    size_t size2) noexcept
{
    if (size1 < size2)
    {
        return false;
    }

    for (; size2; --size2, ++s1, ++s2)
    {
        // NOTE: *s1 is unchecked input. ascii::to_lower is enough here because
        // s2 holds only lowercase letters, so nothing else can match.
        if (str::ascii::to_lower(*s1) != *s2)
        {
            return false;
        }
    }

    return true;
}

// Accepts "inf" or "infinity". A partial "infin" reads as "inf".
// str + i points at 'i' (case-insensitively)
template <typename C>
constexpr float_parse_result parse_infinity(const C* const str, size_t str_size, uint64_t bits, size_t i) noexcept
{
    constexpr C nfinity[] = { 'n', 'f', 'i', 'n', 'i', 't', 'y' };

    if (!starts_with_case_insensitive(str + i + 1, str_size - i - 1, nfinity, 2))
    {
        // definitely invalid
        return { 0, from_string_error::invalid_argument, 0 };
    }

    // definitely inf
    i += 3;

    if (starts_with_case_insensitive(str + i, str_size - i, nfinity + 2, 5))
    {
        // definitely infinity
        i += 5;
    }

    return { i, from_string_error::none, bits };
}

// a character allowed inside the parentheses of "nan(...)"
template <typename C>
constexpr bool is_nchar(C c) noexcept
{
    if (c == static_cast<C>('_'))
    {
        return true;
    }

    if (static_cast<C>('0') <= c && c <= static_cast<C>('9'))
    {
        return true;
    }

    // NOTE: c is unchecked input. ascii::to_lower is enough here because only
    // letters can land in the range [a, z].
    c = str::ascii::to_lower(c);
    if (static_cast<C>('a') <= c && c <= static_cast<C>('z'))
    {
        return true;
    }

    return false;
}

// Accepts "nan". With IND or SNAN support compiled in, also "nan(chars)";
// without either, or without the closing ')', only "nan" is read.
// str + i points at 'n' (case-insensitively)
template <typename C>
constexpr float_parse_result parse_nan(const C* const str, size_t str_size, const float_layout& layout, bool is_negative, size_t i) noexcept
{
    constexpr C snan[] = { 's', 'n', 'a', 'n' };

    if (!starts_with_case_insensitive(str + i + 1, str_size - i - 1, snan + 2, 2))
    {
        return { 0, from_string_error::invalid_argument, 0 };
    }

    // definitely nan
    i += 3;

    bool is_quiet = true;

    if (i != str_size && str[i] == static_cast<C>('('))
    {
        // possibly nan(n-char-sequence[opt])
        constexpr C ind[] = { 'i', 'n', 'd' };
        VX_UNUSED(ind); // only used with IND or SNAN support

        const size_t seq_begin = i + 1;
        size_t j = seq_begin;

        for (; j != str_size; ++j)
        {
#if defined(VX_STRING_CONVERT_IND_NAN_SUPPORT) || defined(VX_STRING_CONVERT_SNAN_SUPPORT)

            if (str[j] == static_cast<C>(')'))
            {
                // definitely nan(n-char-sequence[opt])
                const size_t seq_len = j - seq_begin;
                i = j + 1;

    #if defined(VX_STRING_CONVERT_IND_NAN_SUPPORT)

                if (seq_len == 3 && starts_with_case_insensitive(str + seq_begin, seq_len, ind, 3))
                {
                    // definitely nan(ind)
                    // The UCRT considers indeterminate NaN to be negative quiet NaN with no payload bits set.
                    // It parses "nan(ind)" and "-nan(ind)" identically.
                    is_negative = true;
                }

    #endif

    #if defined(VX_STRING_CONVERT_SNAN_SUPPORT)

                if (seq_len == 4 && starts_with_case_insensitive(str + seq_begin, seq_len, snan, 4))
                {
                    // definitely nan(snan)
                    is_quiet = false;
                }

    #endif

                break;
            }

#endif

            const C c = str[j];
            if (!is_nchar(c))
            {
                // definitely nan, not nan(n-char-sequence[opt])
                break;
            }
            // else: possibly nan(n-char-sequence[opt]), keep going
        }
    }

    // Intentional behavior difference between the UCRT and this implementation:
    // strtod()/strtof() parse plain "nan" as a quiet NaN with all payload bits set.
    // numeric_limits::quiet_NaN() returns a quiet NaN with no payload bits set.
    // This implementation chooses to be consistent with numeric_limits.
    // a signaling nan needs a non-zero payload
    const uint64_t bits = (is_negative ? layout.sign_bit() : 0) | layout.infinity() | (is_quiet ? layout.quiet_bit() : 1);
    return { i, from_string_error::none, bits };
}

struct rounded_float
{
    uint64_t down;  // truncated
    uint64_t bits;  // rounded to nearest, ties to even
    bool near_half; // the inexact low bits could change the result
};

// Rounds (hi:lo) * 2^(exponent - 127), where the top bit of hi is set, to the
// nearest float. The input may be slightly BELOW the true value (never above).
//
// The top mantissa_bits + 1 bits of hi are the mantissa. The bits below them,
// `rest`, are compared with `half` to round. near_half says that the shortfall
// could carry the true value across (or onto) the half way point, in which case
// the caller must not trust `bits`. For an exact input, lo is just a "there is
// more below" flag and near_half can be ignored.
constexpr rounded_float round_to_float(uint64_t hi, uint64_t lo, int exponent, const float_layout& layout) noexcept
{
    const int min_exponent = 1 - layout.bias();

    if (exponent > layout.bias())
    {
        return { layout.infinity(), layout.infinity(), false };
    }

    // number of bits of hi to drop, more for subnormals, which have a fixed
    // exponent and so lose precision as they get smaller
    int drop = 63 - layout.mantissa_bits;
    if (exponent < min_exponent)
    {
        drop += min_exponent - exponent;
    }

    // how far below the truth hi:lo may be, generously
    constexpr uint64_t near_one = ~uint64_t{ 31 };

    if (drop > 64)
    {
        // below half of the smallest subnormal
        return { 0, 0, drop == 65 && hi == ~uint64_t{ 0 } && lo >= near_one };
    }

    const uint64_t half = uint64_t{ 1 } << (drop - 1);
    const uint64_t mantissa = drop < 64 ? hi >> drop : 0;
    const uint64_t rest = drop < 64 ? hi & ((half << 1) - 1) : hi;

    // Assemble the bits by addition rather than or. The implicit bit of the
    // mantissa adds the last step of the exponent field, and when rounding up
    // overflows the mantissa the carry moves into the exponent, all the way to
    // infinity, with no special cases.
    const int base = (exponent > min_exponent ? exponent : min_exponent) + layout.bias() - 1;
    const uint64_t down = (static_cast<uint64_t>(base) << layout.mantissa_bits) + mantissa;

    const bool up = rest > half || (rest == half && (lo != 0 || (down & 1)));
    const bool near_half = (rest == half && lo == 0) || (rest == half - 1 && lo >= near_one);

    return { down, down + up, near_half };
}

// w * 10^q for w != 0 and q in [-342, 308], approximately, then rounded.
//
// w * 10^q = w * 5^q * 2^q. w is shifted up so its top bit is set, multiplied by
// the 128 bit 5^q, and the powers of 2 from all three are added up. h comes out
// low by less than 10 units of its last bit (4 from pow5_128, doubled by the
// normalizing shift, plus the dropped bits), which round_to_float's margin of
// 31 covers.
constexpr rounded_float decimal_to_float(uint64_t w, int q, const float_layout& layout) noexcept
{
    const int lz = bit::countl_zero_nz(w);
    const pow5_approx p = pow5_128(q);
    uint128_parts h = multiply_high(w << lz, p);
    int exponent = p.exponent + q - lz + 64;

    if (!(h.hi >> 63))
    {
        h.hi = (h.hi << 1) | (h.lo >> 63);
        h.lo <<= 1;
        --exponent;
    }

    return round_to_float(h.hi, h.lo, exponent, layout);
}

// Decides between down and the next value up by comparing every digit of the
// input with the point half way between them. e10 is the place of the first
// non-zero digit. [first, last) holds only digits and the decimal point.
//
// Both sides are made into integers and compared:
//
//     input * 10^q    against    half_way * 2^(k - 1)
//
// Negative powers are moved to the other side as positive ones, the 5s by
// multiplying and the 2s by shifting, so nothing is ever divided.
template <typename C>
VX_NO_INLINE constexpr uint64_t round_exactly(
    const C* first,
    const C* last,
    int e10,
    uint64_t down,
    const float_layout& layout) noexcept
{
    // A half way point between two doubles has at most 768 significant digits,
    // so later digits can only matter by being non-zero. That is recorded by
    // appending a single 1.
    // https://www.exploringbinary.com/maximum-number-of-decimal-digits-in-binary-floating-point-numbers/
    constexpr int max_digits = 768;

    big_int input{};
    uint32_t chunk = 0;
    uint32_t scale = 1;
    int count = 0;
    bool more = false;

    // gather 9 digits at a time, to do one big multiply for each group
    for (; first != last; ++first)
    {
        const uint32_t digit = static_cast<uint32_t>(*first) - '0';

        if (digit >= 10 || (count == 0 && digit == 0)) // the decimal point, or a leading zero
        {
            continue;
        }

        if (count == max_digits)
        {
            more |= digit != 0;
            continue;
        }

        chunk = chunk * 10 + digit;
        scale *= 10;
        ++count;

        if (scale == 1000000000u)
        {
            input.multiply_add(scale, chunk);
            chunk = 0;
            scale = 1;
        }
    }

    if (more)
    {
        chunk = chunk * 10 + 1;
        scale *= 10;
        ++count;
    }

    input.multiply_add(scale, chunk);
    const int q = e10 - count + 1;

    // down is m * 2^k, so the half way point is (2m + 1) * 2^(k - 1)
    const int e_field = static_cast<int>(down >> layout.mantissa_bits);
    const uint64_t m = (down & (layout.implicit_bit() - 1)) | (e_field ? layout.implicit_bit() : 0);
    const int k = (e_field ? e_field : 1) - layout.bias() - layout.mantissa_bits;

    big_int half_way{};
    const uint64_t odd = 2 * m + 1;
    half_way.limbs[0] = static_cast<uint32_t>(odd);
    half_way.limbs[1] = static_cast<uint32_t>(odd >> 32);
    half_way.used = 2;
    half_way.trim();

    // compare input * 10^q with half_way * 2^(k - 1), moving negative powers across
    const int twos = q - (k - 1);

    if (q >= 0)
    {
        input.multiply_pow5(q);
    }
    else
    {
        half_way.multiply_pow5(-q);
    }

    if (twos >= 0)
    {
        input.shift_left(twos);
    }
    else
    {
        half_way.shift_left(-twos);
    }

    const int order = input.compare(half_way);
    return down + (order > 0 || (order == 0 && (down & 1)));
}

// Reads "e+12" (or "p+12" for hex) and adds it to exponent. Leaves i alone
// unless a digit follows, so "1.5e+" stops before the marker.
template <typename C>
constexpr bool parse_exponent(const C* s, size_t size, size_t& i, char marker, int64_t& exponent) noexcept
{
    if (i >= size || str::ascii::to_lower(s[i]) != static_cast<C>(marker))
    {
        return false;
    }

    size_t j = i + 1;
    bool negative = false;

    if (j < size && (s[j] == C('-') || s[j] == C('+')))
    {
        negative = s[j] == C('-');
        ++j;
    }

    const size_t first = j;
    int64_t value = 0;

    for (; j < size; ++j)
    {
        const uint32_t digit = static_cast<uint32_t>(s[j]) - '0';
        if (digit >= 10)
        {
            break;
        }

        // far beyond any representable value, and no risk of overflow
        if (value < 100'000'000'000)
        {
            value = value * 10 + digit;
        }
    }

    if (j == first)
    {
        return false;
    }

    i = j;
    exponent += negative ? -value : value;
    return true;
}

// Hex digits are bits, so no decimal math is needed and the result is exact:
// gather up to 64 bits in w, remember whether anything non-zero was left over
// (more), and round once. exponent is the power of 2 that goes with w.
// s + i points past the sign and any "0x".
template <typename C>
constexpr float_parse_result parse_hex_float(
    const C* s,
    size_t size,
    C decimal_point,
    const float_layout& layout,
    uint64_t sign,
    size_t i) noexcept
{
    uint64_t w = 0;
    int64_t exponent = 0;
    bool more = false;
    bool any = false;
    bool fraction = false;

    for (; i < size; ++i)
    {
        const uint32_t digit = digit_value(s[i]);

        if (digit >= 16)
        {
            if (fraction || s[i] != decimal_point)
            {
                break;
            }
            fraction = true;
            continue;
        }

        any = true;

        if (!(w >> 60)) // room for 4 more bits
        {
            w = w * 16 + digit;
            exponent -= fraction ? 4 : 0;
        }
        else
        {
            more |= digit != 0;
            exponent += fraction ? 0 : 4;
        }
    }

    if (!any)
    {
        return { 0, from_string_error::invalid_argument, 0 };
    }

    parse_exponent(s, size, i, 'p', exponent);

    if (w == 0)
    {
        return { i, from_string_error::none, sign };
    }

    const int lz = bit::countl_zero_nz(w);
    // move to the top bit, as round_to_float expects, then clamp so the exponent
    // fits in an int: anything past the limit is infinity or zero regardless
    exponent += 63 - lz;
    exponent = exponent > 100000 ? 100000 : (exponent < -100000 ? -100000 : exponent);

    const uint64_t bits = round_to_float(w << lz, more, static_cast<int>(exponent), layout).bits;
    const bool out_of_range = bits == 0 || bits == layout.infinity();

    return { i, out_of_range ? from_string_error::out_of_range : from_string_error::none, sign | bits };
}

// Decimal digits with optional point and exponent. s + i points past the sign.
// See "float parsing" above for the stages.
template <typename C>
constexpr float_parse_result parse_decimal_float(
    const C* s,
    size_t size,
    C decimal_point,
    float_format format,
    const float_layout& layout,
    uint64_t sign,
    size_t i) noexcept
{
    uint64_t w = 0;       // the first 19 significant digits
    int w_digits = 0;
    int64_t q = 0;        // value is w * 10^q, plus anything dropped
    bool inexact = false; // something non-zero was dropped
    bool any = false;
    bool fraction = false;

    const size_t start = i;

    // q goes down for each kept digit after the point, and up for each dropped
    // digit before it. Leading zeros don't use up any of the 19.
    for (; i < size; ++i)
    {
        const uint32_t digit = static_cast<uint32_t>(s[i]) - '0';

        if (digit >= 10)
        {
            if (fraction || s[i] != decimal_point)
            {
                break;
            }
            fraction = true;
            continue;
        }

        any = true;

        if (w_digits < 19)
        {
            w = w * 10 + digit;
            w_digits += w != 0;
            q -= fraction;
        }
        else
        {
            inexact |= digit != 0;
            q += !fraction;
        }
    }

    if (!any)
    {
        return { 0, from_string_error::invalid_argument, 0 };
    }

    const size_t end = i;

    // fixed takes no exponent and scientific requires one
    if (format != float_format::fixed &&
        !parse_exponent(s, size, i, 'e', q) &&
        format == float_format::scientific)
    {
        return { 0, from_string_error::invalid_argument, 0 };
    }

    if (w == 0)
    {
        return { i, from_string_error::none, sign };
    }

    uint64_t bits = 0;

    // Short numbers like 12.34: both sides of the division are exact, so one
    // rounded divide gives the answer. The limits keep them exact: w fits in the
    // mantissa, and 10^10 = 2^10 * 5^10 is exact even as a float. This assumes
    // the default rounding mode, round to nearest.
    //
    // It also needs the division to be done at the type's own precision. x87
    // math (32 bit x86 without SSE2) divides at higher precision and rounds a
    // second time on the way out, which gets some doubles wrong.
#if !defined(FLT_EVAL_METHOD) || FLT_EVAL_METHOD == 0
    if (q <= 0 && q >= -10 && !inexact && w <= layout.implicit_bit() * 2)
    {
        bits = layout.mantissa_bits == 23
            ? bit::bit_cast<uint32_t>(static_cast<float>(static_cast<int64_t>(w)) / static_cast<float>(static_cast<int64_t>(pow10_table[-q])))
            : bit::bit_cast<uint64_t>(static_cast<double>(static_cast<int64_t>(w)) / static_cast<double>(static_cast<int64_t>(pow10_table[-q])));
    }
    else
#endif
    if (q > 308) // w >= 1, so this is past the largest double
    {
        bits = layout.infinity();
    }
    else if (q >= -342) // anything lower is zero
    {
        const int e = static_cast<int>(q);
        const rounded_float r = decimal_to_float(w, e, layout);

        // With dropped digits the true value lies between w and w + 1 (times
        // 10^q), so they don't matter if the next w rounds the same.
        const bool exact = r.near_half || (inexact && decimal_to_float(w + 1, e, layout).bits != r.bits);

        bits = exact ? round_exactly(s + start, s + end, e + w_digits - 1, r.down, layout) : r.bits;
    }

    const bool out_of_range = bits == 0 || bits == layout.infinity();
    return { i, out_of_range ? from_string_error::out_of_range : from_string_error::none, sign | bits };
}

// Handles the sign, prefix, "inf" and "nan", then picks hex or decimal. Returns
// the bits of the value described by layout, so that one copy per character type
// serves float and double.
template <typename C>
VX_NO_INLINE constexpr float_parse_result parse_float_core(
    const C* s,
    size_t size,
    C decimal_point,
    float_format format,
    const float_layout& layout,
    bool allow_prefix) noexcept
{
    size_t i = 0;
    bool negative = false;

    if (size != 0 && (s[0] == C('-') || s[0] == C('+')))
    {
        negative = s[0] == C('-');
        ++i;
    }

    if (allow_prefix && size - i >= 2 && s[i] == C('0') && str::ascii::to_lower(s[i + 1]) == C('x'))
    {
        i += 2;
    }

    if (i == size)
    {
        return { 0, from_string_error::invalid_argument, 0 };
    }

    const uint64_t sign = negative ? layout.sign_bit() : 0;
    const C first = str::ascii::to_lower(s[i]);

    if (first == C('i'))
    {
        return parse_infinity(s, size, sign | layout.infinity(), i);
    }
    if (first == C('n'))
    {
        return parse_nan(s, size, layout, negative, i);
    }

    if (format == float_format::hex)
    {
        return parse_hex_float(s, size, decimal_point, layout, sign, i);
    }

    return parse_decimal_float(s, size, decimal_point, format, layout, sign, i);
}

} // namespace detail

template <typename F, bool Prefix = false, typename C = char, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
constexpr from_string_result parse_float(const C* str, size_t str_size, F& value, const float_from_string_format_options<C>& fmt = {}) noexcept
{
    const detail::float_parse_result res = detail::parse_float_core<C>(
        str, str_size, fmt.decimal_point, fmt.format, detail::float_layout_of<F>::value, Prefix);

    // out_of_range still stores the value, which is infinity or zero
    if (res.err != from_string_error::invalid_argument)
    {
        value = bit::bit_cast<F>(static_cast<typename float_traits<F>::uint_type>(res.bits));
    }

    return { res.count, res.err };
}

//==============================================================================
// from string
//==============================================================================

// The integer overloads reject a const output, so a const size or base can't be
// mistaken for one.

template <typename I, typename C, VX_REQUIRES(traits::is_integral<I>::value && !traits::is_const<I>::value && traits::is_char<C>::value)>
from_string_result from_string(const C* s, size_t size, I& out, const int base = 10) noexcept
{
    return parse_integer(s, size, out, base);
}

template <typename I, typename C, VX_REQUIRES(traits::is_integral<I>::value && !traits::is_const<I>::value && traits::is_char<C>::value)>
from_string_result from_string(const C* s, I& out, const int base = 10) noexcept
{
    const size_t size = str::length(s);
    return parse_integer(s, size, out, base);
}

// (s, size, out) and (s, out, base) match equally well when both arguments are
// variables of type size_t and int. This picks (s, size, out). To parse into a
// size_t with a base held in a variable, make the base const.
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
from_string_result from_string(const C* s, size_t& size, int& out) noexcept
{
    return parse_integer(s, size, out);
}

template <typename I, typename S, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_string_like<S>::value)>
from_string_result from_string(const S& s, I& out, const int base = 10) noexcept
{
    return parse_integer(s.data(), s.size(), out, base);
}

//==============================================================================

template <typename F, typename C, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
from_string_result from_string(const C* s, size_t size, F& out, const float_from_string_format_options<C>& fmt = {}) noexcept
{
    return parse_float(s, size, out, fmt);
}

template <typename F, typename C, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_char<C>::value)>
from_string_result from_string(const C* s, F& out, const float_from_string_format_options<C>& fmt = {}) noexcept
{
    const size_t size = str::length(s);
    return parse_float(s, size, out, fmt);
}

template <typename F, typename S, VX_REQUIRES(traits::is_floating_point<F>::value&& traits::is_string_like<S>::value)>
from_string_result from_string(const S& s, F& out, const float_from_string_format_options<typename S::value_type>& fmt = {}) noexcept
{
    return parse_float(s.data(), s.size(), out, fmt);
}

} // namespace strconv
} // namespace vx
