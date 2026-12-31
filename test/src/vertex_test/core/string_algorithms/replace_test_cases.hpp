#pragma once

#include "vertex_test/core/string_algorithms/test_case_base.hpp"

namespace vx {
namespace test {

struct replace_case
{
    lit text;
    lit from;
    lit to;
    lit expected;
};

// clang-format off

inline constexpr replace_case replace_cases[] = {
    { "", "a", "b", "" },
    { "", "", "", "" },
    { "", "", "x", "x" },
    { "abc", "", "", "abc" },
    { "abc", "", "-", "-a-b-c-" },
    { "abc", "x", "y", "abc" },
    { "abc", "abcd", "y", "abc" },
    { "abc", "abc", "", "" },
    { "abc", "a", "x", "xbc" },
    { "abc", "c", "x", "abx" },
    { "banana", "a", "o", "bonono" },
    { "banana", "a", "", "bnn" },
    { "banana", "a", "aa", "baanaanaa" }, // inserted text is not rescanned
    { "banana", "na", "NANA", "baNANANANA" },
    { "aaaa", "aa", "b", "bb" },
    { "aaaaa", "aa", "b", "bba" }, // left to right
    { "ababa", "aba", "x", "xba" },
    { "xx", "x", "xyx", "xyxxyx" },
    { "a\0b\0c", "\0", " ", "a b c" },
    { "a b c", " ", "\0", "a\0b\0c" },
    { "a\0b\0c", "\0b", "", "a\0c" },
    { "a\0b", "a\0b", "\0\0", "\0\0" },
    { "\0\0", "", "a", "a\0a\0a" },
    { "a\x80\xff", "\x80\xff", "z", "az" },
    { "0123456789012345678901234567890123456789", "0", "", "123456789123456789123456789123456789" },
};

// clang-format on

} // namespace test
} // namespace vx
