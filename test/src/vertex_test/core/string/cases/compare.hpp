#pragma once

#include "vertex_test/core/string/cases/test_case_base.hpp"

namespace vx {
namespace test {

struct compare_case
{
    lit a;
    lit b;
    int ordered; // sign of compare(a, b)
    int folded;  // sign of case_compare(a, b)
};

// clang-format off

inline constexpr compare_case compare_cases[] = {
    // empty
    { "", "", 0, 0 },
    { "", "a", -1, -1 },
    { "a", "", 1, 1 },
    // equal
    { "a", "a", 0, 0 },
    { "hello world", "hello world", 0, 0 },
    // first, middle and last character
    { "abc", "xbc", -1, -1 },
    { "abc", "axc", -1, -1 },
    { "abc", "abx", -1, -1 },
    { "abx", "abc", 1, 1 },
    // prefixes sort first
    { "abc", "abcd", -1, -1 },
    { "abcd", "abc", 1, 1 },
    // an early difference beats length
    { "b", "aaaaaaaa", 1, 1 },
    { "aaaaaaaa", "b", -1, -1 },
    // case
    { "a", "A", 1, 0 },
    { "ABC", "abc", -1, 0 },
    { "aBcDeF", "AbCdEf", 1, 0 },
    { "apple", "Banana", 1, -1 },
    { "abc", "ABCD", 1, -1 },
    // characters around the letter ranges are not folded
    { "@", "`", -1, -1 },
    { "[", "{", -1, -1 },
    { "Z", "[", -1, 1 }, // folds to 'z', which is above '['
    { "_", "A", 1, -1 },
    { "1", "2", -1, -1 },
    // embedded nulls are ordinary characters
    { "\0", "", 1, 1 },
    { "\0", "\0", 0, 0 },
    { "\0", "a", -1, -1 },
    { "a\0b", "a\0c", -1, -1 },
    { "a\0b", "a\0b", 0, 0 },
    { "a", "a\0", -1, -1 },
    { "a\0", "a", 1, 1 },
    { "a\0B", "A\0b", 1, 0 },
    { "\0\0\0", "\0\0", 1, 1 },
    { "A\0b", "a\0C", -1, -1 },
    // bytes above 0x7F order as unsigned
    { "\x80", "\x7f", 1, 1 },
    { "\xff", "a", 1, 1 },
    { "a\xff", "a\x01", 1, 1 },
    { "\xc0", "\xe0", -1, -1 }, // not ASCII, so not folded
    // long, differing only at the end
    { "0123456789abcdef0123456789abcdeX", "0123456789abcdef0123456789abcdeY", -1, -1 },
    { "0123456789abcdef0123456789abcdef", "0123456789abcdef0123456789abcdef", 0, 0 },
};

// clang-format on

} // namespace test
} // namespace vx
