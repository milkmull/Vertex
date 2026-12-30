#include "vertex/os/process.hpp"
#include "vertex/core/assert.hpp"

#include "vertex/core/memory.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {
namespace process {

//=============================================================================
// command line
//=============================================================================

// the limit for CreateProcessW, including the terminator
static constexpr size_t max_command_line = 32767;

// writes what fits, and always counts the size that is needed
struct command_line_writer
{
    wchar_t* data;
    size_t capacity;
    size_t size = 0;

    void append(wchar_t c, size_t count = 1) noexcept
    {
        for (; count != 0; --count, ++size)
        {
            if (size < capacity)
            {
                data[size] = c;
            }
        }
    }

    void append(const wchar_t* text) noexcept
    {
        for (; *text != L'\0'; ++text)
        {
            append(*text);
        }
    }
};

// uses the stack for typical command lines, and allocates for long ones
class command_line_buffer
{
public:

    static constexpr size_t stack_capacity = 1024;

    command_line_buffer() = default;
    command_line_buffer(const command_line_buffer&) = delete;
    command_line_buffer& operator=(const command_line_buffer&) = delete;

    ~command_line_buffer()
    {
        if (m_data != m_stack)
        {
            mem::deallocate(m_data, m_capacity * sizeof(wchar_t));
        }
    }

    // does not keep the contents, and can only grow once
    bool grow(size_t capacity) noexcept
    {
        void* ptr = mem::allocate(capacity * sizeof(wchar_t));
        if (!ptr)
        {
            return false;
        }
        m_data = static_cast<wchar_t*>(ptr);
        m_capacity = capacity;
        return true;
    }

    wchar_t* data() noexcept
    { return m_data; }
    size_t capacity() const noexcept
    { return m_capacity; }

private:

    wchar_t m_stack[stack_capacity];
    wchar_t* m_data = m_stack;
    size_t m_capacity = stack_capacity;
};

// .bat and .cmd files run through cmd.exe, which parses the command line by
// different rules, so the quoting below would allow argument injection.
static bool is_batch_file(const wchar_t* program) noexcept
{
    // Windows ignores trailing dots and spaces in file names
    size_t size = str::length(program);
    while (size != 0 && (program[size - 1] == L'.' || program[size - 1] == L' '))
    {
        --size;
    }

    if (size < 4)
    {
        return false;
    }

    const wchar_t* ext = program + size - 4;
    return ::CompareStringOrdinal(ext, 4, L".bat", 4, TRUE) == CSTR_EQUAL ||
        ::CompareStringOrdinal(ext, 4, L".cmd", 4, TRUE) == CSTR_EQUAL;
}

// Quoting rules used by CommandLineToArgvW and the MSVC runtime
static void append_argument(command_line_writer& out, const wchar_t* arg) noexcept
{
    bool quote = (*arg == L'\0');
    for (const wchar_t* c = arg; *c != L'\0'; ++c)
    {
        quote = quote || *c == L' ' || *c == L'\t' || *c == L'\n' || *c == L'\v' || *c == L'"';
    }

    if (!quote)
    {
        out.append(arg);
        return;
    }

    out.append(L'"');
    size_t backslashes = 0;

    for (; *arg != L'\0'; ++arg)
    {
        if (*arg == L'\\')
        {
            ++backslashes;
            continue;
        }

        // before a quote, double the backslashes and escape the quote
        out.append(L'\\', *arg == L'"' ? backslashes * 2 + 1 : backslashes);
        out.append(*arg);
        backslashes = 0;
    }

    // double the backslashes that precede the closing quote
    out.append(L'\\', backslashes * 2);
    out.append(L'"');
}

static void write_command_line(command_line_writer& out, const native_cstring* args) noexcept
{
    const wchar_t* program = args[0];
    const bool quote = str::find_char(program, L' ') || str::find_char(program, L'\t');

    out.append(L'"', quote ? 1 : 0);
    out.append(program);
    out.append(L'"', quote ? 1 : 0);

    for (size_t i = 1; args[i] != nullptr; ++i)
    {
        out.append(L' ');
        append_argument(out, args[i]);
    }

    out.append(L'\0');
}

static success_info build_command_line(const native_cstring* args, command_line_buffer& buffer) noexcept
{
    const wchar_t* program = args[0];

    // args[0] is parsed without escapes, so it cannot contain quotes
    if (*program == L'\0' || str::find_char(program, L'"') || is_batch_file(program))
    {
        return err::invalid_argument;
    }

    command_line_writer out{ buffer.data(), buffer.capacity() };
    write_command_line(out, args);

    if (out.size > max_command_line)
    {
        return err::size_error;
    }

    if (out.size > buffer.capacity())
    {
        if (!buffer.grow(out.size))
        {
            return err::out_of_memory;
        }

        // write it again, now that all of it fits
        out = command_line_writer{ buffer.data(), buffer.capacity() };
        write_command_line(out, args);
    }

    return success_info{};
}

//=============================================================================
// attribute list
//=============================================================================

// limits inheritance to the given handles
class handle_list
{
public:

    handle_list() = default;
    handle_list(const handle_list&) = delete;
    handle_list& operator=(const handle_list&) = delete;

    ~handle_list()
    {
        if (m_list)
        {
            ::DeleteProcThreadAttributeList(m_list);
        }
    }

    // handles must outlive this object
    bool init(HANDLE* handles, size_t count) noexcept
    {
        // one attribute needs less than this, and the call fails if it does not fit
        SIZE_T size = sizeof(m_storage);
        const auto list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(m_storage);
        if (!::InitializeProcThreadAttributeList(list, 1, 0, &size))
        {
            return false;
        }
        m_list = list;

        return ::UpdateProcThreadAttribute(
                   m_list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                   handles, count * sizeof(HANDLE), nullptr, nullptr) != FALSE;
    }

    LPPROC_THREAD_ATTRIBUTE_LIST get() const noexcept
    {
        return m_list;
    }

private:

    alignas(void*) uint8_t m_storage[128];
    LPPROC_THREAD_ATTRIBUTE_LIST m_list = nullptr;
};

//=============================================================================
// process
//=============================================================================

success_info spawn(process_data& p, const config& cfg)
{
    // p must be empty, and args must name a program
    VX_ASSERT(p.m_pid == 0);
    VX_ASSERT(cfg.args);
    VX_ASSERT(cfg.args[0]);

    command_line_buffer command_line;
    const success_info built = build_command_line(cfg.args, command_line);
    if (!built)
    {
        return built;
    }

    // make an inheritable duplicate of each standard handle
    const native_handle requested[3] = { cfg.stdin_handle, cfg.stdout_handle, cfg.stderr_handle };
    const DWORD std_ids[3] = { STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE };

    handle_guard duplicates[3];
    HANDLE child[3] = {};
    HANDLE inherited[3] = {};
    size_t inherited_count = 0;

    for (int i = 0; i < 3; ++i)
    {
        HANDLE source = requested[i];
        if (source == invalid_handle())
        {
            source = ::GetStdHandle(std_ids[i]);
            if (!is_valid_handle(source))
            {
                continue; // nothing to inherit, e.g. a GUI application
            }
        }

        if (!::DuplicateHandle(::GetCurrentProcess(), source, ::GetCurrentProcess(),
                &child[i], 0, TRUE, DUPLICATE_SAME_ACCESS))
        {
            return fail();
        }

        duplicates[i] = child[i];
        inherited[inherited_count++] = child[i];
    }

    handle_list attributes;
    if (inherited_count != 0 && !attributes.init(inherited, inherited_count))
    {
        return fail();
    }

    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = child[0];
    startup.StartupInfo.hStdOutput = child[1];
    startup.StartupInfo.hStdError = child[2];
    startup.lpAttributeList = attributes.get();

    PROCESS_INFORMATION info{};

    if (!::CreateProcessW(
            nullptr,
            command_line.data(),
            nullptr,
            nullptr,
            inherited_count != 0 ? TRUE : FALSE,
            CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT,
            const_cast<wchar_t*>(cfg.environment),
            cfg.working_directory,
            &startup.StartupInfo,
            &info))
    {
        return fail();
    }

    ::CloseHandle(info.hThread);
    p.m_handle = info.hProcess;
    p.m_pid = static_cast<process_id>(info.dwProcessId);

    return success_info{};
}

wait_result wait(process_data& p, bool block)
{
    VX_ASSERT(p.m_pid != 0);

    switch (::WaitForSingleObject(p.m_handle, block ? INFINITE : 0))
    {
        case WAIT_OBJECT_0:
        {
            return wait_result::exited;
        }
        case WAIT_TIMEOUT:
        {
            return wait_result::running;
        }
        default:
        {
            return wait_result::failed;
        }
    }
}

success_info kill(process_data& p, bool)
{
    VX_ASSERT(p.m_pid != 0);

    // Windows has no graceful equivalent, so force is ignored
    if (!::TerminateProcess(p.m_handle, 1))
    {
        const failure f = fail();

        // terminating a process that already exited is not an error
        if (::WaitForSingleObject(p.m_handle, 0) == WAIT_OBJECT_0)
        {
            return success_info{};
        }

        return f;
    }

    return success_info{};
}

success_info get_exit_code(const process_data& p, int& exit_code)
{
    // checking the wait state first means an exit code of STILL_ACTIVE (259) is not ambiguous
    if (::WaitForSingleObject(p.m_handle, 0) != WAIT_OBJECT_0)
    {
        return err::failed;
    }

    DWORD code = 0;
    if (!::GetExitCodeProcess(p.m_handle, &code))
    {
        return fail();
    }

    exit_code = static_cast<int>(code);
    return success_info{};
}

void close(process_data& p) noexcept
{
    if (is_valid_handle(p.m_handle))
    {
        ::CloseHandle(p.m_handle);
    }
    p = process_data{};
}

//=============================================================================
// this_process
//=============================================================================

namespace this_process {

process_id get_pid() noexcept
{
    return static_cast<process_id>(::GetCurrentProcessId());
}

} // namespace this_process
} // namespace process
} // namespace os
} // namespace vx
