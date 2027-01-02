#pragma once

namespace vx {
namespace os {

// What a process reports when it ends, both for this process and for a child.
//
// Any value can be used, but stay within [0, 255]: Unix drops the higher bits. Codes from
// 126 up are best avoided, because shells use them to report failures of their own (127 is
// "command not found", and 128 + n is "killed by signal n").
//
// On Windows, a process that crashed reports an NTSTATUS, which is negative here.
using exit_code = int;

constexpr exit_code exit_success = exit_code{ 0 };
constexpr exit_code exit_failure = exit_code{ 1 };

} // namespace os
} // namespace vx
