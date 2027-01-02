#include "vertex_test/os/tools.hpp"

#include "vertex/os/environment.hpp"

#include <vector>

using namespace vx;
using namespace vx::os;

static const native_cstring name = N("VX_TEST_ENVIRONMENT");

//=============================================================================
// variables
//=============================================================================

VX_TEST_CASE(test_variables)
{
    native_char buffer[16];
    size_t length = 99;

    VX_CHECK(env::get(name, buffer, 16, length) == err::resource_not_found);
    VX_CHECK(length == 0);

    VX_CHECK(env::set(name, N("a=b c")));
    VX_CHECK(env::get(name, buffer, 16, length));
    VX_CHECK(length == 5 && native_string(buffer) == N("a=b c"));

    // replaces
    VX_CHECK(env::set(name, N("xyz")));
    VX_CHECK(env::get(name, buffer, 16, length));
    VX_CHECK(length == 3 && native_string(buffer) == N("xyz"));

    VX_CHECK(env::unset(name));
    VX_CHECK(!env::get(name, buffer, 16, length));
    VX_CHECK(env::unset(name)); // does not have to exist
}

VX_TEST_CASE(test_buffer_size)
{
    native_char buffer[4];
    size_t length = 0;

    VX_CHECK(env::set(name, N("xyz")));
    VX_CHECK(env::get(name, buffer, 4, length) && length == 3);
    VX_CHECK(env::get(name, buffer, 3, length) == err::size_error && length == 3); // no room for the terminator
    VX_CHECK(env::get(name, buffer, 1, length) == err::size_error && length == 3);
    VX_CHECK(env::get(name, nullptr, 0, length) == err::size_error && length == 3);
    VX_CHECK(env::get(name, nullptr, 4, length) == err::invalid_argument);

    // an empty value is not the same as no value
    VX_CHECK(env::set(name, N("")));
    VX_CHECK(env::get(name, buffer, 1, length) && length == 0 && buffer[0] == 0);
    VX_CHECK(env::get(name, nullptr, 0, length) == err::size_error && length == 0);

    VX_CHECK(env::unset(name));
}

VX_TEST_CASE(test_invalid_names)
{
    native_char buffer[4];
    size_t length = 0;

    for (const native_cstring bad : { native_cstring(nullptr), native_cstring(N("")), native_cstring(N("A=B")), native_cstring(N("=A")) })
    {
        VX_CHECK(env::get(bad, buffer, 4, length) == err::invalid_argument);
        VX_CHECK(env::set(bad, N("x")) == err::invalid_argument);
        VX_CHECK(env::unset(bad) == err::invalid_argument);
    }

    VX_CHECK(env::set(name, nullptr) == err::invalid_argument);
}

//=============================================================================
// entries
//=============================================================================

VX_TEST_CASE(test_entries)
{
    VX_CHECK(env::set(name, N("value=2")));

    env::entry_iterator it;
    VX_CHECK(env::open_entries(it));

    int found = 0;
    while (const native_cstring entry = env::next_entry(it))
    {
        size_t name_size = 0;
        const native_cstring value = env::split_entry(entry, name_size);
        VX_CHECK(value != nullptr && name_size != 0);

        if (native_string(entry, name_size) == name)
        {
            ++found;
            VX_CHECK(native_string(value) == N("value=2"));
        }
    }

    VX_CHECK(found == 1);
    VX_CHECK(env::next_entry(it) == nullptr); // stays at the end
    env::close_entries(it);
    VX_CHECK(env::next_entry(it) == nullptr);
    env::close_entries(it); // does nothing
    VX_CHECK(env::unset(name));

    size_t name_size = 99;
    VX_CHECK(env::split_entry(N("no separator"), name_size) == nullptr && name_size == 0);
}

//=============================================================================
// block
//=============================================================================

static std::vector<native_string> get_entries(env::block b)
{
    std::vector<native_string> result;
#if defined(VX_OS_WINDOWS)
    for (; *b != L'\0'; b += result.back().size() + 1)
    {
        result.push_back(b);
    }
#else
    for (; *b != nullptr; ++b)
    {
        result.push_back(*b);
    }
#endif
    return result;
}

// Makes a block in a buffer of exactly the size that it asks for
static std::vector<native_string> make(const std::vector<native_cstring>& entries)
{
    std::vector<native_cstring> list = entries;
    list.push_back(nullptr);

    size_t size = 0;
    env::block block = nullptr;
    VX_SOFT_CHECK(env::make_block(list.data(), nullptr, 0, size, block) == err::size_error);
    VX_SOFT_CHECK(size != 0 && block == nullptr);

    std::vector<void*> buffer(size / sizeof(void*) + 1);
    size_t again = 0;
    VX_SOFT_CHECK(env::make_block(list.data(), buffer.data(), size - 1, again, block) == err::size_error && again == size);

    const bool made = static_cast<bool>(env::make_block(list.data(), buffer.data(), size, again, block));
    VX_SOFT_CHECK(made && again == size);
    return made ? get_entries(block) : std::vector<native_string>{};
}

VX_TEST_CASE(test_block)
{
    using list = std::vector<native_string>;

    VX_CHECK(make({}).empty());
    VX_CHECK((make({ N("A=1") }) == list{ N("A=1") }));
    VX_CHECK((make({ N("A=1"), N("B="), N("C=x=y") }) == list{ N("A=1"), N("B="), N("C=x=y") }));

    // the first one wins, and a longer name is a different name
    VX_CHECK((make({ N("A=1"), N("AB=2"), N("A=3"), N("AB=4") }) == list{ N("A=1"), N("AB=2") }));

#if defined(VX_OS_WINDOWS)
    // sorted, and names ignore the case
    VX_CHECK((make({ N("b=1"), N("C=2"), N("a=3"), N("A=4") }) == list{ N("a=3"), N("b=1"), N("C=2") }));
#else
    VX_CHECK((make({ N("b=1"), N("a=2"), N("A=3") }) == list{ N("b=1"), N("a=2"), N("A=3") }));
#endif
}

VX_TEST_CASE(test_block_errors)
{
    alignas(void*) unsigned char buffer[256];
    size_t size = 0;
    env::block block = nullptr;

    const native_cstring no_value[] = { N("A"), nullptr };
    const native_cstring no_name[] = { N("=1"), nullptr };
    const native_cstring good[] = { N("A=1"), nullptr };

    VX_CHECK(env::make_block(no_value, buffer, 256, size, block) == err::invalid_argument);
    VX_CHECK(env::make_block(no_name, buffer, 256, size, block) == err::invalid_argument);
    VX_CHECK(env::make_block(nullptr, buffer, 256, size, block) == err::invalid_argument);
    VX_CHECK(env::make_block(good, nullptr, 256, size, block) == err::invalid_argument);
    VX_CHECK(env::make_block(good, buffer + 1, 255, size, block) == err::invalid_argument); // not aligned
    VX_CHECK(block == nullptr);
}

int main()
{
    return VX_RUN_TESTS();
}
