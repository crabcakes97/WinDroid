#include "../src/memory_policy.hpp"
#include <cassert>
#include <cstdio>
using namespace pn::budget::memory_policy;
int main() {
    assert(parse_reserve(nullptr) == 0);
    for (auto bad : {"", "-1", "400", "30000", "2048x", "9999999999999999999999999"})
        assert(parse_reserve(bad) == 0);
    assert(parse_reserve("2048") == 2048);
    assert(parse_reserve("0") == 0);
    assert(reserve(12*1024*mib, 0) == (12*1024*mib)/10);
    assert(reserve(24*1024*mib, 0) == 1536*mib);
    assert(reserve(3*1024*mib, 3072) == 1024*mib);
    assert(reserve(12*1024*mib, 2048) == 2048*mib);
    assert(!short_of_memory(12*1024*mib, 2048*mib, 0, 0, 2048));
    assert(short_of_memory(12*1024*mib, 2047*mib, 0, 0, 2048));
    assert(short_of_memory(12*1024*mib, 3072*mib, 1024*mib, 100*mib, 0));
    assert(!short_of_memory(0, 0, 0, 0, 2048));
    std::puts("Memory reserve and pressure safeguards passed");
}
