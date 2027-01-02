#pragma once

#include "vertex/config/export.hpp"
#include "vertex/os/error_info.hpp"

namespace vx {
namespace os {

/**
 * @brief Retrieve a sequence of random bytes (entropy) using system-specific methods.
 *
 * This function generates a sequence of random bytes using system-based entropy sources,
 * such as `/dev/urandom` on Unix-like systems or the Windows Crypto API on Windows systems.
 * It is commonly used for cryptographic or other applications that require secure random data.
 *
 * @param[out] bytes A pointer to a buffer_type where the random bytes will be stored.
 * @param[in] count The number of random bytes to generate.
 * @return An error if the system could not provide them. The buffer may be partly written then.
 *
 * @note The implementation may vary depending on the operating system, using platform-specific
 * methods to collect entropy.
 */
VX_API success_info get_entropy(uint8_t* bytes, size_t count);

} // namespace os
} // namespace vx
