#pragma once

#include "vertex/config/export.hpp"
#include "vertex/core/types.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/handle.hpp"

namespace vx {
namespace os {

enum class stream
{
    in = 0,
    out,
    err
};

VX_API native_handle get_stream_handle(stream s);

// Result of a read or write. A transfer only ends early because of an error
// (including eof), so `bytes < size` always comes with a non-none `err`.
struct rw_result
{
    size_t bytes;   // bytes successfully transferred
    error_info err; // error terminating the operation, or none
};

// Transfers data to/from any handle: std streams, files, pipes.
// Loops until `size` bytes are transferred or an error (including eof) ends it.
VX_API rw_result read(native_handle h, uint8_t* data, size_t size);
VX_API rw_result write(native_handle h, const uint8_t* data, size_t size);

//=========================================================================
// standard stream helpers
//=========================================================================

inline rw_result read_in(uint8_t* data, size_t size)
{
    return read(get_stream_handle(stream::in), data, size);
}

inline rw_result write_out(const uint8_t* data, size_t size)
{
    return write(get_stream_handle(stream::out), data, size);
}

inline rw_result write_err(const uint8_t* data, size_t size)
{
    return write(get_stream_handle(stream::err), data, size);
}

} // namespace os
} // namespace vx
