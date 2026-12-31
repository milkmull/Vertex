#pragma once

#include "vertex_test/core/string_algorithms/test_case_base.hpp"

namespace vx {
namespace test {

inline constexpr size_t np = static_cast<size_t>(-1);

struct find_case
{
    lit text;
    lit value;
    size_t off;
    size_t find;  // first match starting at or after off
    size_t rfind; // last match starting at or before off
};

struct set_case
{
    lit text;
    lit set;
    size_t off;
    size_t first_of;
    size_t last_of;
    size_t first_not_of;
    size_t last_not_of;
};

struct count_case
{
    lit text;
    lit value;
    size_t count;
    bool starts;
    bool ends;
};

// clang-format off

inline constexpr find_case find_cases[] = {
    // empty text and value
    { "", "", 0, 0, 0 },
    { "", "", 1, np, 0 },
    { "", "", np, np, 0 },
    { "", "a", 0, np, np },
    // empty value matches at every position up to size
    { "abc", "", 0, 0, 0 },
    { "abc", "", 2, 2, 2 },
    { "abc", "", 3, 3, 3 },
    { "abc", "", 4, np, 3 },
    { "abc", "", np, np, 3 },
    // whole, first, last
    { "abc", "abc", 0, 0, 0 },
    { "abc", "abc", 1, np, 0 },
    { "abc", "a", 0, 0, 0 },
    { "abc", "c", 0, 2, np },
    { "abc", "c", np, np, 2 },
    // longer than the text
    { "abc", "abcd", 0, np, np },
    { "abc", "abcd", np, np, np },
    // repeated matches and offsets on either side of them
    { "abcabcabc", "abc", 0, 0, 0 },
    { "abcabcabc", "abc", 1, 3, 0 },
    { "abcabcabc", "abc", 3, 3, 3 },
    { "abcabcabc", "abc", 5, 6, 3 },
    { "abcabcabc", "abc", 6, 6, 6 },
    { "abcabcabc", "abc", 7, np, 6 },
    { "abcabcabc", "abc", np, np, 6 },
    // overlapping matches and false starts
    { "aaaa", "aa", 1, 1, 1 },
    { "aaaa", "aa", np, np, 2 },
    { "aaab", "aab", 0, 1, np },
    { "ababac", "abac", 0, 2, np },
    { "mississippi", "issip", 0, 4, np },
    { "mississippi", "ss", np, np, 5 },
    // near misses
    { "abcdef", "abd", 0, np, np },
    { "abcdef", "efg", 0, np, np },
    { "Hello", "hello", 0, np, np },
    // embedded nulls
    { "a\0b\0c", "\0", 0, 1, np },
    { "a\0b\0c", "\0", np, np, 3 },
    { "a\0b\0c", "\0c", 0, 3, np },
    { "a\0b\0c", "b\0c", 0, 2, np },
    { "a\0b\0c", "a\0b", 0, 0, 0 },
    { "a\0b\0c", "a\0c", 0, np, np },
    { "\0\0\0", "\0\0", np, np, 1 },
    { "abc", "\0", 0, np, np }, // no implicit terminator
    { "abc", "c\0", 0, np, np },
    // high bytes
    { "a\x80\xff\x80", "\x80", 0, 1, np },
    { "a\x80\xff\x80", "\x80", np, np, 3 },
    { "a\x80\xff\x80", "\xff\x80", 0, 2, np },
};

inline constexpr set_case set_cases[] = {
    // text, set, off, first_of, last_of, first_not_of, last_not_of
    { "", "", 0, np, np, np, np },
    { "", "a", 0, np, np, np, np },
    { "abc", "", 0, np, np, 0, 0 },
    { "abc", "", np, np, np, np, 2 },
    { "abc", "c", 0, 2, np, 0, 0 },
    { "abc", "c", np, np, 2, np, 1 },
    { "abc", "cba", 0, 0, 0, np, np },
    { "abc", "xyz", 0, np, np, 0, 0 },
    { "abc", "xyz", np, np, np, np, 2 },
    { "hello world", "lo", 0, 2, np, 0, 0 },
    { "hello world", "lo", np, np, 9, np, 10 },
    { "hello world", "lo", 5, 7, 4, 5, 5 },
    { "aaaa", "a", 2, 2, 2, np, np },
    { "aaaa", "aaaaaaaa", np, np, 3, np, np },
    { "abc", "a", 3, np, 0, np, 2 },
    { "abc", "a", 99, np, 0, np, 2 },
    // nulls in either argument
    { "a\0b", "\0", 0, 1, np, 0, 0 },
    { "a\0b", "\0", np, np, 1, np, 2 },
    { "a\0b", "ab", 0, 0, 0, 1, np },
    { "\0\0", "\0", np, np, 1, np, np },
    { "ab", "\0", 0, np, np, 0, 0 },
    { "a\0b", "b\0", 0, 1, np, 0, 0 },
    // high bytes
    { "a\x80\xff", "\xff\x80", 0, 1, np, 0, 0 },
    { "a\x80\xff", "\xff\x80", np, np, 2, np, 0 },
};

inline constexpr count_case count_cases[] = {
    // text, value, count, starts_with, ends_with
    { "", "", 0, true, true },
    { "", "a", 0, false, false },
    { "a", "", 0, true, true },
    { "a", "a", 1, true, true },
    { "a", "ab", 0, false, false },
    { "aaaa", "a", 4, true, true },
    { "aaaa", "aa", 2, true, true },  // non-overlapping
    { "aaaaa", "aa", 2, true, true },
    { "ababa", "aba", 1, true, true },
    { "abcabc", "abc", 2, true, true },
    { "abcabc", "ab", 2, true, false },
    { "abcabc", "bc", 2, false, true },
    { "abcabc", "ca", 1, false, false },
    { "abc", "ABC", 0, false, false },
    { "a\0a\0", "\0", 2, false, true },
    { "a\0a\0", "a\0", 2, true, true },
    { "\0\0\0\0", "\0\0", 2, true, true },
    { "abc", "abc\0", 0, false, false },
    { "abc\0", "abc", 1, true, false },
};

// clang-format on

} // namespace test
} // namespace vx
