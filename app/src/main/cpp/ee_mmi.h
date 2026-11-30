#pragma once
#include <array>
#include <cstdint>
namespace ps2::mmi {
using Vec128=std::array<uint64_t,2>;
Vec128 paddw(Vec128 a,Vec128 b);
Vec128 psubw(Vec128 a,Vec128 b);
Vec128 pand(Vec128 a,Vec128 b);
Vec128 por(Vec128 a,Vec128 b);
Vec128 pxor(Vec128 a,Vec128 b);
Vec128 pnor(Vec128 a,Vec128 b);
}