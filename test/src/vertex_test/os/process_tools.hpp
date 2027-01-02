#pragma once

#include "vertex_test/os/tools.hpp"

#include "vertex/os/pipe.hpp"
#include "vertex/os/process.hpp"

#include <cstring>
#include <thread>
#include <vector>

using strings = std::vector<native_string>;

// The config needs pointers, so this keeps what they point to
struct command
{
    strings args;
    vx::os::process::config config;
    std::vector<vx::os::native_cstring> pointers;

    // Runs os_child_process with the arguments
    explicit command(const strings& a) : args(a)
    {
        args.insert(args.begin(), to_native_path(N(VX_TEST_CHILD)));
    }

    const vx::os::process::config& get()
    {
        pointers.clear();
        for (const native_string& arg : args)
        {
            pointers.push_back(arg.c_str());
        }
        pointers.push_back(nullptr);
        config.args = pointers.data();
        return config;
    }
};

struct result
{
    bool started = false;
    vx::os::exit_code code = -1;
    std::string out;
};

// Runs the command until it ends, with the text as its input
inline result run(command& c, const std::string& input = std::string())
{
    result r;
    vx::os::pipe_handles in;
    vx::os::pipe_handles out;
    VX_SOFT_CHECK(vx::os::create_pipe(in) && vx::os::create_pipe(out));
    c.config.stdin_handle = in.read;
    c.config.stdout_handle = out.write;

    vx::os::process::process_data p;
    r.started = static_cast<bool>(vx::os::process::spawn(p, c.get()));
    vx::os::close_handle(in.read);
    vx::os::close_handle(out.write);

    if (r.started)
    {
        std::thread writer([&]
            {
                if (!input.empty())
                {
                    write_all(in.write, input);
                }
                vx::os::close_handle(in.write); });
        r.out = read_all(out.read);
        writer.join();

        VX_SOFT_CHECK(vx::os::process::join(p));
        VX_SOFT_CHECK(vx::os::process::get_exit_code(p, r.code));
        vx::os::process::close(p);
    }
    else
    {
        vx::os::close_handle(in.write);
    }

    vx::os::close_handle(out.read);
    return r;
}

// The strings that the child printed
inline strings split(const std::string& out)
{
    VX_SOFT_CHECK(out.size() % sizeof(vx::os::native_char) == 0);
    native_string all(out.size() / sizeof(vx::os::native_char), 0);
    if (!out.empty())
    {
        std::memcpy(&all[0], out.data(), out.size());
    }

    strings list;
    for (size_t i = 0; i < all.size(); i += list.back().size() + 1)
    {
        list.push_back(all.c_str() + i);
    }
    return list;
}
