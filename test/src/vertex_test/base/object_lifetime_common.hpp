#pragma once

// Types shared by the object lifetime tests of base and core.

namespace {

struct counters
{
    int ctor = 0;
    int copy = 0;
    int move = 0;
    int dtor = 0;

    void reset()
    {
        *this = counters();
    }
};

counters g_counts;

struct tracked
{
    int value;

    tracked() : value(-1)
    { ++g_counts.ctor; }
    explicit tracked(const int v) : value(v)
    { ++g_counts.ctor; }
    tracked(const tracked& o) : value(o.value)
    { ++g_counts.copy; }
    tracked(tracked&& o) noexcept : value(o.value)
    {
        o.value = -2;
        ++g_counts.move;
    }
    ~tracked()
    { ++g_counts.dtor; }
};

struct three
{
    int a;
    double b;
    char c;
    three(const int a_, const double b_, const char c_) : a(a_), b(b_), c(c_)
    {}
};

struct trivial_pair
{
    int a;
    int b;
};

} // namespace
