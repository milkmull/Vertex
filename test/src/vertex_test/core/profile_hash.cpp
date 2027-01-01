// Compares vx::flat_set / node_set and the maps with std::unordered_set / unordered_map.
// Build in Release.
//
// A sample is one pass over all elements, so times are for n operations. A call of the
// profiler per element would cost more than some of the operations.
//
// "std" uses std::hash: for integers the identity with GCC and Clang, FNV-1a with MSVC.
// "std+hash" uses the hash of vx, so the difference to vx is only the table.

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "vertex/core/container/hash_map.hpp"
#include "vertex/core/container/hash_set.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;

// what vx::hash does for the strings of vx
struct bytes_hash
{
    using is_avalanching = void;

    size_t operator()(const std::string& s) const noexcept
    {
        return vx::hashing::hash_bytes(s.data(), s.size());
    }
};

struct cached : vx::node_hash_options
{
    static constexpr bool cache_hash = true;
};

// different values, in no order
std::vector<uint64_t> random_keys(size_t n, uint64_t state)
{
    std::vector<uint64_t> keys(n);
    for (uint64_t& k : keys)
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        k = state;
    }
    return keys;
}

std::vector<std::string> to_strings(const std::vector<uint64_t>& values)
{
    std::vector<std::string> out;
    for (const uint64_t v : values)
    {
        out.push_back("some/common/prefix/" + std::to_string(v));
    }
    return out;
}

// Lookups use another order than the inserts. Otherwise they would walk through the
// nodes in the order they were allocated, which is unusually fast.
template <typename Key>
std::vector<Key> shuffled(std::vector<Key> keys)
{
    uint64_t state = 88172645463325252ull;
    for (size_t i = keys.size(); i > 1; --i)
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        std::swap(keys[i - 1], keys[static_cast<size_t>(state % i)]);
    }
    return keys;
}

// something that has to be read from the element
size_t weight(uint64_t v)
{
    return static_cast<size_t>(v);
}

size_t weight(const std::string& s)
{
    return s.size();
}

template <typename Set, typename Key>
void profile_set(vx::test::profiler& prof, const std::string& label, const std::string& type, const std::vector<Key>& keys, const std::vector<Key>& missing)
{
    const size_t passes = 200000 / keys.size() + 1;
    const auto run = [&](const char* op, auto body)
    {
        prof.run(type + " " + op + " x" + std::to_string(keys.size()) + " [" + label + "]", passes, [&](size_t)
            { return body(); });
    };

    // also creates, grows and destroys the table
    run("insert", [&]
        {
        Set set;
        for (const Key& k : keys)
        {
            set.insert(k);
        }
        return set.size(); });

    const std::vector<Key> lookups = shuffled(keys);
    Set set(keys.begin(), keys.end());

    run("find", [&]
        {
        size_t found = 0;
        for (const Key& k : lookups)
        {
            found += set.find(k) != set.end();
        }
        return found; });

    run("find missing", [&]
        {
        size_t found = 0;
        for (const Key& k : missing)
        {
            found += set.find(k) != set.end();
        }
        return found; });

    run("iterate", [&]
        {
        size_t total = 0;
        for (const Key& k : set)
        {
            total += weight(k);
        }
        return total; });

    // last, because it changes the order of the nodes in memory
    run("erase + insert", [&]
        {
        for (const Key& k : lookups)
        {
            set.erase(k);
            set.insert(k);
        }
        return set.size(); });
}

} // namespace

int main()
{
    vx::test::profiler prof;
    prof.start("profile_hash.csv");

    for (const size_t n : { size_t(12), size_t(1000), size_t(100000) })
    {
        using std_set = std::unordered_set<uint64_t>;
        using std_mixed = std::unordered_set<uint64_t, vx::hash<uint64_t>>;
        const auto keys = random_keys(n, 88172645463325252ull);
        const auto missing = random_keys(n, 1234567ull);
        profile_set<std_set>(prof, "std", "u64", keys, missing);
        profile_set<std_mixed>(prof, "std+hash", "u64", keys, missing);
        profile_set<vx::flat_set<uint64_t>>(prof, "flat", "u64", keys, missing);
        profile_set<vx::node_set<uint64_t>>(prof, "node", "u64", keys, missing);

        using eq = vx::equal_to<std::string>;
        using alloc = vx::mem::default_allocator<std::string>;
        const auto names = to_strings(keys);
        const auto missing_names = to_strings(missing);
        profile_set<std::unordered_set<std::string>>(prof, "std", "string", names, missing_names);
        profile_set<std::unordered_set<std::string, bytes_hash>>(prof, "std+hash", "string", names, missing_names);
        profile_set<vx::flat_set<std::string, bytes_hash>>(prof, "flat", "string", names, missing_names);
        profile_set<vx::node_set<std::string, bytes_hash>>(prof, "node", "string", names, missing_names);
        profile_set<vx::node_set<std::string, bytes_hash, eq, alloc, cached>>(prof, "node cached", "string", names, missing_names);
    }

    prof.summary();
    return 0;
}
