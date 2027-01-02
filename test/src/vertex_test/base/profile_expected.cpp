// What does vx::expected cost? Build in Release.
//
// Compares it with a plain struct that holds the same thing (a union and a flag),
// which is the least it could cost:
//
//     flat  struct { union { T value; E error; }; bool has_value; }
//     vx    vx::expected<T, E>
//
// First a table of sizes and of what is trivial, then the timings. A trivially
// copyable type can be passed in registers and copied with memcpy. One that is not has
// to go through memory and is copied one element at a time.
//
// "copy vector" is slower than flat with libstdc++, which is not about expected: its
// vector only uses memmove if the type also has a trivial default constructor.

#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;

//=============================================================================
// types
//=============================================================================

// both alternatives have to be trivial
template <typename T, typename E>
struct flat
{
    union
    {
        T value;
        E error;
    };
    bool has_value;
};

struct vec4
{
    float x, y, z, w;
};

struct block64
{
    uint64_t v[8];
};

template <typename T, typename E>
struct flat_ops
{
    using type = flat<T, E>;

    static type ok(const T& v)
    {
        type r;
        r.value = v;
        r.has_value = true;
        return r;
    }

    static type fail(const E& e)
    {
        type r;
        r.error = e;
        r.has_value = false;
        return r;
    }

    static bool has_value(const type& r)
    {
        return r.has_value;
    }
    static const T& value(const type& r)
    {
        return r.value;
    }
    static const E& error(const type& r)
    {
        return r.error;
    }
};

template <typename T, typename E>
struct vx_ops
{
    using type = vx::expected<T, E>;

    static type ok(const T& v)
    {
        return type(v);
    }
    static type fail(const E& e)
    {
        return type(vx::unexpected<E>{ e });
    }
    static bool has_value(const type& r)
    {
        return r.has_value();
    }
    static const T& value(const type& r)
    {
        return r.value();
    }
    static const E& error(const type& r)
    {
        return r.error();
    }
};

//=============================================================================
// layout
//=============================================================================

template <typename X>
void layout_row(const char* name, size_t minimum)
{
    std::cout << std::left << std::setw(30) << name << std::right
              << std::setw(6) << sizeof(X) << std::setw(9) << minimum
              << std::setw(10) << (std::is_trivially_destructible<X>::value ? "yes" : "no")
              << std::setw(10) << (std::is_trivially_copy_constructible<X>::value ? "yes" : "no")
              << std::setw(10) << (std::is_trivially_move_constructible<X>::value ? "yes" : "no")
              << std::setw(12) << (std::is_trivially_copyable<X>::value ? "yes" : "no") << '\n';
}

VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4324) // padding added from explicit alignment

// like flat, for types a union can't hold directly
template <typename T, typename E>
struct minimum_layout
{
    union storage
    {
        alignas(T) unsigned char t[sizeof(T)];
        alignas(E) unsigned char e[sizeof(E)];
    } s;
    bool b;
};

VX_WARNING_POP()

void print_layout()
{
    std::cout << '\n'
              << std::left << std::setw(30) << "type" << std::right
              << std::setw(6) << "size" << std::setw(9) << "minimum"
              << std::setw(10) << "destroy" << std::setw(10) << "copy" << std::setw(10) << "move"
              << std::setw(12) << "memcpy-able" << '\n';

    layout_row<vx::expected<bool, vx::error>>("bool, error", sizeof(minimum_layout<bool, vx::error>));
    layout_row<vx::expected<int, vx::error>>("int, error", sizeof(minimum_layout<int, vx::error>));
    layout_row<vx::expected<size_t, vx::error>>("size_t, error", sizeof(minimum_layout<size_t, vx::error>));
    layout_row<vx::expected<int&, vx::error>>("int&, error", sizeof(minimum_layout<int*, vx::error>));
    layout_row<vx::expected<vec4, vx::error>>("vec4, error", sizeof(minimum_layout<vec4, vx::error>));
    layout_row<vx::expected<block64, vx::error>>("block64, error", sizeof(minimum_layout<block64, vx::error>));
    layout_row<vx::expected<std::string, vx::error>>("std::string, error", sizeof(minimum_layout<std::string, vx::error>));
}

//=============================================================================
// work
//=============================================================================

constexpr size_t COUNT = 1024;

template <typename T>
T make_value(size_t i)
{
    T v{};
    reinterpret_cast<unsigned char*>(&v)[0] = static_cast<unsigned char>(i);
    return v;
}

// not inlined, so that the calling convention is part of the measurement

template <typename Ops, typename T, typename E>
VX_NO_INLINE typename Ops::type produce(const T& v, const E& e, bool fail)
{
    if (fail)
    {
        return Ops::fail(e);
    }
    return Ops::ok(v);
}

template <typename Ops>
VX_NO_INLINE bool consume(typename Ops::type r)
{
    return Ops::has_value(r);
}

// passes the result on, like a function that only forwards an error
template <typename Ops, typename T, typename E>
VX_NO_INLINE typename Ops::type forward_result(const T& v, const E& e, bool fail)
{
    typename Ops::type r = produce<Ops>(v, e, fail);
    if (!Ops::has_value(r))
    {
        return Ops::fail(Ops::error(r));
    }
    return Ops::ok(Ops::value(r));
}

template <typename Ops>
VX_NO_INLINE void copy_all(typename Ops::type* to, const typename Ops::type* from)
{
    for (size_t i = 0; i < COUNT; ++i)
    {
        to[i] = from[i];
    }
}

template <typename Ops, typename T, typename E>
struct workload
{
    using type = typename Ops::type;

    std::vector<type> a;
    std::vector<type> b;
    std::vector<T> values;
    E error = static_cast<E>(vx::err::failed);

    // in random order, 1 in 4 is an error
    workload()
    {
        uint64_t s = 0x9E3779B97F4A7C15ull;
        for (size_t i = 0; i < COUNT; ++i)
        {
            s ^= s << 13;
            s ^= s >> 7;
            s ^= s << 17;
            values.push_back(make_value<T>(i));
            a.push_back(s % 4 == 0 ? Ops::fail(error) : Ops::ok(values.back()));
            b.push_back(Ops::ok(values.back()));
        }
    }

    size_t run_produce()
    {
        size_t n = 0;
        for (size_t i = 0; i < COUNT; ++i)
        {
            const type r = produce<Ops>(values[i], error, i % 64 == 0);
            n += Ops::has_value(r);
        }
        return n;
    }

    size_t run_consume()
    {
        size_t n = 0;
        for (size_t i = 0; i < COUNT; ++i)
        {
            n += consume<Ops>(a[i]);
        }
        return n;
    }

    size_t run_forward()
    {
        size_t n = 0;
        for (size_t i = 0; i < COUNT; ++i)
        {
            const type r = forward_result<Ops>(values[i], error, i % 64 == 0);
            n += Ops::has_value(r);
        }
        return n;
    }

    void run_copy()
    {
        copy_all<Ops>(b.data(), a.data());
        do_not_optimize(b);
    }

    size_t run_vector_copy()
    {
        const std::vector<type> c = a;
        do_not_optimize(c);
        return c.size();
    }
};

template <typename T, typename E>
void profile(vx::test::profiler& prof, const std::string& name)
{
    workload<flat_ops<T, E>, T, E> f;
    workload<vx_ops<T, E>, T, E> v;

    const size_t n = 500;

    prof.compare(name + ": return", n, "flat", [&](size_t)
        { return f.run_produce(); }, "vx", [&](size_t)
        { return v.run_produce(); });
    prof.compare(name + ": pass by value", n, "flat", [&](size_t)
        { return f.run_consume(); }, "vx", [&](size_t)
        { return v.run_consume(); });
    prof.compare(name + ": forward", n, "flat", [&](size_t)
        { return f.run_forward(); }, "vx", [&](size_t)
        { return v.run_forward(); });
    prof.compare(name + ": assign array", n, "flat", [&](size_t)
        { f.run_copy(); }, "vx", [&](size_t)
        { v.run_copy(); });
    prof.compare(name + ": copy vector", n, "flat", [&](size_t)
        { return f.run_vector_copy(); }, "vx", [&](size_t)
        { return v.run_vector_copy(); });
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_expected.csv"))
    {
        std::cerr << "could not open profile_expected.csv\n";
        return 1;
    }

    print_layout();

    profile<int, vx::err::code>(prof, "int");
    profile<size_t, vx::err::code>(prof, "size_t");
    profile<vec4, vx::err::code>(prof, "vec4");
    profile<block64, vx::err::code>(prof, "block64");

    prof.summary();
    std::cout << "Each case is 1024 results.\n";
    return 0;
}
