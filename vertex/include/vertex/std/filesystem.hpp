#pragma once

// Works like std::filesystem. Functions that can fail return an os::success_info or an
// expected<T, os::error_info>, and take any kind of string or path.

#include "vertex/std/filesystem/directory_iterator.hpp"
#include "vertex/std/filesystem/file_status.hpp"
#include "vertex/std/filesystem/operations.hpp"
#include "vertex/std/filesystem/paths.hpp"
