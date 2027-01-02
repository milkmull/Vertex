#include "vertex_test/test.hpp"

#include "vertex/cpu/atomic/_common/extending_cas_based_arithmetic.hpp"
#include "vertex/cpu/atomic/lock_free.hpp"
#include "vertex/cpu/atomic/operations.hpp"
#include "vertex/cpu/pause.hpp"
#include "vertex/std/atomic/atomic.hpp"
#include "vertex/std/atomic/fence.hpp"

#include <chrono>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

using namespace vx;

//=============================================================================
// helpers
//=============================================================================

namespace {

using mo = atomic::memory_order;
using cpu_mo = cpu::atomic::memory_order;

template <typename T>
using atom = atomic::atomic<T>;

template <typename T>
using aref = atomic::atomic_ref<T>;

constexpr int num_threads = 4;
constexpr int iterations = 20000; // must stay even (see the xor tests)

constexpr mo load_orders[] = { mo::relaxed, mo::consume, mo::acquire, mo::seq_cst };
constexpr mo store_orders[] = { mo::relaxed, mo::release, mo::seq_cst };
constexpr mo rmw_orders[] = { mo::relaxed, mo::consume, mo::acquire, mo::release, mo::acq_rel, mo::seq_cst };

constexpr cpu_mo cpu_load_orders[] = { cpu_mo::relaxed, cpu_mo::consume, cpu_mo::acquire, cpu_mo::seq_cst };
constexpr cpu_mo cpu_store_orders[] = { cpu_mo::relaxed, cpu_mo::release, cpu_mo::seq_cst };
constexpr cpu_mo cpu_rmw_orders[] = { cpu_mo::relaxed, cpu_mo::consume, cpu_mo::acquire, cpu_mo::release, cpu_mo::acq_rel, cpu_mo::seq_cst };

// Bitwise comparison, so it works for floats (NaN, -0.0), enums, pointers and structs.
template <typename T>
bool same(const T& a, const T& b) noexcept
{
    return std::memcmp(&a, &b, sizeof(T)) == 0;
}

template <typename T>
bool expect_eq(T got, T expected, const char* what, T a, T b)
{
    if (got == expected)
    {
        return true;
    }

    VX_MESSAGE("  mismatch in %s: a=%s b=%s got=%s expected=%s", what, std::to_string(a).c_str(),
        std::to_string(b).c_str(), std::to_string(got).c_str(), std::to_string(expected).c_str());
    return false;
}

// Reference arithmetic: unsigned math so signed overflow wraps instead of being UB.
template <typename T>
constexpr T ref_add(T a, T b) noexcept
{
    using U = std::make_unsigned_t<T>;
    return static_cast<T>(static_cast<U>(static_cast<U>(a) + static_cast<U>(b)));
}

template <typename T>
constexpr T ref_sub(T a, T b) noexcept
{
    using U = std::make_unsigned_t<T>;
    return static_cast<T>(static_cast<U>(static_cast<U>(a) - static_cast<U>(b)));
}

template <typename T>
constexpr T ref_and(T a, T b) noexcept
{
    return static_cast<T>(a & b);
}

template <typename T>
constexpr T ref_or(T a, T b) noexcept
{
    return static_cast<T>(a | b);
}

template <typename T>
constexpr T ref_xor(T a, T b) noexcept
{
    return static_cast<T>(a ^ b);
}

// Values that hit every interesting boundary for an integer type.
template <typename T>
struct edge_values
{
    static constexpr T lo = std::numeric_limits<T>::min();
    static constexpr T hi = std::numeric_limits<T>::max();
    static constexpr T ones = static_cast<T>(~static_cast<T>(0));

    static constexpr T list[] = {
        static_cast<T>(0),
        static_cast<T>(1),
        static_cast<T>(2),
        static_cast<T>(3),
        static_cast<T>(hi / 2),
        static_cast<T>(hi - 1),
        hi,
        lo,
        static_cast<T>(lo + 1),
        ones,
        static_cast<T>(0x5555555555555555ull),
        static_cast<T>(0xAAAAAAAAAAAAAAAAull),
    };

    static constexpr std::size_t count = sizeof(list) / sizeof(list[0]);
};

//-----------------------------------------------------------------------------
// holders: let the same arithmetic checks run against atomic<T>, atomic_ref<T>
// and the free functions. obj is what the operation is called on, raw() reads
// the underlying value without going through the atomic interface.
//-----------------------------------------------------------------------------

template <typename T>
struct owner_holder
{
    atom<T> obj;

    explicit owner_holder(T v) noexcept
        : obj(v)
    {}

    T raw() const noexcept
    {
        return obj.load();
    }
};

template <typename T>
struct ref_holder
{
    alignas(aref<T>::required_alignment) T storage;
    aref<T> obj;

    explicit ref_holder(T v) noexcept
        : storage(v), obj(storage)
    {}

    ref_holder(const ref_holder&) = delete;
    ref_holder& operator=(const ref_holder&) = delete;

    T raw() const noexcept
    {
        return storage;
    }
};

template <typename T>
struct free_holder
{
    struct adapter
    {
        T* p;

        T load() const noexcept
        {
            return cpu::atomic::load(p);
        }
        T fetch_add(T v) const noexcept
        {
            return cpu::atomic::fetch_add(p, v);
        }
        T fetch_sub(T v) const noexcept
        {
            return cpu::atomic::fetch_sub(p, v);
        }
        T fetch_and(T v) const noexcept
        {
            return cpu::atomic::fetch_and(p, v);
        }
        T fetch_or(T v) const noexcept
        {
            return cpu::atomic::fetch_or(p, v);
        }
        T fetch_xor(T v) const noexcept
        {
            return cpu::atomic::fetch_xor(p, v);
        }
    };

    alignas(8) T storage;
    adapter obj;

    explicit free_holder(T v) noexcept
        : storage(v), obj{ &storage }
    {}

    free_holder(const free_holder&) = delete;
    free_holder& operator=(const free_holder&) = delete;

    T raw() const noexcept
    {
        return storage;
    }
};

// fetch_xxx(a, b) must return a and leave ref(a, b) behind, for every pair of edge values.
template <typename T, template <typename> class Holder, typename Fetch, typename Ref>
bool check_fetch(const char* name, Fetch fetch, Ref ref)
{
    using vals = edge_values<T>;
    bool ok = true;

    for (std::size_t i = 0; i < vals::count; ++i)
    {
        for (std::size_t j = 0; j < vals::count; ++j)
        {
            const T a = vals::list[i];
            const T b = vals::list[j];
            const T expected = ref(a, b);

            Holder<T> h(a);
            ok = expect_eq<T>(fetch(h.obj, b), a, name, a, b) && ok;
            ok = expect_eq<T>(h.obj.load(), expected, name, a, b) && ok;
            ok = expect_eq<T>(h.raw(), expected, name, a, b) && ok;
        }
    }

    return ok;
}

// compound operators return the *new* value.
template <typename T, template <typename> class Holder, typename Op, typename Ref>
bool check_compound(const char* name, Op op, Ref ref)
{
    using vals = edge_values<T>;
    bool ok = true;

    for (std::size_t i = 0; i < vals::count; ++i)
    {
        for (std::size_t j = 0; j < vals::count; ++j)
        {
            const T a = vals::list[i];
            const T b = vals::list[j];
            const T expected = ref(a, b);

            Holder<T> h(a);
            ok = expect_eq<T>(op(h.obj, b), expected, name, a, b) && ok;
            ok = expect_eq<T>(h.raw(), expected, name, a, b) && ok;
        }
    }

    return ok;
}

template <typename T, template <typename> class Holder>
void check_integral_fetch_ops()
{
    bool ok = true;
    ok = check_fetch<T, Holder>("fetch_add", [](auto& x, T v)
             { return x.fetch_add(v); }, &ref_add<T>) &&
        ok;
    ok = check_fetch<T, Holder>("fetch_sub", [](auto& x, T v)
             { return x.fetch_sub(v); }, &ref_sub<T>) &&
        ok;
    ok = check_fetch<T, Holder>("fetch_and", [](auto& x, T v)
             { return x.fetch_and(v); }, &ref_and<T>) &&
        ok;
    ok = check_fetch<T, Holder>("fetch_or", [](auto& x, T v)
             { return x.fetch_or(v); }, &ref_or<T>) &&
        ok;
    ok = check_fetch<T, Holder>("fetch_xor", [](auto& x, T v)
             { return x.fetch_xor(v); }, &ref_xor<T>) &&
        ok;
    VX_CHECK(ok);
}

template <typename T, template <typename> class Holder>
void check_integral_operators()
{
    bool ok = true;
    ok = check_compound<T, Holder>("operator+=", [](auto& x, T v)
             { return x += v; }, &ref_add<T>) &&
        ok;
    ok = check_compound<T, Holder>("operator-=", [](auto& x, T v)
             { return x -= v; }, &ref_sub<T>) &&
        ok;
    ok = check_compound<T, Holder>("operator&=", [](auto& x, T v)
             { return x &= v; }, &ref_and<T>) &&
        ok;
    ok = check_compound<T, Holder>("operator|=", [](auto& x, T v)
             { return x |= v; }, &ref_or<T>) &&
        ok;
    ok = check_compound<T, Holder>("operator^=", [](auto& x, T v)
             { return x ^= v; }, &ref_xor<T>) &&
        ok;

    // ++ / -- from every edge value (wraps at both ends)
    using vals = edge_values<T>;
    const T one = static_cast<T>(1);

    for (std::size_t i = 0; i < vals::count; ++i)
    {
        const T a = vals::list[i];

        {
            Holder<T> h(a);
            ok = expect_eq<T>(++h.obj, ref_add(a, one), "pre-increment", a, one) && ok;
            ok = expect_eq<T>(h.raw(), ref_add(a, one), "pre-increment (stored)", a, one) && ok;
        }
        {
            Holder<T> h(a);
            ok = expect_eq<T>(h.obj++, a, "post-increment", a, one) && ok;
            ok = expect_eq<T>(h.raw(), ref_add(a, one), "post-increment (stored)", a, one) && ok;
        }
        {
            Holder<T> h(a);
            ok = expect_eq<T>(--h.obj, ref_sub(a, one), "pre-decrement", a, one) && ok;
            ok = expect_eq<T>(h.raw(), ref_sub(a, one), "pre-decrement (stored)", a, one) && ok;
        }
        {
            Holder<T> h(a);
            ok = expect_eq<T>(h.obj--, a, "post-decrement", a, one) && ok;
            ok = expect_eq<T>(h.raw(), ref_sub(a, one), "post-decrement (stored)", a, one) && ok;
        }
    }

    VX_CHECK(ok);
}

// Every legal order must be accepted by every operation.
template <typename T>
void check_fetch_order_matrix()
{
    bool ok = true;

    for (const mo o : rmw_orders)
    {
        ok = check_fetch<T, owner_holder>("fetch_add(order)", [o](auto& x, T v)
                 { return x.fetch_add(v, o); }, &ref_add<T>) &&
            ok;
        ok = check_fetch<T, owner_holder>("fetch_sub(order)", [o](auto& x, T v)
                 { return x.fetch_sub(v, o); }, &ref_sub<T>) &&
            ok;
        ok = check_fetch<T, owner_holder>("fetch_and(order)", [o](auto& x, T v)
                 { return x.fetch_and(v, o); }, &ref_and<T>) &&
            ok;
        ok = check_fetch<T, owner_holder>("fetch_or(order)", [o](auto& x, T v)
                 { return x.fetch_or(v, o); }, &ref_or<T>) &&
            ok;
        ok = check_fetch<T, owner_holder>("fetch_xor(order)", [o](auto& x, T v)
                 { return x.fetch_xor(v, o); }, &ref_xor<T>) &&
            ok;
    }

    VX_CHECK(ok);
}

//-----------------------------------------------------------------------------
// generic value-type checks (any trivially copyable T)
// a and c must differ; b must differ from a. (bool passes c == b.)
//-----------------------------------------------------------------------------

template <typename T>
void check_basic(T a, T b, T c)
{
    VX_CHECK(!same(a, b));
    VX_CHECK(!same(a, c));

    // construction
    {
        atom<T> zero; // default construction zero-initializes
        VX_CHECK(same(zero.load(), T{}));
    }
    {
        atom<T> x(a);
        VX_CHECK(same(x.load(), a));
    }

    // store / load / assignment / conversion
    {
        atom<T> x(a);
        x.store(b);
        VX_CHECK(same(x.load(), b));

        const T assigned = (x = c);
        VX_CHECK(same(assigned, c));
        VX_CHECK(same(x.load(), c));

        const T converted = x;
        VX_CHECK(same(converted, c));
    }

    // exchange returns the previous value
    {
        atom<T> x(a);
        VX_CHECK(same(x.exchange(b), a));
        VX_CHECK(same(x.load(), b));
        VX_CHECK(same(x.exchange(b), b)); // exchanging with the same value
        VX_CHECK(same(x.load(), b));
    }

    // every legal order
    for (const mo o : load_orders)
    {
        atom<T> x(a);
        VX_CHECK(same(x.load(o), a));
    }
    for (const mo o : store_orders)
    {
        atom<T> x(a);
        x.store(b, o);
        VX_CHECK(same(x.load(), b));
    }
    for (const mo o : rmw_orders)
    {
        atom<T> x(a);
        VX_CHECK(same(x.exchange(b, o), a));
        VX_CHECK(same(x.load(), b));
    }

    // lock-free query is consistent
    {
        atom<T> x(a);
        VX_CHECK(x.is_lock_free() == atom<T>::is_always_lock_free);
    }
}

template <typename T>
void check_cas(T a, T b, T c)
{
    VX_CHECK(!same(a, b));
    VX_CHECK(!same(a, c));

    // strong, success
    {
        atom<T> x(a);
        T expected = a;
        VX_CHECK(x.compare_exchange_strong(expected, b));
        VX_CHECK(same(x.load(), b));
        VX_CHECK(same(expected, a));
    }

    // strong, failure: expected is overwritten with the current value, storage untouched
    {
        atom<T> x(a);
        T expected = c;
        VX_CHECK(!x.compare_exchange_strong(expected, b));
        VX_CHECK(same(expected, a));
        VX_CHECK(same(x.load(), a));
    }

    // weak, success (may fail spuriously, so retry)
    {
        atom<T> x(a);
        bool ok = false;
        for (int i = 0; i < 1000 && !ok; ++i)
        {
            T expected = a;
            ok = x.compare_exchange_weak(expected, b);
            if (!ok)
            {
                VX_CHECK(same(expected, a)); // a spurious failure still reports the current value
            }
        }
        VX_CHECK(ok);
        VX_CHECK(same(x.load(), b));
    }

    // weak, failure is never spurious-success
    {
        atom<T> x(a);
        T expected = c;
        VX_CHECK(!x.compare_exchange_weak(expected, b));
        VX_CHECK(same(expected, a));
        VX_CHECK(same(x.load(), a));
    }

    // desired == expected
    {
        atom<T> x(a);
        T expected = a;
        VX_CHECK(x.compare_exchange_strong(expected, a));
        VX_CHECK(same(x.load(), a));
    }

    // chained: a -> b -> a
    {
        atom<T> x(a);
        T e1 = a;
        VX_CHECK(x.compare_exchange_strong(e1, b));
        T e2 = b;
        VX_CHECK(x.compare_exchange_strong(e2, a));
        VX_CHECK(same(x.load(), a));
        T e3 = b; // stale expectation
        VX_CHECK(!x.compare_exchange_strong(e3, c));
        VX_CHECK(same(e3, a));
    }

    // every success / failure order combination
    for (const mo s : rmw_orders)
    {
        for (const mo f : load_orders)
        {
            {
                atom<T> x(a);
                T expected = a;
                VX_CHECK(x.compare_exchange_strong(expected, b, s, f));
                VX_CHECK(same(x.load(), b));
            }
            {
                atom<T> x(a);
                T expected = c;
                VX_CHECK(!x.compare_exchange_strong(expected, b, s, f));
                VX_CHECK(same(expected, a));
            }
            {
                atom<T> x(a);
                bool ok = false;
                for (int i = 0; i < 1000 && !ok; ++i)
                {
                    T expected = a;
                    ok = x.compare_exchange_weak(expected, b, s, f);
                }
                VX_CHECK(ok);
                VX_CHECK(same(x.load(), b));
            }
            {
                atom<T> x(a);
                T expected = c;
                VX_CHECK(!x.compare_exchange_weak(expected, b, s, f));
                VX_CHECK(same(expected, a));
            }
        }
    }
}

// Exhaustive CAS over every (current, expected, desired) combination of edge values.
template <typename T>
void check_cas_edge_values()
{
    using vals = edge_values<T>;
    bool ok = true;

    for (std::size_t i = 0; i < vals::count; ++i)
    {
        for (std::size_t j = 0; j < vals::count; ++j)
        {
            const T current = vals::list[i];
            const T expected_in = vals::list[j];
            const T desired = vals::list[(i * 7 + j * 3 + 5) % vals::count];
            const bool should_match = (current == expected_in);

            {
                atom<T> x(current);
                T expected = expected_in;
                const bool result = x.compare_exchange_strong(expected, desired);
                ok = ok && (result == should_match);
                ok = ok && (expected == current);
                ok = ok && (x.load() == (should_match ? desired : current));
            }
            {
                atom<T> x(current);
                bool result = false;
                T expected = expected_in;
                for (int tries = 0; tries < 1000; ++tries)
                {
                    expected = expected_in;
                    result = x.compare_exchange_weak(expected, desired);
                    if (result || !should_match)
                    {
                        break;
                    }
                }
                ok = ok && (result == should_match);
                ok = ok && (expected == (should_match ? expected_in : current));
                ok = ok && (x.load() == (should_match ? desired : current));
            }
        }
    }

    VX_CHECK(ok);
}

//-----------------------------------------------------------------------------
// atomic_ref / free function generic checks
//-----------------------------------------------------------------------------

template <typename T>
void check_ref_basic(T a, T b, T c)
{
    alignas(aref<T>::required_alignment) T value = a;

    aref<T> r(value);
    VX_CHECK(same(r.load(), a));
    VX_CHECK(reinterpret_cast<std::uintptr_t>(&value) % aref<T>::required_alignment == 0);
    VX_CHECK(aref<T>::required_alignment >= alignof(T));

    // writes through the reference land in the object, and vice versa
    r.store(b);
    VX_CHECK(same(value, b));
    value = c;
    VX_CHECK(same(r.load(), c));

    // assignment returns the value, conversion reads it
    const T assigned = (r = a);
    VX_CHECK(same(assigned, a));
    VX_CHECK(same(value, a));
    const T converted = r;
    VX_CHECK(same(converted, a));

    // exchange
    VX_CHECK(same(r.exchange(b), a));
    VX_CHECK(same(value, b));

    // compare exchange
    {
        T expected = b;
        VX_CHECK(r.compare_exchange_strong(expected, c));
        VX_CHECK(same(value, c));
        VX_CHECK(same(expected, b));

        expected = a; // wrong
        VX_CHECK(!r.compare_exchange_strong(expected, a));
        VX_CHECK(same(expected, c));
        VX_CHECK(same(value, c));

        bool ok = false;
        for (int i = 0; i < 1000 && !ok; ++i)
        {
            expected = c;
            ok = r.compare_exchange_weak(expected, a, mo::acq_rel, mo::acquire);
        }
        VX_CHECK(ok);
        VX_CHECK(same(value, a));
    }

    // orders
    for (const mo o : load_orders)
    {
        VX_CHECK(same(r.load(o), a));
    }
    for (const mo o : store_orders)
    {
        r.store(b, o);
        VX_CHECK(same(value, b));
    }
    for (const mo o : rmw_orders)
    {
        r.store(a);
        VX_CHECK(same(r.exchange(c, o), a));
        VX_CHECK(same(value, c));
    }

    // a const reference can still mutate the referenced object
    {
        value = a;
        const aref<T> cr(value);
        cr.store(b);
        VX_CHECK(same(value, b));
        VX_CHECK(same(cr.exchange(c), b));
        VX_CHECK(same(value, c));
        T expected = c;
        VX_CHECK(cr.compare_exchange_strong(expected, a));
        VX_CHECK(same(value, a));
        const T assigned_const = (cr = b);
        VX_CHECK(same(assigned_const, b));
        VX_CHECK(same(value, b));
    }

    // copies and independent references alias the same object
    {
        value = a;
        aref<T> copy(r);
        aref<T> other(value);
        copy.store(b);
        VX_CHECK(same(r.load(), b));
        VX_CHECK(same(other.load(), b));
        other.store(c);
        VX_CHECK(same(copy.load(), c));
        VX_CHECK(same(value, c));
    }

    // factory / deduction guide
    {
        value = a;
        auto made = atomic::make_atomic_ref(value);
        VX_STATIC_CHECK(std::is_same<decltype(made), aref<T>>::value);
        made.store(b);
        VX_CHECK(same(value, b));

#if VX_CPP_STANDARD >= 17
        atomic::atomic_ref deduced(value);
        VX_STATIC_CHECK(std::is_same<decltype(deduced), aref<T>>::value);
        VX_CHECK(same(deduced.load(), b));
#endif
    }
}

template <typename T>
void check_free_basic(T a, T b, T c)
{
    alignas(8) T value = a;

    VX_CHECK(same(cpu::atomic::load(&value), a));

    cpu::atomic::store(&value, b);
    VX_CHECK(same(value, b));

    VX_CHECK(same(cpu::atomic::exchange(&value, c), b));
    VX_CHECK(same(value, c));

    // strong
    {
        T expected = c;
        VX_CHECK(cpu::atomic::compare_exchange_strong(&value, expected, a));
        VX_CHECK(same(value, a));
        VX_CHECK(same(expected, c));

        expected = b; // wrong
        VX_CHECK(!cpu::atomic::compare_exchange_strong(&value, expected, c));
        VX_CHECK(same(expected, a));
        VX_CHECK(same(value, a));
    }

    // weak
    {
        bool ok = false;
        for (int i = 0; i < 1000 && !ok; ++i)
        {
            T expected = a;
            ok = cpu::atomic::compare_exchange_weak(&value, expected, b);
        }
        VX_CHECK(ok);
        VX_CHECK(same(value, b));

        T expected = a; // wrong: value currently holds b
        VX_CHECK(!cpu::atomic::compare_exchange_weak(&value, expected, c));
        VX_CHECK(same(expected, b));
        VX_CHECK(same(value, b));
    }

    // orders
    for (const cpu_mo o : cpu_load_orders)
    {
        VX_CHECK(same(cpu::atomic::load(&value, o), b));
    }
    for (const cpu_mo o : cpu_store_orders)
    {
        cpu::atomic::store(&value, a, o);
        VX_CHECK(same(value, a));
    }
    for (const cpu_mo o : cpu_rmw_orders)
    {
        cpu::atomic::store(&value, a);
        VX_CHECK(same(cpu::atomic::exchange(&value, b, o), a));
        VX_CHECK(same(value, b));
    }
    for (const cpu_mo s : cpu_rmw_orders)
    {
        for (const cpu_mo f : cpu_load_orders)
        {
            cpu::atomic::store(&value, a);

            T expected = a;
            VX_CHECK(cpu::atomic::compare_exchange_strong(&value, expected, b, s, f));
            VX_CHECK(same(value, b));

            expected = a;
            VX_CHECK(!cpu::atomic::compare_exchange_strong(&value, expected, c, s, f));
            VX_CHECK(same(expected, b));
        }
    }

    // const / volatile pointers are accepted by load
    {
        cpu::atomic::store(&value, c);
        const T* cp = &value;
        volatile T* vp = &value;
        const volatile T* cvp = &value;
        VX_CHECK(same(cpu::atomic::load(cp), c));
        VX_CHECK(same(cpu::atomic::load(vp), c));
        VX_CHECK(same(cpu::atomic::load(cvp), c));
    }
}

//-----------------------------------------------------------------------------
// concurrency helpers
//-----------------------------------------------------------------------------

// Spins until pred() is true. Gives up after a deadline so a broken
// implementation fails the test instead of hanging it.
template <typename Pred>
bool spin_until(Pred pred)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);

    for (unsigned i = 0; !pred(); ++i)
    {
        if ((i & 0x3FFu) == 0x3FFu)
        {
            std::this_thread::yield();
            if (std::chrono::steady_clock::now() > deadline)
            {
                return false;
            }
        }
    }

    return true;
}

// Runs fn(thread_index) on `count` threads that start at roughly the same time.
// Checks must not be made inside fn (they throw); record into per-thread slots instead.
template <typename Fn>
void run_threads(int count, Fn&& fn)
{
    atom<int32_t> ready(0);

    std::vector<std::thread> threads;
    threads.reserve(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i)
    {
        threads.emplace_back([&ready, &fn, count, i]()
            {
            ready.fetch_add(1);
            spin_until([&]() { return ready.load() >= count; });
            fn(i); });
    }

    for (auto& t : threads)
    {
        t.join();
    }
}

template <typename T>
void check_concurrent_fetch()
{
    using U = std::make_unsigned_t<T>;

    const T zero = static_cast<T>(0);
    const T one = static_cast<T>(1);
    const T hi = std::numeric_limits<T>::max();
    const std::uint64_t total = static_cast<std::uint64_t>(num_threads) * static_cast<std::uint64_t>(iterations);

    // everyone adds: narrow types wrap many times
    {
        atom<T> x(zero);
        run_threads(num_threads, [&](int)
            {
            for (int i = 0; i < iterations; ++i)
            {
                x.fetch_add(one);
            } });
        VX_CHECK(x.load() == static_cast<T>(static_cast<U>(total)));
    }

    // everyone subtracts: wraps below zero
    {
        atom<T> x(zero);
        run_threads(num_threads, [&](int)
            {
            for (int i = 0; i < iterations; ++i)
            {
                x.fetch_sub(one);
            } });
        VX_CHECK(x.load() == static_cast<T>(static_cast<U>(0) - static_cast<U>(total)));
    }

    // balanced add / sub right at the overflow boundary
    {
        atom<T> x(hi);
        run_threads(num_threads, [&](int tid)
            {
            for (int i = 0; i < iterations; ++i)
            {
                if (tid % 2 == 0)
                {
                    x.fetch_add(one);
                }
                else
                {
                    x.fetch_sub(one);
                }
            } });
        VX_CHECK(x.load() == hi);
    }

    // compare-exchange increment loop
    {
        atom<T> x(zero);
        run_threads(num_threads, [&](int)
            {
            for (int i = 0; i < iterations; ++i)
            {
                T cur = x.load(mo::relaxed);
                while (!x.compare_exchange_weak(cur, ref_add(cur, one), mo::acq_rel, mo::relaxed))
                {}
            } });
        VX_CHECK(x.load() == static_cast<T>(static_cast<U>(total)));
    }

    // fetch_add hands out every value exactly once (needs a type wide enough to not wrap)
    if constexpr (sizeof(T) >= 4)
    {
        atom<T> x(zero);
        std::vector<std::vector<uint32_t>> got(static_cast<std::size_t>(num_threads));

        run_threads(num_threads, [&](int tid)
            {
            auto& mine = got[static_cast<std::size_t>(tid)];
            mine.reserve(iterations);
            for (int i = 0; i < iterations; ++i)
            {
                mine.push_back(static_cast<uint32_t>(x.fetch_add(one)));
            } });

        std::vector<uint8_t> seen(static_cast<std::size_t>(total), 0);
        bool ok = true;
        for (const auto& mine : got)
        {
            for (const uint32_t v : mine)
            {
                if (v >= total)
                {
                    ok = false;
                    continue;
                }
                ++seen[v];
            }
        }
        for (const uint8_t s : seen)
        {
            ok = ok && (s == 1);
        }
        VX_CHECK(ok);
    }
}

// Every thread owns a disjoint set of bits and hammers them with xor / or / and.
// Lost updates (non-atomic read-modify-write, especially on narrow types) show up
// as a thread seeing its own bits in the wrong state.
template <typename T>
void check_concurrent_bitops()
{
    using U = std::make_unsigned_t<T>;
    constexpr int bits = static_cast<int>(sizeof(T) * 8);

    auto own_mask = [](int tid)
    {
        U mask = 0;
        for (int b = tid; b < bits; b += num_threads)
        {
            mask = static_cast<U>(mask | static_cast<U>(U(1) << b));
        }
        return mask;
    };

    // xor toggling
    {
        atom<T> x(static_cast<T>(0));
        std::vector<int> errors(static_cast<std::size_t>(num_threads), 0);

        run_threads(num_threads, [&](int tid)
            {
            const U mask = own_mask(tid);
            const T m = static_cast<T>(mask);
            bool own_set = false;

            for (int i = 0; i < iterations; ++i)
            {
                const T old = x.fetch_xor(m);
                const U own_old = static_cast<U>(static_cast<U>(old) & mask);
                if (own_old != (own_set ? mask : static_cast<U>(0)))
                {
                    ++errors[static_cast<std::size_t>(tid)];
                }
                own_set = !own_set;
            } });

        for (const int e : errors)
        {
            VX_CHECK(e == 0);
        }
        VX_CHECK(x.load() == static_cast<T>(0)); // even number of toggles
    }

    // or / and set and clear
    {
        atom<T> x(static_cast<T>(0));
        std::vector<int> errors(static_cast<std::size_t>(num_threads), 0);

        run_threads(num_threads, [&](int tid)
            {
            const U mask = own_mask(tid);
            const T m = static_cast<T>(mask);
            const T inv = static_cast<T>(~m);

            for (int i = 0; i < iterations; ++i)
            {
                const T before_set = x.fetch_or(m);
                if (static_cast<U>(static_cast<U>(before_set) & mask) != 0)
                {
                    ++errors[static_cast<std::size_t>(tid)];
                }

                const T before_clear = x.fetch_and(inv);
                if (static_cast<U>(static_cast<U>(before_clear) & mask) != mask)
                {
                    ++errors[static_cast<std::size_t>(tid)];
                }
            } });

        for (const int e : errors)
        {
            VX_CHECK(e == 0);
        }
        VX_CHECK(x.load() == static_cast<T>(0));
    }
}

// A writer flips between two bit patterns while a reader checks it only ever
// sees one of them. A torn read (e.g. a non-atomic 64-bit load on 32-bit x86)
// produces a mix of halves.
template <typename T>
void check_no_torn_values()
{
    const T zero = static_cast<T>(0);
    const T ones = static_cast<T>(~static_cast<T>(0));

    // store / load
    {
        atom<T> x(zero);
        atom<bool> stop(false);
        int torn = 0;

        std::thread reader([&]()
            {
            while (!stop.load(mo::acquire))
            {
                const T v = x.load(mo::relaxed);
                if (v != zero && v != ones)
                {
                    ++torn;
                }
            } });

        for (int i = 0; i < iterations * 10; ++i)
        {
            x.store((i & 1) ? ones : zero, mo::relaxed);
        }

        stop.store(true, mo::release);
        reader.join();
        VX_CHECK(torn == 0);
    }

    // exchange / load
    {
        atom<T> x(zero);
        atom<bool> stop(false);
        int torn = 0;

        std::thread reader([&]()
            {
            while (!stop.load(mo::acquire))
            {
                const T v = x.load(mo::acquire);
                if (v != zero && v != ones)
                {
                    ++torn;
                }
            } });

        for (int i = 0; i < iterations * 10; ++i)
        {
            x.exchange((i & 1) ? ones : zero, mo::acq_rel);
        }

        stop.store(true, mo::release);
        reader.join();
        VX_CHECK(torn == 0);
    }
}

//-----------------------------------------------------------------------------
// types used by the generic tests
//-----------------------------------------------------------------------------

enum class color : uint8_t
{
    red = 1,
    green = 2,
    blue = 3
};

enum class big_enum : int64_t
{
    low = std::numeric_limits<int64_t>::min(),
    zero = 0,
    high = std::numeric_limits<int64_t>::max()
};

struct pair16
{
    uint8_t a;
    uint8_t b;
};

struct pair64
{
    int32_t first;
    int32_t second;
};

// 3 bytes: not a native atomic size, so the owner pads it. atomic_ref and the
// free functions deliberately reject it.
struct rgb3
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

//-----------------------------------------------------------------------------
// detection helpers: which operations does atomic<T> expose?
//-----------------------------------------------------------------------------

template <typename A, typename = void>
struct has_fetch_add : std::false_type
{};

template <typename A>
struct has_fetch_add<A, std::void_t<decltype(std::declval<A&>().fetch_add(std::declval<typename A::value_type>()))>> : std::true_type
{};

template <typename A, typename = void>
struct has_increment : std::false_type
{};

template <typename A>
struct has_increment<A, std::void_t<decltype(++std::declval<A&>())>> : std::true_type
{};

template <typename A, typename = void>
struct has_compound_xor : std::false_type
{};

template <typename A>
struct has_compound_xor<A, std::void_t<decltype(std::declval<A&>() ^= std::declval<typename A::value_type>())>> : std::true_type
{};

} // namespace

// Runs the same statements once per integer type. T_ is the alias name used in the statements.
#define ATOMIC_FOR_EACH_INTEGRAL(T_, ...) \
    VX_SECTION("int8_t"); \
    { \
        using T_ = int8_t; \
        __VA_ARGS__; \
    } \
    VX_SECTION("uint8_t"); \
    { \
        using T_ = uint8_t; \
        __VA_ARGS__; \
    } \
    VX_SECTION("int16_t"); \
    { \
        using T_ = int16_t; \
        __VA_ARGS__; \
    } \
    VX_SECTION("uint16_t"); \
    { \
        using T_ = uint16_t; \
        __VA_ARGS__; \
    } \
    VX_SECTION("int32_t"); \
    { \
        using T_ = int32_t; \
        __VA_ARGS__; \
    } \
    VX_SECTION("uint32_t"); \
    { \
        using T_ = uint32_t; \
        __VA_ARGS__; \
    } \
    VX_SECTION("int64_t"); \
    { \
        using T_ = int64_t; \
        __VA_ARGS__; \
    } \
    VX_SECTION("uint64_t"); \
    { \
        using T_ = uint64_t; \
        __VA_ARGS__; \
    }

//=============================================================================
// static properties
//=============================================================================

VX_TEST_CASE(atomic_static_properties)
{
    VX_SECTION("member types and sizes");
    {
        VX_STATIC_CHECK(std::is_same<atom<int32_t>::value_type, int32_t>::value);
        VX_STATIC_CHECK(std::is_same<atom<bool>::value_type, bool>::value);
        VX_STATIC_CHECK(std::is_same<aref<uint16_t>::value_type, uint16_t>::value);

        VX_STATIC_CHECK(sizeof(atom<int8_t>) >= sizeof(int8_t));
        VX_STATIC_CHECK(sizeof(atom<int16_t>) >= sizeof(int16_t));
        VX_STATIC_CHECK(sizeof(atom<int32_t>) >= sizeof(int32_t));
        VX_STATIC_CHECK(sizeof(atom<int64_t>) >= sizeof(int64_t));
        VX_STATIC_CHECK(sizeof(atom<rgb3>) >= sizeof(rgb3));

        VX_STATIC_CHECK(alignof(atom<int8_t>) >= alignof(int8_t));
        VX_STATIC_CHECK(alignof(atom<int16_t>) >= alignof(int16_t));
        VX_STATIC_CHECK(alignof(atom<int32_t>) >= alignof(int32_t));
        VX_STATIC_CHECK(alignof(atom<int64_t>) >= alignof(int64_t));

        // the owner always uses the full native alignment
        VX_STATIC_CHECK(alignof(atom<int64_t>) >= aref<int64_t>::required_alignment);
        VX_STATIC_CHECK(alignof(atom<int32_t>) >= aref<int32_t>::required_alignment);
        VX_STATIC_CHECK(aref<int64_t>::required_alignment >= alignof(int64_t));
        VX_STATIC_CHECK(aref<int32_t>::required_alignment >= alignof(int32_t));
        VX_STATIC_CHECK(aref<int16_t>::required_alignment >= alignof(int16_t));
        VX_STATIC_CHECK(aref<int8_t>::required_alignment >= alignof(int8_t));
    }

    VX_SECTION("copy semantics");
    {
        VX_STATIC_CHECK(!std::is_copy_constructible<atom<int32_t>>::value);
        VX_STATIC_CHECK(!std::is_copy_assignable<atom<int32_t>>::value);
        VX_STATIC_CHECK(!std::is_move_constructible<atom<int32_t>>::value);
        VX_STATIC_CHECK(!std::is_move_assignable<atom<int32_t>>::value);

        VX_STATIC_CHECK(std::is_copy_constructible<aref<int32_t>>::value);
        VX_STATIC_CHECK(std::is_nothrow_copy_constructible<aref<int32_t>>::value);
        VX_STATIC_CHECK(!std::is_copy_assignable<aref<int32_t>>::value);
        VX_STATIC_CHECK(!std::is_default_constructible<aref<int32_t>>::value);
    }

    VX_SECTION("lock free query");
    {
        VX_STATIC_CHECK(atom<int8_t>::is_lock_free() == atom<int8_t>::is_always_lock_free);
        VX_STATIC_CHECK(atom<int16_t>::is_lock_free() == atom<int16_t>::is_always_lock_free);
        VX_STATIC_CHECK(atom<int32_t>::is_lock_free() == atom<int32_t>::is_always_lock_free);
        VX_STATIC_CHECK(atom<int64_t>::is_lock_free() == atom<int64_t>::is_always_lock_free);
        VX_STATIC_CHECK(aref<int32_t>::is_lock_free() == aref<int32_t>::is_always_lock_free);
        VX_STATIC_CHECK(atom<int32_t>::is_always_lock_free == aref<int32_t>::is_always_lock_free);
    }

    VX_SECTION("constexpr construction");
    {
        constexpr atom<uint32_t> constant(0xDEADBEEFu);
        (void)constant;
    }

    VX_SECTION("only integers (except bool) get the arithmetic interface");
    {
        VX_STATIC_CHECK(has_fetch_add<atom<int8_t>>::value);
        VX_STATIC_CHECK(has_fetch_add<atom<uint8_t>>::value);
        VX_STATIC_CHECK(has_fetch_add<atom<int16_t>>::value);
        VX_STATIC_CHECK(has_fetch_add<atom<uint32_t>>::value);
        VX_STATIC_CHECK(has_fetch_add<atom<int64_t>>::value);
        VX_STATIC_CHECK(has_fetch_add<aref<int32_t>>::value);

        VX_STATIC_CHECK(has_increment<atom<uint64_t>>::value);
        VX_STATIC_CHECK(has_compound_xor<atom<int16_t>>::value);
        VX_STATIC_CHECK(has_increment<aref<uint8_t>>::value);

        VX_STATIC_CHECK(!has_fetch_add<atom<bool>>::value);
        VX_STATIC_CHECK(!has_fetch_add<atom<float>>::value);
        VX_STATIC_CHECK(!has_fetch_add<atom<double>>::value);
        VX_STATIC_CHECK(!has_fetch_add<atom<int*>>::value);
        VX_STATIC_CHECK(!has_fetch_add<atom<color>>::value);
        VX_STATIC_CHECK(!has_fetch_add<atom<pair64>>::value);
        VX_STATIC_CHECK(!has_fetch_add<aref<bool>>::value);

        VX_STATIC_CHECK(!has_increment<atom<bool>>::value);
        VX_STATIC_CHECK(!has_increment<atom<int*>>::value);
        VX_STATIC_CHECK(!has_compound_xor<atom<float>>::value);
    }
}


//=============================================================================
// narrow arithmetic on wider storage (used where there is no native small RMW)
//=============================================================================

template <typename T>
void check_extending_arithmetic()
{
    constexpr bool is_signed = std::is_signed<T>::value;
    using base = cpu::atomic::detail::core_ops<4, is_signed>;
    using ops = cpu::atomic::detail::extending_cas_based_arithmetic<base, sizeof(T), is_signed>;
    using storage = typename ops::storage_type;
    using vals = edge_values<T>;

    // the storage must always hold the value extended to the full width
    const auto extend = [](T v)
    { return static_cast<storage>(v); };

    bool ok = true;

    for (std::size_t i = 0; i < vals::count; ++i)
    {
        for (std::size_t j = 0; j < vals::count; ++j)
        {
            const T a = vals::list[i];
            const T b = vals::list[j];

            storage s = extend(a);
            ok = (ops::fetch_add(s, extend(b), cpu_mo::seq_cst) == extend(a)) && ok;
            ok = (s == extend(ref_add(a, b))) && ok;

            s = extend(a);
            ok = (ops::fetch_sub(s, extend(b), cpu_mo::seq_cst) == extend(a)) && ok;
            ok = (s == extend(ref_sub(a, b))) && ok;
        }
    }

    VX_CHECK(ok);
}

VX_TEST_CASE(atomic_extending_arithmetic)
{
    using cpu::atomic::detail::sign_extend;
    using cpu::atomic::detail::zero_extend;

    static_assert(zero_extend<std::uint32_t>(std::uint8_t{ 0xFF }) == 0xFFu, "must not sign extend");
    static_assert(zero_extend<std::int32_t>(std::int8_t{ -1 }) == 0xFF, "must not sign extend");
    static_assert(zero_extend<std::uint8_t>(std::uint32_t{ 0x1FF }) == 0xFFu, "must truncate");
    static_assert(sign_extend<std::int32_t>(std::uint8_t{ 0xFF }) == -1, "must sign extend");

    check_extending_arithmetic<std::uint8_t>();
    check_extending_arithmetic<std::int8_t>();
    check_extending_arithmetic<std::uint16_t>();
    check_extending_arithmetic<std::int16_t>();

    cpu::pause(); // compiles and runs
}
//=============================================================================
// memory order helpers
//=============================================================================

VX_TEST_CASE(atomic_memory_order_helpers)
{
    using cpu::atomic::has_acquire;
    using cpu::atomic::has_release;

    static_assert(!has_acquire(cpu_mo::relaxed) && !has_release(cpu_mo::relaxed), "");
    static_assert(has_acquire(cpu_mo::consume) && !has_release(cpu_mo::consume), "");
    static_assert(has_acquire(cpu_mo::acquire) && !has_release(cpu_mo::acquire), "");
    static_assert(!has_acquire(cpu_mo::release) && has_release(cpu_mo::release), "");
    static_assert(has_acquire(cpu_mo::acq_rel) && has_release(cpu_mo::acq_rel), "");
    static_assert(has_acquire(cpu_mo::seq_cst) && has_release(cpu_mo::seq_cst), "");
}

//=============================================================================
// 128 bit operations of the selected backend
//=============================================================================

#if defined(__SIZEOF_INT128__)

VX_TEST_CASE(atomic_128_bit)
{
    using ops = cpu::atomic::detail::core_ops<16, false>;
    using storage = typename ops::storage_type;
    __extension__ typedef unsigned __int128 u128;

    VX_CHECK(ops::is_always_lock_free == cpu::atomic::is_always_lock_free_size<16>());

    const auto to_storage = [](u128 v)
    { storage s; std::memcpy(&s, &v, sizeof(s)); return s; };
    const auto from_storage = [](const storage& s)
    { u128 v; std::memcpy(&v, &s, sizeof(v)); return v; };

    const u128 ones = ~static_cast<u128>(0);
    const u128 low = static_cast<std::uint64_t>(-1); // a carry has to reach the upper half
    const u128 values[] = { 0, 1, low, low + 1, ones, ones - 1, (static_cast<u128>(0x0123456789ABCDEFull) << 64) | 0xFEDCBA9876543210ull };

    for (const cpu_mo order : cpu_rmw_orders)
    {
        for (const u128 a : values)
        {
            for (const u128 b : values)
            {
                storage s = to_storage(a);
                VX_CHECK(from_storage(ops::exchange(s, to_storage(b), order)) == a && from_storage(s) == b);

                // success and failure: expected always receives the old value
                for (int weak = 0; weak < 2; ++weak)
                {
                    s = to_storage(a);
                    storage expected = to_storage(b);
                    bool ok = weak ? ops::compare_exchange_weak(s, expected, to_storage(7), order, cpu_mo::relaxed)
                                   : ops::compare_exchange_strong(s, expected, to_storage(7), order, cpu_mo::relaxed);
                    VX_CHECK(ok == (a == b) && from_storage(expected) == a);
                    VX_CHECK(from_storage(s) == (ok ? static_cast<u128>(7) : a));
                }

                // only backends that have 128 bit arithmetic
                if constexpr (ops::is_always_lock_free)
                {
                    s = to_storage(a);
                    VX_CHECK(from_storage(ops::fetch_add(s, to_storage(b), order)) == a && from_storage(s) == a + b);
                    s = to_storage(a);
                    VX_CHECK(from_storage(ops::fetch_sub(s, to_storage(b), order)) == a && from_storage(s) == a - b);
                    s = to_storage(a);
                    VX_CHECK(from_storage(ops::fetch_and(s, to_storage(b), order)) == a && from_storage(s) == (a & b));
                    s = to_storage(a);
                    VX_CHECK(from_storage(ops::fetch_or(s, to_storage(b), order)) == a && from_storage(s) == (a | b));
                    s = to_storage(a);
                    VX_CHECK(from_storage(ops::fetch_xor(s, to_storage(b), order)) == a && from_storage(s) == (a ^ b));

                    s = to_storage(0);
                    VX_CHECK(!ops::test_and_set(s, order) && ops::test_and_set(s, order));
                    ops::clear(s, cpu_mo::release);
                    VX_CHECK(from_storage(s) == 0);
                }
            }
        }
    }
}

// Both halves always hold the same value, so a torn read shows up as a mismatch.
VX_TEST_CASE(atomic_128_bit_tearing)
{
    struct pair
    {
        std::uint64_t a;
        std::uint64_t b;
    };

    atom<pair> value(pair{ 0, 0 });
    atom<int> torn(0);
    atom<int> added(0);

    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; ++i)
    {
        threads.emplace_back([&]
        {
            for (int n = 0; n < iterations; ++n)
            {
                // fails almost always: only the value it returns is of interest
                pair seen{ ~0ull, ~0ull };
                value.compare_exchange_weak(seen, seen);
                torn.fetch_add(seen.a != seen.b);

                pair current = value.load(mo::relaxed);
                torn.fetch_add(current.a != current.b);
                while (!value.compare_exchange_weak(current, pair{ current.a + 1, current.b + 1 }))
                {
                    torn.fetch_add(current.a != current.b);
                }
                ++added;
            }
        });
    }
    for (std::thread& t : threads)
    {
        t.join();
    }

    VX_CHECK(torn.load() == 0);
    VX_CHECK(value.load().a == static_cast<std::uint64_t>(added.load()));
}

#endif // defined(__SIZEOF_INT128__)

//=============================================================================
// atomic<T>: construction, load / store / exchange, orders
//=============================================================================

VX_TEST_CASE(atomic_basic_integral)
{
    ATOMIC_FOR_EACH_INTEGRAL(
        T,
        check_basic<T>(std::numeric_limits<T>::max(), std::numeric_limits<T>::min(), static_cast<T>(1)));

    VX_SECTION("constructed values survive unchanged");
    {
        ATOMIC_FOR_EACH_INTEGRAL(
            T,
            bool ok = true;
            for (std::size_t i = 0; i < edge_values<T>::count; ++i) {
                const atom<T> x(edge_values<T>::list[i]);
                ok = ok && (x.load() == edge_values<T>::list[i]);
            } VX_CHECK(ok));
    }
}

VX_TEST_CASE(atomic_basic_bool)
{
    VX_SECTION("generic");
    {
        check_basic<bool>(true, false, false);
        check_basic<bool>(false, true, true);
    }

    VX_SECTION("toggle");
    {
        atom<bool> flag(false);
        VX_CHECK(!flag.exchange(true));
        VX_CHECK(flag.exchange(false));
        VX_CHECK(!flag.load());
        VX_CHECK(!flag);

        flag.store(true);
        VX_CHECK(flag);
        VX_CHECK(flag.load());
    }

    VX_SECTION("test and set pattern");
    {
        atom<bool> flag(false);

        bool expected = false;
        VX_CHECK(flag.compare_exchange_strong(expected, true)); // acquired
        expected = false;
        VX_CHECK(!flag.compare_exchange_strong(expected, true)); // already held
        VX_CHECK(expected == true);
        flag.store(false, mo::release);
        VX_CHECK(!flag.load(mo::acquire));
    }
}

VX_TEST_CASE(atomic_basic_other_types)
{
    VX_SECTION("float");
    {
        check_basic<float>(1.5f, -2.25f, 3.0f);
        check_basic<float>(std::numeric_limits<float>::max(), std::numeric_limits<float>::lowest(), std::numeric_limits<float>::denorm_min());
    }

    VX_SECTION("double");
    {
        check_basic<double>(1.5, -2.25, 3.0);
        check_basic<double>(std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest(), std::numeric_limits<double>::denorm_min());
    }

    VX_SECTION("floating point is compared bitwise");
    {
        // +0.0 and -0.0 compare equal as numbers but are different bit patterns
        {
            atom<float> x(0.0f);
            float expected = -0.0f;
            VX_CHECK(!x.compare_exchange_strong(expected, 1.0f));
            VX_CHECK(same(expected, 0.0f));
            VX_CHECK(same(x.load(), 0.0f));

            expected = 0.0f;
            VX_CHECK(x.compare_exchange_strong(expected, 1.0f));
            VX_CHECK(same(x.load(), 1.0f));
        }

        // a NaN matches itself bitwise even though NaN != NaN
        {
            const double nan = std::numeric_limits<double>::quiet_NaN();
            atom<double> x(nan);
            VX_CHECK(same(x.load(), nan));

            double expected = nan;
            VX_CHECK(x.compare_exchange_strong(expected, 2.0));
            VX_CHECK(same(x.load(), 2.0));
        }

        // special values round trip exactly
        {
            atom<double> x(0.0);
            const double specials[] = {
                std::numeric_limits<double>::infinity(),
                -std::numeric_limits<double>::infinity(),
                std::numeric_limits<double>::quiet_NaN(),
                std::numeric_limits<double>::denorm_min(),
                std::numeric_limits<double>::min(),
                -0.0,
            };
            for (const double s : specials)
            {
                x.store(s);
                VX_CHECK(same(x.load(), s));
            }
        }
    }

    VX_SECTION("enum");
    {
        check_basic<color>(color::red, color::green, color::blue);
        check_cas<color>(color::red, color::green, color::blue);
        check_basic<big_enum>(big_enum::low, big_enum::high, big_enum::zero);
        check_cas<big_enum>(big_enum::low, big_enum::high, big_enum::zero);
    }

    VX_SECTION("pointer");
    {
        int buffer[3] = {};
        check_basic<int*>(&buffer[0], &buffer[1], &buffer[2]);
        check_cas<int*>(&buffer[0], &buffer[1], &buffer[2]);

        atom<int*> p(nullptr);
        VX_CHECK(p.load() == nullptr);
        p.store(&buffer[1]);
        VX_CHECK(p.load() == &buffer[1]);
        VX_CHECK(*p.load() == 0);

        int* expected = nullptr;
        VX_CHECK(!p.compare_exchange_strong(expected, &buffer[2]));
        VX_CHECK(expected == &buffer[1]);

        // function pointers and void pointers
        atom<void*> vp(nullptr);
        vp.store(buffer);
        VX_CHECK(vp.load() == static_cast<void*>(buffer));
    }

    VX_SECTION("small struct (2 bytes)");
    {
        check_basic<pair16>(pair16{ 1, 2 }, pair16{ 255, 0 }, pair16{ 9, 9 });
        check_cas<pair16>(pair16{ 1, 2 }, pair16{ 255, 0 }, pair16{ 9, 9 });
    }

    VX_SECTION("struct (8 bytes)");
    {
        check_basic<pair64>(pair64{ 1, -2 }, pair64{ std::numeric_limits<int32_t>::max(), std::numeric_limits<int32_t>::min() }, pair64{ -1, -1 });
        check_cas<pair64>(pair64{ 1, -2 }, pair64{ std::numeric_limits<int32_t>::max(), std::numeric_limits<int32_t>::min() }, pair64{ -1, -1 });

        // a CAS must not succeed if only one half matches
        atom<pair64> x(pair64{ 1, 2 });
        pair64 expected{ 1, 3 };
        VX_CHECK(!x.compare_exchange_strong(expected, pair64{ 7, 7 }));
        VX_CHECK(same(expected, pair64{ 1, 2 }));
        expected = pair64{ 0, 2 };
        VX_CHECK(!x.compare_exchange_strong(expected, pair64{ 7, 7 }));
        VX_CHECK(same(expected, pair64{ 1, 2 }));
    }

    // sizeof(rgb3) == 3 is not a native size, so the owner stores it padded.
    // The padding must never make equal values compare different.
    VX_SECTION("padded struct (3 bytes)");
    {
        check_basic<rgb3>(rgb3{ 1, 2, 3 }, rgb3{ 255, 0, 128 }, rgb3{ 9, 9, 9 });
        check_cas<rgb3>(rgb3{ 1, 2, 3 }, rgb3{ 255, 0, 128 }, rgb3{ 9, 9, 9 });

        atom<rgb3> x(rgb3{ 10, 20, 30 });
        rgb3 expected{ 10, 20, 30 }; // built independently of the stored value
        VX_CHECK(x.compare_exchange_strong(expected, rgb3{ 40, 50, 60 }));
        VX_CHECK(same(x.load(), rgb3{ 40, 50, 60 }));

        // the old value is not left behind in any byte
        expected = rgb3{ 10, 20, 30 };
        VX_CHECK(!x.compare_exchange_strong(expected, rgb3{ 1, 1, 1 }));
        VX_CHECK(same(expected, rgb3{ 40, 50, 60 }));
    }
}

//=============================================================================
// atomic<T>: compare exchange
//=============================================================================

VX_TEST_CASE(atomic_compare_exchange)
{
    VX_SECTION("generic checks");
    {
        ATOMIC_FOR_EACH_INTEGRAL(
            T,
            check_cas<T>(std::numeric_limits<T>::max(), std::numeric_limits<T>::min(), static_cast<T>(1)));
    }

    VX_SECTION("every (current, expected, desired) combination of edge values");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, check_cas_edge_values<T>());
    }

    VX_SECTION("bool");
    {
        check_cas<bool>(true, false, false);
        check_cas<bool>(false, true, true);
    }

    VX_SECTION("float");
    {
        check_cas<float>(1.5f, -2.25f, 3.0f);
        check_cas<double>(1.5, -2.25, 3.0);
    }

    VX_SECTION("failed exchange can be retried with the updated expected value");
    {
        atom<int32_t> x(10);
        int32_t expected = 0;

        // the canonical loop: double the value
        while (!x.compare_exchange_weak(expected, expected * 2))
        {}

        VX_CHECK(x.load() == 20);
    }
}

//=============================================================================
// atomic<T>: integral arithmetic
//=============================================================================

VX_TEST_CASE(atomic_integral_arithmetic)
{
    VX_SECTION("fetch operations (edge values, owner)");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, (check_integral_fetch_ops<T, owner_holder>()));
    }

    VX_SECTION("compound and increment operators (edge values, owner)");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, (check_integral_operators<T, owner_holder>()));
    }

    VX_SECTION("every order on every fetch operation");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, check_fetch_order_matrix<T>());
    }

    VX_SECTION("wraparound is well defined");
    {
        {
            atom<uint8_t> x(255);
            VX_CHECK(x.fetch_add(1) == 255);
            VX_CHECK(x.load() == 0);
            VX_CHECK(x.fetch_sub(1) == 0);
            VX_CHECK(x.load() == 255);
        }
        {
            atom<int8_t> x(127);
            VX_CHECK(x.fetch_add(1) == 127);
            VX_CHECK(x.load() == -128);
            VX_CHECK(x.fetch_sub(1) == -128);
            VX_CHECK(x.load() == 127);
        }
        {
            atom<int16_t> x(std::numeric_limits<int16_t>::max());
            VX_CHECK(++x == std::numeric_limits<int16_t>::min());
            VX_CHECK(--x == std::numeric_limits<int16_t>::max());
        }
        {
            atom<int32_t> x(std::numeric_limits<int32_t>::max());
            VX_CHECK(x++ == std::numeric_limits<int32_t>::max());
            VX_CHECK(x.load() == std::numeric_limits<int32_t>::min());
            VX_CHECK(x-- == std::numeric_limits<int32_t>::min());
            VX_CHECK(x.load() == std::numeric_limits<int32_t>::max());
        }
        {
            atom<int64_t> x(std::numeric_limits<int64_t>::max());
            VX_CHECK(x.fetch_add(1) == std::numeric_limits<int64_t>::max());
            VX_CHECK(x.load() == std::numeric_limits<int64_t>::min());
            VX_CHECK(x.fetch_sub(1) == std::numeric_limits<int64_t>::min());
            VX_CHECK(x.load() == std::numeric_limits<int64_t>::max());
        }
        {
            atom<uint64_t> x(std::numeric_limits<uint64_t>::max());
            VX_CHECK(++x == 0);
            VX_CHECK(--x == std::numeric_limits<uint64_t>::max());
        }
    }

    VX_SECTION("subtracting the minimum value (negation overflows)");
    {
        {
            atom<int32_t> x(0);
            VX_CHECK(x.fetch_sub(std::numeric_limits<int32_t>::min()) == 0);
            VX_CHECK(x.load() == std::numeric_limits<int32_t>::min());
        }
        {
            atom<int8_t> x(0);
            VX_CHECK(x.fetch_sub(std::numeric_limits<int8_t>::min()) == 0);
            VX_CHECK(x.load() == std::numeric_limits<int8_t>::min());
        }
        {
            atom<int64_t> x(-1);
            VX_CHECK(x.fetch_sub(std::numeric_limits<int64_t>::min()) == -1);
            VX_CHECK(x.load() == std::numeric_limits<int64_t>::max());
        }
        {
            atom<int16_t> x(std::numeric_limits<int16_t>::min());
            VX_CHECK(x.fetch_sub(std::numeric_limits<int16_t>::min()) == std::numeric_limits<int16_t>::min());
            VX_CHECK(x.load() == 0);
        }
    }

    VX_SECTION("bitwise identities");
    {
        atom<uint32_t> x(0xF0F0F0F0u);

        VX_CHECK(x.fetch_and(0xFFFFFFFFu) == 0xF0F0F0F0u); // and with ones: no change
        VX_CHECK(x.load() == 0xF0F0F0F0u);

        VX_CHECK(x.fetch_or(0u) == 0xF0F0F0F0u); // or with zero: no change
        VX_CHECK(x.load() == 0xF0F0F0F0u);

        VX_CHECK(x.fetch_xor(0u) == 0xF0F0F0F0u); // xor with zero: no change
        VX_CHECK(x.load() == 0xF0F0F0F0u);

        VX_CHECK(x.fetch_xor(0xFFFFFFFFu) == 0xF0F0F0F0u); // xor with ones: invert
        VX_CHECK(x.load() == 0x0F0F0F0Fu);

        VX_CHECK(x.fetch_and(0u) == 0x0F0F0F0Fu); // and with zero: clear
        VX_CHECK(x.load() == 0u);

        VX_CHECK(x.fetch_or(0xFFFFFFFFu) == 0u); // or with ones: set
        VX_CHECK(x.load() == 0xFFFFFFFFu);

        const uint32_t self = x.load();
        VX_CHECK(x.fetch_xor(self) == 0xFFFFFFFFu); // xor with itself: zero
        VX_CHECK(x.load() == 0u);
    }

    VX_SECTION("sign bit handling for signed types");
    {
        atom<int8_t> x(-1);
        VX_CHECK(x.fetch_and(static_cast<int8_t>(0x0F)) == -1);
        VX_CHECK(x.load() == 0x0F);

        VX_CHECK(x.fetch_or(static_cast<int8_t>(0x80)) == 0x0F);
        VX_CHECK(x.load() == static_cast<int8_t>(0x8F));
        VX_CHECK(x.load() < 0);

        VX_CHECK(x.fetch_xor(static_cast<int8_t>(0x80)) == static_cast<int8_t>(0x8F));
        VX_CHECK(x.load() == 0x0F);
        VX_CHECK(x.load() > 0);
    }

    VX_SECTION("operators return the new value, fetch returns the old one");
    {
        atom<int32_t> x(10);

        VX_CHECK((x += 5) == 15);
        VX_CHECK((x -= 3) == 12);
        VX_CHECK((x &= 0x6) == 4);
        VX_CHECK((x |= 0x9) == 13);
        VX_CHECK((x ^= 0xF) == 2);

        VX_CHECK(x.fetch_add(5) == 2);
        VX_CHECK(x.fetch_sub(5) == 7);
        VX_CHECK(x++ == 2);
        VX_CHECK(++x == 4);
        VX_CHECK(x-- == 4);
        VX_CHECK(--x == 2);
        VX_CHECK(x.load() == 2);
    }

    VX_SECTION("operations commute with the implicit conversion");
    {
        atom<uint16_t> x(1000);
        const uint16_t value = x;
        VX_CHECK(value == 1000);
        VX_CHECK(x == 1000);
        x += 24;
        VX_CHECK(x == 1024);
        VX_CHECK(static_cast<int>(x) + 1 == 1025);
    }
}

//=============================================================================
// atomic_ref<T>
//=============================================================================

VX_TEST_CASE(atomic_ref_basic)
{
    VX_SECTION("integral");
    {
        ATOMIC_FOR_EACH_INTEGRAL(
            T,
            check_ref_basic<T>(std::numeric_limits<T>::max(), std::numeric_limits<T>::min(), static_cast<T>(1)));
    }

    VX_SECTION("bool");
    {
        check_ref_basic<bool>(true, false, false);
    }

    VX_SECTION("float / double");
    {
        check_ref_basic<float>(1.5f, -2.25f, 3.0f);
        check_ref_basic<double>(1.5, -2.25, 3.0);
    }

    VX_SECTION("enum");
    {
        check_ref_basic<color>(color::red, color::green, color::blue);
    }

    VX_SECTION("pointer");
    {
        int buffer[3] = {};
        check_ref_basic<int*>(&buffer[0], &buffer[1], &buffer[2]);
    }

    VX_SECTION("structs");
    {
        check_ref_basic<pair16>(pair16{ 1, 2 }, pair16{ 255, 0 }, pair16{ 9, 9 });
        check_ref_basic<pair64>(pair64{ 1, -2 }, pair64{ 7, 7 }, pair64{ -1, -1 });
    }

    VX_SECTION("works on array elements and struct members");
    {
        alignas(aref<int32_t>::required_alignment) int32_t values[4] = { 1, 2, 3, 4 };

        for (int32_t& v : values)
        {
            aref<int32_t> r(v);
            r.fetch_add(10);
        }
        VX_CHECK(values[0] == 11);
        VX_CHECK(values[1] == 12);
        VX_CHECK(values[2] == 13);
        VX_CHECK(values[3] == 14);

        struct holder
        {
            alignas(aref<uint64_t>::required_alignment) uint64_t counter;
        };

        holder h{ 5 };
        aref<uint64_t> r(h.counter);
        r += 5;
        VX_CHECK(h.counter == 10);
    }
}

VX_TEST_CASE(atomic_ref_arithmetic)
{
    VX_SECTION("fetch operations (edge values)");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, (check_integral_fetch_ops<T, ref_holder>()));
    }

    VX_SECTION("compound and increment operators (edge values)");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, (check_integral_operators<T, ref_holder>()));
    }

    VX_SECTION("wraparound on the referenced object");
    {
        uint8_t u8 = 255;
        aref<uint8_t> r8(u8);
        VX_CHECK(r8.fetch_add(1) == 255);
        VX_CHECK(u8 == 0);

        alignas(aref<int32_t>::required_alignment) int32_t i32 = std::numeric_limits<int32_t>::max();
        aref<int32_t> r32(i32);
        VX_CHECK(++r32 == std::numeric_limits<int32_t>::min());
        VX_CHECK(i32 == std::numeric_limits<int32_t>::min());
    }
}

//=============================================================================
// free functions
//=============================================================================

VX_TEST_CASE(atomic_free_functions)
{
    VX_SECTION("integral");
    {
        ATOMIC_FOR_EACH_INTEGRAL(
            T,
            check_free_basic<T>(std::numeric_limits<T>::max(), std::numeric_limits<T>::min(), static_cast<T>(1)));
    }

    VX_SECTION("integral arithmetic (edge values)");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, (check_integral_fetch_ops<T, free_holder>()));
    }

    VX_SECTION("bool");
    {
        check_free_basic<bool>(true, false, false);
    }

    VX_SECTION("float / double");
    {
        check_free_basic<float>(1.5f, -2.25f, 3.0f);
        check_free_basic<double>(1.5, -2.25, 3.0);
    }

    VX_SECTION("enum");
    {
        check_free_basic<color>(color::red, color::green, color::blue);
    }

    VX_SECTION("pointer");
    {
        int buffer[3] = {};
        check_free_basic<int*>(&buffer[0], &buffer[1], &buffer[2]);
    }

    VX_SECTION("structs");
    {
        check_free_basic<pair16>(pair16{ 1, 2 }, pair16{ 255, 0 }, pair16{ 9, 9 });
        check_free_basic<pair64>(pair64{ 1, -2 }, pair64{ 7, 7 }, pair64{ -1, -1 });
    }

    VX_SECTION("every order on every fetch operation");
    {
        alignas(8) uint32_t value = 0;

        for (const cpu_mo o : cpu_rmw_orders)
        {
            cpu::atomic::store(&value, 5u);
            VX_CHECK(cpu::atomic::fetch_add(&value, 3u, o) == 5u);
            VX_CHECK(cpu::atomic::fetch_sub(&value, 1u, o) == 8u);
            VX_CHECK(cpu::atomic::fetch_and(&value, 6u, o) == 7u);
            VX_CHECK(cpu::atomic::fetch_or(&value, 9u, o) == 6u);
            VX_CHECK(cpu::atomic::fetch_xor(&value, 3u, o) == 15u);
            VX_CHECK(value == 12u);
        }
    }

    VX_SECTION("free functions and atomic_ref see the same object");
    {
        alignas(aref<uint64_t>::required_alignment) uint64_t value = 0;
        aref<uint64_t> r(value);

        cpu::atomic::store(&value, static_cast<uint64_t>(0x0123456789ABCDEFull));
        VX_CHECK(r.load() == 0x0123456789ABCDEFull);

        r.store(0xFEDCBA9876543210ull);
        VX_CHECK(cpu::atomic::load(&value) == 0xFEDCBA9876543210ull);

        VX_CHECK(cpu::atomic::fetch_add(&value, static_cast<uint64_t>(1)) == 0xFEDCBA9876543210ull);
        VX_CHECK(r.load() == 0xFEDCBA9876543211ull);
    }
}

//=============================================================================
// concurrency
//=============================================================================

VX_TEST_CASE(atomic_concurrent_arithmetic)
{
    VX_SECTION("fetch_add / fetch_sub / compare_exchange");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, check_concurrent_fetch<T>());
    }

    VX_SECTION("bitwise operations on disjoint bits");
    {
        ATOMIC_FOR_EACH_INTEGRAL(T, check_concurrent_bitops<T>());
    }
}

VX_TEST_CASE(atomic_concurrent_values)
{
    VX_SECTION("no torn reads");
    {
        check_no_torn_values<uint8_t>();
        check_no_torn_values<uint16_t>();
        check_no_torn_values<uint32_t>();
        check_no_torn_values<uint64_t>();
        check_no_torn_values<int64_t>();
    }

    VX_SECTION("exchange hands a token to exactly one thread");
    {
        constexpr int rounds = 5000;

        std::vector<atom<int32_t>> tokens(rounds);
        std::vector<atom<int32_t>> winners(rounds);
        for (int r = 0; r < rounds; ++r)
        {
            tokens[static_cast<std::size_t>(r)].store(1);
        }

        run_threads(num_threads, [&](int)
            {
            for (int r = 0; r < rounds; ++r)
            {
                if (tokens[static_cast<std::size_t>(r)].exchange(0) == 1)
                {
                    winners[static_cast<std::size_t>(r)].fetch_add(1);
                }
            } });

        bool ok = true;
        for (int r = 0; r < rounds; ++r)
        {
            ok = ok && (winners[static_cast<std::size_t>(r)].load() == 1);
            ok = ok && (tokens[static_cast<std::size_t>(r)].load() == 0);
        }
        VX_CHECK(ok);
    }

    VX_SECTION("compare_exchange hands a token to exactly one thread");
    {
        constexpr int rounds = 5000;

        std::vector<atom<int32_t>> slots(rounds);
        std::vector<atom<int32_t>> winners(rounds);

        run_threads(num_threads, [&](int tid)
            {
            for (int r = 0; r < rounds; ++r)
            {
                int32_t expected = 0;
                if (slots[static_cast<std::size_t>(r)].compare_exchange_strong(expected, tid + 1))
                {
                    winners[static_cast<std::size_t>(r)].fetch_add(1);
                }
            } });

        bool ok = true;
        for (int r = 0; r < rounds; ++r)
        {
            const int32_t owner = slots[static_cast<std::size_t>(r)].load();
            ok = ok && (winners[static_cast<std::size_t>(r)].load() == 1);
            ok = ok && (owner >= 1 && owner <= num_threads);
        }
        VX_CHECK(ok);
    }

    VX_SECTION("atomic_ref and free functions mixed on one object");
    {
        alignas(8) uint32_t counter32 = 0;
        alignas(8) uint64_t counter64 = 0;

        run_threads(num_threads, [&](int tid)
            {
            aref<uint32_t> r32(counter32);
            aref<uint64_t> r64(counter64);

            for (int i = 0; i < iterations; ++i)
            {
                if (tid % 2 == 0)
                {
                    r32.fetch_add(1);
                    r64.fetch_add(1);
                }
                else
                {
                    cpu::atomic::fetch_add(&counter32, static_cast<uint32_t>(1));
                    cpu::atomic::fetch_add(&counter64, static_cast<uint64_t>(1));
                }
            } });

        const std::uint64_t total = static_cast<std::uint64_t>(num_threads) * static_cast<std::uint64_t>(iterations);
        VX_CHECK(counter32 == static_cast<uint32_t>(total));
        VX_CHECK(counter64 == total);
    }
}

VX_TEST_CASE(atomic_concurrent_ordering)
{
    VX_SECTION("exchange spinlock protects plain data");
    {
        atom<int32_t> lock(0);
        int64_t counter = 0; // plain, protected only by the lock
        std::vector<int> errors(static_cast<std::size_t>(num_threads), 0);

        run_threads(num_threads, [&](int tid)
            {
            for (int i = 0; i < iterations; ++i)
            {
                if (!spin_until([&]() { return lock.exchange(1, mo::acquire) == 0; }))
                {
                    ++errors[static_cast<std::size_t>(tid)];
                    return;
                }
                ++counter;
                lock.store(0, mo::release);
            } });

        for (const int e : errors)
        {
            VX_CHECK(e == 0);
        }
        VX_CHECK(counter == static_cast<int64_t>(num_threads) * iterations);
    }

    VX_SECTION("compare_exchange spinlock protects plain data");
    {
        atom<bool> locked(false);
        int64_t counter = 0;
        std::vector<int> errors(static_cast<std::size_t>(num_threads), 0);

        run_threads(num_threads, [&](int tid)
            {
            for (int i = 0; i < iterations; ++i)
            {
                const bool acquired = spin_until([&]() {
                    bool expected = false;
                    return locked.compare_exchange_weak(expected, true, mo::acquire, mo::relaxed);
                });

                if (!acquired)
                {
                    ++errors[static_cast<std::size_t>(tid)];
                    return;
                }
                ++counter;
                locked.store(false, mo::release);
            } });

        for (const int e : errors)
        {
            VX_CHECK(e == 0);
        }
        VX_CHECK(counter == static_cast<int64_t>(num_threads) * iterations);
    }

    VX_SECTION("release / acquire message passing");
    {
        constexpr int rounds = 20000;

        atom<int32_t> turn(0);   // 0: producer's turn, 1: consumer's turn
        int64_t payload[4] = {}; // plain data published by the release store
        std::vector<int> errors(2, 0);

        run_threads(2, [&](int tid)
            {
            for (int r = 1; r <= rounds; ++r)
            {
                if (tid == 0)
                {
                    if (!spin_until([&]() { return turn.load(mo::acquire) == 0; }))
                    {
                        ++errors[0];
                        return;
                    }
                    for (auto& p : payload)
                    {
                        p = r;
                    }
                    turn.store(1, mo::release);
                }
                else
                {
                    if (!spin_until([&]() { return turn.load(mo::acquire) == 1; }))
                    {
                        ++errors[1];
                        return;
                    }
                    for (const auto& p : payload)
                    {
                        if (p != r)
                        {
                            ++errors[1];
                        }
                    }
                    turn.store(0, mo::release);
                }
            } });

        VX_CHECK(errors[0] == 0);
        VX_CHECK(errors[1] == 0);
    }

    VX_SECTION("seq_cst store buffering (never both zero)");
    {
        constexpr int rounds = 50000;

        std::vector<atom<int32_t>> xs(rounds);
        std::vector<atom<int32_t>> ys(rounds);
        std::vector<int32_t> r1(rounds, -1);
        std::vector<int32_t> r2(rounds, -1);

        run_threads(2, [&](int tid)
            {
            for (int r = 0; r < rounds; ++r)
            {
                const std::size_t i = static_cast<std::size_t>(r);
                if (tid == 0)
                {
                    xs[i].store(1, mo::seq_cst);
                    r1[i] = ys[i].load(mo::seq_cst);
                }
                else
                {
                    ys[i].store(1, mo::seq_cst);
                    r2[i] = xs[i].load(mo::seq_cst);
                }
            } });

        bool ok = true;
        for (int r = 0; r < rounds; ++r)
        {
            const std::size_t i = static_cast<std::size_t>(r);
            ok = ok && !(r1[i] == 0 && r2[i] == 0);
        }
        VX_CHECK(ok);
    }

    VX_SECTION("stop flag");
    {
        atom<bool> stop(false);
        atom<int32_t> spins(0);

        std::thread worker([&]()
            {
            while (!stop.load(mo::acquire))
            {
                spins.fetch_add(1, mo::relaxed);
                std::this_thread::yield();
            } });

        VX_CHECK(spin_until([&]()
            { return spins.load(mo::relaxed) > 0; }));
        stop.store(true, mo::release);
        worker.join();

        VX_CHECK(stop.load());
        VX_CHECK(spins.load() > 0);
    }
}

//=============================================================================
// fences
//=============================================================================

namespace {

// One side publishes with a release store (or a release fence + relaxed store),
// the other waits with an acquire load (or a relaxed load + acquire fence).
// The payload is plain data, so a fence that doesn't synchronize shows up as
// stale reads (on weakly ordered hardware) or a data race.
void check_fence_message_passing(bool release_fence, bool acquire_fence, mo publish_order = mo::release, mo subscribe_order = mo::acquire)
{
    constexpr int rounds = 20000;

    atom<int32_t> turn(0); // 0: producer's turn, 1: consumer's turn
    int64_t payload[4] = {};
    std::vector<int> errors(2, 0);

    auto publish = [&](int32_t next)
    {
        if (release_fence)
        {
            atomic::thread_fence(publish_order);
            turn.store(next, mo::relaxed);
        }
        else
        {
            turn.store(next, mo::release);
        }
    };

    auto wait_for = [&](int32_t value)
    {
        if (acquire_fence)
        {
            const bool ok = spin_until([&]()
                { return turn.load(mo::relaxed) == value; });
            atomic::thread_fence(subscribe_order);
            return ok;
        }
        return spin_until([&]()
            { return turn.load(mo::acquire) == value; });
    };

    run_threads(2, [&](int tid)
        {
        for (int r = 1; r <= rounds; ++r)
        {
            if (tid == 0)
            {
                if (!wait_for(0))
                {
                    ++errors[0];
                    return;
                }
                for (auto& p : payload)
                {
                    p = r;
                }
                publish(1);
            }
            else
            {
                if (!wait_for(1))
                {
                    ++errors[1];
                    return;
                }
                for (const auto& p : payload)
                {
                    if (p != r)
                    {
                        ++errors[1];
                    }
                }
                publish(0);
            }
        } });

    VX_CHECK(errors[0] == 0);
    VX_CHECK(errors[1] == 0);
}

} // namespace

VX_TEST_CASE(atomic_fences)
{
    VX_SECTION("signatures");
    {
        VX_STATIC_CHECK(noexcept(atomic::thread_fence(mo::seq_cst)));
        VX_STATIC_CHECK(noexcept(atomic::signal_fence(mo::seq_cst)));
        VX_STATIC_CHECK(std::is_same<decltype(atomic::thread_fence(mo::seq_cst)), void>::value);
        VX_STATIC_CHECK(std::is_same<decltype(atomic::signal_fence(mo::seq_cst)), void>::value);
    }

    VX_SECTION("every order is accepted");
    {
        for (const mo o : rmw_orders) // all six orders
        {
            atomic::thread_fence(o);
            atomic::signal_fence(o);
        }
    }

    VX_SECTION("fences do not disturb surrounding values");
    {
        for (const mo o : rmw_orders)
        {
            atom<uint32_t> x(0x12345678u);
            int plain = 42;

            atomic::thread_fence(o);
            VX_CHECK(x.load(mo::relaxed) == 0x12345678u);

            x.store(0x9ABCDEF0u, mo::relaxed);
            atomic::signal_fence(o);
            atomic::thread_fence(o);
            VX_CHECK(x.load(mo::relaxed) == 0x9ABCDEF0u);
            VX_CHECK(plain == 42);

            VX_CHECK(x.fetch_add(1, mo::relaxed) == 0x9ABCDEF0u);
            atomic::thread_fence(o);
            VX_CHECK(x.load(mo::relaxed) == 0x9ABCDEF1u);
        }
    }

    VX_SECTION("repeated fences in a tight loop");
    {
        atom<int32_t> x(0);
        for (int i = 0; i < 100000; ++i)
        {
            x.fetch_add(1, mo::relaxed);
            atomic::thread_fence(mo::seq_cst);
            atomic::signal_fence(mo::acq_rel);
        }
        VX_CHECK(x.load() == 100000);
    }
}

VX_TEST_CASE(atomic_fence_ordering)
{
    // Weakly ordered hardware (ARM, POWER) is where these can actually fail.
    // On x86 the fence-to-fence cases pass even if the fence is only a compiler
    // barrier; the store buffering test below is the one x86 can catch.

    VX_SECTION("release fence + relaxed store -> relaxed load + acquire fence");
    {
        check_fence_message_passing(true, true);
    }

    VX_SECTION("release fence + relaxed store -> acquire load");
    {
        check_fence_message_passing(true, false);
    }

    VX_SECTION("release store -> relaxed load + acquire fence");
    {
        check_fence_message_passing(false, true);
    }

    VX_SECTION("acq_rel fences on both sides");
    {
        check_fence_message_passing(true, true, mo::acq_rel, mo::acq_rel);
    }

    VX_SECTION("seq_cst fences on both sides");
    {
        check_fence_message_passing(true, true, mo::seq_cst, mo::seq_cst);
    }

    // Both threads store, fence, then load the other's flag. With seq_cst
    // fences at least one of them must see the other's store. Without a real
    // full barrier this fails on x86 as well (store buffering).
    VX_SECTION("seq_cst fences prevent store buffering");
    {
        constexpr int rounds = 100000;

        std::vector<atom<int32_t>> xs(rounds);
        std::vector<atom<int32_t>> ys(rounds);
        std::vector<int32_t> r1(rounds, -1);
        std::vector<int32_t> r2(rounds, -1);

        run_threads(2, [&](int tid)
            {
            for (int r = 0; r < rounds; ++r)
            {
                const std::size_t i = static_cast<std::size_t>(r);
                if (tid == 0)
                {
                    xs[i].store(1, mo::relaxed);
                    atomic::thread_fence(mo::seq_cst);
                    r1[i] = ys[i].load(mo::relaxed);
                }
                else
                {
                    ys[i].store(1, mo::relaxed);
                    atomic::thread_fence(mo::seq_cst);
                    r2[i] = xs[i].load(mo::relaxed);
                }
            } });

        bool ok = true;
        for (int r = 0; r < rounds; ++r)
        {
            const std::size_t i = static_cast<std::size_t>(r);
            ok = ok && !(r1[i] == 0 && r2[i] == 0);
        }
        VX_CHECK(ok);
    }

    // Same shape with one fence and one seq_cst RMW: the fence must order
    // against the RMW's total-order position too.
    VX_SECTION("seq_cst fence against seq_cst exchange");
    {
        constexpr int rounds = 50000;

        std::vector<atom<int32_t>> xs(rounds);
        std::vector<atom<int32_t>> ys(rounds);
        std::vector<int32_t> r1(rounds, -1);
        std::vector<int32_t> r2(rounds, -1);

        run_threads(2, [&](int tid)
            {
            for (int r = 0; r < rounds; ++r)
            {
                const std::size_t i = static_cast<std::size_t>(r);
                if (tid == 0)
                {
                    xs[i].store(1, mo::relaxed);
                    atomic::thread_fence(mo::seq_cst);
                    r1[i] = ys[i].load(mo::relaxed);
                }
                else
                {
                    ys[i].exchange(1, mo::seq_cst);
                    r2[i] = xs[i].load(mo::seq_cst);
                }
            } });

        bool ok = true;
        for (int r = 0; r < rounds; ++r)
        {
            const std::size_t i = static_cast<std::size_t>(r);
            ok = ok && !(r1[i] == 0 && r2[i] == 0);
        }
        VX_CHECK(ok);
    }
}

#undef ATOMIC_FOR_EACH_INTEGRAL

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
