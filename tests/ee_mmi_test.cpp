#include "ee_mmi.h"
#include <cassert>
#include <iostream>
int main(){using namespace ps2::mmi;
Vec128 a{0x0000000200000001ULL,0x0000000400000003ULL},b{0x0000000600000005ULL,0x0000000800000007ULL};
assert((paddw(a,b)==Vec128{0x0000000800000006ULL,0x0000000c0000000aULL}));
assert((psubw(b,a)==Vec128{0x0000000400000004ULL,0x0000000400000004ULL}));
assert((pand(a,b)==Vec128{0x0000000200000001ULL,0x0000000000000003ULL}));
assert((por(a,b)==Vec128{0x0000000600000005ULL,0x0000000c00000007ULL}));
assert((pxor(a,b)==Vec128{0x0000000400000004ULL,0x0000000c00000004ULL}));
assert((pnor(a,b)==Vec128{~0x0000000600000005ULL,~0x0000000c00000007ULL}));
// Explicit lane-local wraparound vectors; carries must not leak across 32-bit lanes.
Vec128 edgeA{0xffffffff00000001ULL,0x7fffffff80000000ULL};
Vec128 edgeB{0x0000000100000001ULL,0x0000000180000000ULL};
assert((paddw(edgeA,edgeB)==Vec128{0x0000000000000002ULL,0x8000000000000000ULL}));
assert((psubw(edgeA,edgeB)==Vec128{0xfffffffe00000000ULL,0x7ffffffe00000000ULL}));
assert((pand(edgeA,edgeB)==Vec128{0x0000000100000001ULL,0x0000000180000000ULL}));
assert((pxor(edgeA,edgeB)==Vec128{0xfffffffe00000000ULL,0x7ffffffe00000000ULL}));
std::cout<<"MMI lane tests passed\\n";}