#include "vertex/os/process.hpp"
#include "vertex/core/assert.hpp"

#include <errno.h>
#include <fcntl.h>
#include <limits.h> // PATH_MAX
#include <signal.h>
#include <stdlib.h> // getenv
#include <sys/wait.h>
#include <unistd.h>

#if defined(__APPLE__)
    #include <crt_externs.h> // _NSGetEnviron
#else
extern char** environ;
#endif

#include "vertex/base/string/cstring.hpp"
#include "vertex_impl/os/failure.hpp"

namespace vx {
namespace os {
namespace process {

//=============================================================================
// child side
//
// Everything here runs between fork and exec, where only async-signal-safe
// functions are allowed, since another thread may have held a lock at the fork.
//=============================================================================

// tries each PATH entry, only returns (with errno set) on failure
static void exec_program(char* const* argv, char* const* envp, const char* path) noexcept
{
    const char* program = argv[0];

    if (str::find_char(program, '/'))
    {
        ::execve(program, argv, envp);
        return;
    }

    const size_t program_size = str::length(program);
    bool denied = false;
    char candidate[PATH_MAX];

    while (true)
    {
        size_t dir_size = 0;
        while (path[dir_size] != '\0' && path[dir_size] != ':')
        {
            ++dir_size;
        }

        // directory + '/' + program + terminator
        if (dir_size + program_size + 2 <= sizeof(candidate))
        {
            size_t n = 0;
            for (size_t i = 0; i < dir_size; ++i)
            {
                candidate[n++] = path[i];
            }
            if (dir_size != 0) // an empty entry is the current directory
            {
                candidate[n++] = '/';
            }
            for (size_t i = 0; i <= program_size; ++i)
            {
                candidate[n++] = program[i];
            }

            ::execve(candidate, argv, envp);

            if (errno == EACCES)
            {
                denied = true;
            }
            else if (errno != ENOENT && errno != ENOTDIR)
            {
                return;
            }
        }

        if (path[dir_size] == '\0')
        {
            break;
        }
        path += dir_size + 1;
    }

    errno = denied ? EACCES : ENOENT;
}

// returns (with errno set) only if the program could not be started
static void run_child(const config& cfg, char* const* envp, const char* path) noexcept
{
    int handles[3] = { cfg.stdin_handle, cfg.stdout_handle, cfg.stderr_handle };

    // move them above the standard range first, so that assigning one
    // standard stream cannot overwrite the source of another
    for (int i = 0; i < 3; ++i)
    {
        if (handles[i] != invalid_handle())
        {
            handles[i] = ::fcntl(handles[i], F_DUPFD_CLOEXEC, 3);
            if (handles[i] < 0)
            {
                return;
            }
        }
    }

    for (int i = 0; i < 3; ++i)
    {
        // dup2 clears close-on-exec on the new descriptor
        if (handles[i] != invalid_handle() && ::dup2(handles[i], i) < 0)
        {
            return;
        }
    }

    if (cfg.working_directory && ::chdir(cfg.working_directory) != 0)
    {
        return;
    }

    // an ignored signal stays ignored across exec
    ::signal(SIGPIPE, SIG_DFL);

    exec_program(const_cast<char* const*>(cfg.args), envp, path);
}

//=============================================================================
// process
//=============================================================================

// both ends close on exec, and neither is a standard descriptor
static bool create_error_pipe(int (&fds)[2]) noexcept
{
    int raw[2];
    if (::pipe(raw) != 0)
    {
        return false;
    }

    // not atomic, but pipe2 is not available everywhere
    fds[0] = ::fcntl(raw[0], F_DUPFD_CLOEXEC, 3);
    fds[1] = ::fcntl(raw[1], F_DUPFD_CLOEXEC, 3);
    const int error = errno;

    ::close(raw[0]);
    ::close(raw[1]);

    if (fds[0] < 0 || fds[1] < 0)
    {
        if (fds[0] >= 0)
        {
            ::close(fds[0]);
        }
        if (fds[1] >= 0)
        {
            ::close(fds[1]);
        }
        errno = error;
        return false;
    }

    return true;
}

success_info spawn(process_data& p, const config& cfg)
{
    // p must be empty, and args must name a program
    VX_ASSERT(p.m_pid == 0);
    VX_ASSERT(cfg.args);
    VX_ASSERT(cfg.args[0]);

    // look these up before forking
#if defined(__APPLE__)
    char** current = *::_NSGetEnviron();
#else
    char** current = environ;
#endif
    char* const* envp = cfg.environment ? const_cast<char* const*>(cfg.environment) : current;

    const char* path = ::getenv("PATH");
    if (!path)
    {
        path = "/bin:/usr/bin";
    }

    // the child reports errors here, a successful exec just closes it
    int fds[2];
    if (!create_error_pipe(fds))
    {
        return fail();
    }

    const pid_t pid = ::fork();

    if (pid == 0)
    {
        run_child(cfg, envp, path);

        const int error = errno;
        const ssize_t written = ::write(fds[1], &error, sizeof(error));
        static_cast<void>(written);
        ::_exit(127);
    }

    const int fork_error = errno;
    ::close(fds[1]);

    if (pid < 0)
    {
        ::close(fds[0]);
        errno = fork_error;
        return fail();
    }

    int child_error = 0;
    ssize_t count;
    do
    {
        count = ::read(fds[0], &child_error, sizeof(child_error));
    } while (count < 0 && errno == EINTR);

    ::close(fds[0]);

    if (count == static_cast<ssize_t>(sizeof(child_error)))
    {
        while (::waitpid(pid, nullptr, 0) < 0 && errno == EINTR)
        {
        }
        errno = child_error;
        return fail();
    }

    p.m_pid = static_cast<process_id>(pid);
    return success_info{};
}

wait_result wait(process_data& p, bool block)
{
    VX_ASSERT(p.m_pid != 0); // waitpid(0) would reap any child in the group

    if (p.m_reaped)
    {
        return wait_result::exited;
    }

    int status = 0;
    pid_t result;
    do
    {
        result = ::waitpid(static_cast<pid_t>(p.m_pid), &status, block ? 0 : WNOHANG);
    } while (result < 0 && errno == EINTR);

    if (result == 0)
    {
        return wait_result::running;
    }

    if (result < 0)
    {
        return wait_result::failed;
    }

    p.m_reaped = true;
    p.m_exit_code = WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status);
    return wait_result::exited;
}

success_info kill(process_data& p, bool force)
{
    if (p.m_pid == 0)
    {
        return err::invalid_argument;
    }

    // the pid may belong to another process once reaped
    if (p.m_reaped)
    {
        return success_info{};
    }

    if (::kill(static_cast<pid_t>(p.m_pid), force ? SIGKILL : SIGTERM) != 0)
    {
        return fail();
    }

    return success_info{};
}

success_info get_exit_code(const process_data& p, int& exit_code)
{
    // only known once wait has returned exited
    if (!p.m_reaped)
    {
        return err::failed;
    }

    exit_code = p.m_exit_code;
    return success_info{};
}

void close(process_data& p) noexcept
{
    // reap a finished child. One that is still running stays a zombie after it exits.
    if (p.m_pid != 0 && !p.m_reaped)
    {
        wait(p, false);
    }
    p = process_data{};
}

//=============================================================================
// this_process
//=============================================================================

namespace this_process {

process_id get_pid() noexcept
{
    return static_cast<process_id>(::getpid());
}

} // namespace this_process
} // namespace process
} // namespace os
} // namespace vx
