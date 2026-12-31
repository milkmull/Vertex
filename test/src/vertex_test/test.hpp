#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "vertex/config/attributes.hpp"
#include "vertex/config/platform.hpp"
#include "vertex_test/test_util.hpp"

namespace vx {
namespace test {

// Intrusive list node; lives inside the static registrar, so registration
// never allocates and has no capacity limit.
struct test_case
{
    const char* name;
    void (*func)();
    test_case* next;
    bool failed;
};

class test_runner
{
public:

    static test_runner& instance()
    {
        static test_runner runner; // constant-initialized, no guard needed
        return runner;
    }

    // Appends so tests run in registration order.
    void add_test(test_case& t)
    {
        t.next = nullptr;
        if (m_tail)
        {
            m_tail->next = &t;
        }
        else
        {
            m_head = &t;
        }
        m_tail = &t;
    }

    void record_failure(const char* file, int line, const char* msg)
    {
        ++m_failures;
        std::fprintf(stderr, "%s:%d: error: %s", file, line, msg);
        if (m_section)
        {
            std::fprintf(stderr, "  (section: %s)", m_section);
        }
        std::fputc('\n', stderr);
    }

    // `s` must outlive the test (string literals are fine).
    void set_section(const char* s)
    {
        m_section = s;
    }

    void skip(const char* reason)
    {
        m_skipped = true;
        std::printf("  [SKIP] %s\n", reason);
    }

    // Usage: run(argc, argv) -- supports `--filter <substring>`.
    int run(int argc = 0, char** argv = nullptr)
    {
        const char* filter = nullptr;
        for (int i = 1; i + 1 < argc; ++i)
        {
            if (std::strcmp(argv[i], "--filter") == 0)
            {
                filter = argv[i + 1];
            }
        }

        std::size_t ran = 0, skipped = 0, failed = 0;

        for (test_case* t = m_head; t; t = t->next)
        {
            t->failed = false;
            if (filter && !std::strstr(t->name, filter))
            {
                continue;
            }

            ++ran;
            m_failures = 0;
            m_section = nullptr;
            m_skipped = false;

            std::printf("Running test: %s...\n", t->name);
            std::fflush(stdout);

            t->func();

            const char* status = "[PASS]";
            if (m_skipped)
            {
                ++skipped;
                status = "[SKIP]";
            }
            else if (m_failures)
            {
                ++failed;
                t->failed = true;
                status = "[FAIL]";
            }

            std::printf("  %s %s\n\n", status, t->name);
        }

        if (ran == 0 && filter)
        {
            std::printf("No tests matched filter \"%s\"\n", filter);
        }

        std::printf("Summary: %zu passed, %zu failed, %zu skipped\n", ran - failed - skipped, failed, skipped);

        for (const test_case* t = m_head; t; t = t->next)
        {
            if (t->failed)
            {
                std::printf("  failed: %s\n", t->name); // recap at the bottom
            }
        }

        return failed == 0 ? 0 : 1;
    }

private:

    test_runner() = default;

    test_case* m_head = nullptr;
    test_case* m_tail = nullptr;
    const char* m_section = nullptr;
    int m_failures = 0;
    bool m_skipped = false;
};

namespace detail {

inline void check_failed(const char* file, int line, const char* msg)
{
    test_runner::instance().record_failure(file, line, msg);
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 1, 2)))
#endif
inline void message(const char* fmt, ...)
{
    std::va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
    std::putchar('\n');
    std::fflush(stdout);
}

} // namespace detail

struct registrar
{
    registrar(const char* n, void (*f)()) : node{ n, f, nullptr, false }
    {
        test_runner::instance().add_test(node);
    }

    test_case node;
};

//=============================================================================
// test registration / structure
//=============================================================================

// Works at global or namespace scope.
#define VX_TEST_CASE(name) \
    static void name(); \
    namespace { \
    VX_MAYBE_UNUSED ::vx::test::registrar name##_registrar_(#name, name); \
    } \
    static void name()

#define VX_SECTION(name) \
    do \
    { \
        ::vx::test::test_runner::instance().set_section(name); \
        ::vx::test::detail::message("  [SECTION] %s", name); \
    } while (0)

// e.g. VX_SKIP("platform without char8_t");
// Returns from the enclosing function, so use it directly in the test body.
#define VX_SKIP(msg) \
    do \
    { \
        ::vx::test::test_runner::instance().skip(msg); \
        return; \
    } while (0)

//=============================================================================
// checks
//=============================================================================

// Fatal: records the failure and returns from the enclosing (void) function.
#define VX_CHECK(...) \
    do \
    { \
        if (!(__VA_ARGS__)) \
        { \
            ::vx::test::detail::check_failed(__FILE__, __LINE__, "Check failed: " #__VA_ARGS__); \
            return; \
        } \
    } while (0)

// Non-fatal: records and continues.
#define VX_SOFT_CHECK(...) \
    do \
    { \
        if (!(__VA_ARGS__)) \
            ::vx::test::detail::check_failed(__FILE__, __LINE__, "Check failed: " #__VA_ARGS__); \
    } while (0)

#define VX_STATIC_CHECK(...) static_assert((__VA_ARGS__), "Static check failed: " #__VA_ARGS__)

#define VX_CHECK_ERROR(cond, e) VX_CHECK((cond) == (e))

#define VX_CHECK_EXPECTED_ERROR(cond, e) VX_CHECK((cond).error() == (e))

// Variadic so commas in template arguments don't split macro parameters.
#define VX_EXPECT_ERROR(...) \
    do \
    { \
        ::vx::err::clear(); \
        __VA_ARGS__; \
        VX_CHECK(::vx::err::is_set()); \
    } while (0)

#define VX_EXPECT_ERROR_CODE(e, ...) \
    do \
    { \
        ::vx::err::clear(); \
        __VA_ARGS__; \
        VX_CHECK(::vx::err::is_set()); \
        VX_CHECK(::vx::err::get_code() == (e)); \
    } while (0)

#define VX_EXPECT_NO_ERROR(...) \
    do \
    { \
        ::vx::err::clear(); \
        __VA_ARGS__; \
        VX_CHECK(!::vx::err::is_set()); \
    } while (0)

#define VX_CHECK_AND_EXPECT_ERROR(...)         VX_EXPECT_ERROR(VX_CHECK(__VA_ARGS__))
#define VX_CHECK_AND_EXPECT_ERROR_CODE(e, ...) VX_EXPECT_ERROR_CODE(e, VX_CHECK(__VA_ARGS__))
#define VX_CHECK_AND_EXPECT_NO_ERROR(...)      VX_EXPECT_NO_ERROR(VX_CHECK(__VA_ARGS__))

//=============================================================================
// running / output
//=============================================================================

// VX_RUN_TESTS()           -> run all
// VX_RUN_TESTS(argc, argv) -> supports --filter <substring>
#define VX_RUN_TESTS(...) ::vx::test::test_runner::instance().run(__VA_ARGS__)

// printf-style; the format must be a string literal for VX_WARNING.
#define VX_MESSAGE(...)      ::vx::test::detail::message(__VA_ARGS__)
#define VX_WARNING(...)      VX_MESSAGE("  [WARNING]: " __VA_ARGS__)
#define VX_PRINT_ERRORS(...) ::vx::err::set_hook(::vx::err::print_error_hook)

#define VX_DISABLE_USE_AFTER_MOVE_WARNING() \
    VX_WARNING_PUSH(); \
    VX_WARNING_DISABLE_MSVC(26800)

} // namespace test
} // namespace vx
