#pragma once

#include "vertex_test/core/string/cases/test_case_base.hpp"

namespace vx {
namespace test {

struct space_case
{
    lit text;
    lit strip;
    lit lstrip;
    lit rstrip;
};

struct strip_case
{
    lit text;
    lit set;
    lit strip;
    lit lstrip;
    lit rstrip;
};

struct affix_case
{
    lit text;
    lit affix;
    lit without_prefix;
    lit without_suffix;
};

// clang-format off

inline constexpr space_case space_cases[] = {
    { "", "", "", "" },
    { " ", "", "", "" },
    { " \t\n\v\f\r", "", "", "" },
    { "a", "a", "a", "a" },
    { " a", "a", "a", " a" },
    { "a ", "a", "a ", "a" },
    { " a ", "a", "a ", " a" },
    { "\t\n\v\f\rabc\r\f\v\n\t", "abc", "abc\r\f\v\n\t", "\t\n\v\f\rabc" },
    { "  a  b  ", "a  b", "a  b  ", "  a  b" },
    // a null is not whitespace and stops trimming
    { "\0", "\0", "\0", "\0" },
    { " \0 ", "\0", "\0 ", " \0" },
    { "\0 a \0", "\0 a \0", "\0 a \0", "\0 a \0" },
    { " a\0b ", "a\0b", "a\0b ", " a\0b" },
    // other control characters and high bytes are not whitespace
    { "\x01 a \x1f", "\x01 a \x1f", "\x01 a \x1f", "\x01 a \x1f" },
    { "\x08" "a" "\x0e", "\x08" "a" "\x0e", "\x08" "a" "\x0e", "\x08" "a" "\x0e" },
    { "\x85" "a" "\xa0", "\x85" "a" "\xa0", "\x85" "a" "\xa0", "\x85" "a" "\xa0" },
};

inline constexpr strip_case strip_cases[] = {
    // text, set, strip, lstrip, rstrip
    { "", "", "", "", "" },
    { "", "a", "", "", "" },
    { "abc", "", "abc", "abc", "abc" },
    { "a", "a", "", "", "" },
    { "aaaa", "a", "", "", "" },
    { "abc", "a", "bc", "bc", "abc" },
    { "abc", "c", "ab", "abc", "ab" },
    { "abc", "b", "abc", "abc", "abc" },
    { "abc", "cab", "", "", "" },
    { "xxhixx", "x", "hi", "hixx", "xxhi" },
    { "xyxhixyx", "yx", "hi", "hixyx", "xyxhi" },
    { "xhxix", "x", "hxi", "hxix", "xhxi" }, // interior is kept
    { "  x  ", "x", "  x  ", "  x  ", "  x  " }, // spaces are not implied
    { "Xax", "x", "Xa", "Xax", "Xa" },
    { "\0ab\0", "\0", "ab", "ab\0", "\0ab" },
    { "\0ab\0", "a", "\0ab\0", "\0ab\0", "\0ab\0" },
    { "a\0b", "ab", "\0", "\0b", "a\0" },
    { "ab\0ba", "ab", "\0", "\0ba", "ab\0" },
    { "\0\0\0", "\0", "", "", "" },
    { "\xff" "a" "\xff", "\xff", "a", "a" "\xff", "\xff" "a" },
};

inline constexpr affix_case affix_cases[] = {
    // text, affix, trim_prefix, trim_suffix
    { "", "", "", "" },
    { "", "a", "", "" },
    { "abc", "", "abc", "abc" },
    { "abc", "abc", "", "" },
    { "abc", "abcd", "abc", "abc" },
    { "abc", "a", "bc", "abc" },
    { "abc", "c", "abc", "ab" },
    { "abc", "b", "abc", "abc" },
    { "ababab", "ab", "abab", "abab" }, // removed once
    { "aaa", "a", "aa", "aa" },
    { "abc123abc", "abc", "123abc", "abc123" },
    { "abc", "A", "abc", "abc" },
    { "\0ab\0", "\0", "ab\0", "\0ab" },
    { "a\0b", "a\0", "b", "a\0b" },
    { "a\0b", "\0b", "a\0b", "a" },
    { "a\0b", "a\0c", "a\0b", "a\0b" },
    { "abc", "abc\0", "abc", "abc" },
    { "\x80x\x80", "\x80", "x\x80", "\x80x" },
};

// clang-format on

} // namespace test
} // namespace vx
