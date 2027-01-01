// Code size of the hash containers. This is compiled, not run: every function has one
// call, so the size of the function and of what it uses is what that call costs.
//
//     python test/size.py test/src/vertex_test/core/size_hash.cpp
//     python test/size.py test/src/vertex_test/core/size_hash.cpp HEAD
//
// The second compares with the last commit.

#include "vertex/config/attributes.hpp"
#include "vertex/core/container/hash_map.hpp"
#include "vertex/core/container/hash_set.hpp"

namespace size_of {

template <typename Set>
struct set_calls
{
    VX_NO_INLINE static bool contains(const Set& s, int k)
    {
        return s.contains(k);
    }

    VX_NO_INLINE static bool insert(Set& s, int k)
    {
        return s.insert(k).inserted;
    }

    VX_NO_INLINE static bool erase(Set& s, int k)
    {
        return s.erase(k);
    }

    VX_NO_INLINE static void destroy(Set& s)
    {
        s.~Set();
    }
};

template <typename Map>
struct map_calls
{
    VX_NO_INLINE static int* get(Map& m, int k)
    {
        return m.get(k);
    }

    VX_NO_INLINE static int& subscript(Map& m, int k)
    {
        return m[k];
    }
};

template struct set_calls<vx::flat_set<int>>;
template struct set_calls<vx::node_set<int>>;
template struct map_calls<vx::flat_map<int, int>>;
template struct map_calls<vx::node_map<int, int>>;

} // namespace size_of
