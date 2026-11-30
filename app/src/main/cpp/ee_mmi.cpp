#include "ee_mmi.h"
namespace ps2::mmi {
namespace { Vec128 bitop(Vec128 a,Vec128 b,uint64_t(*f)(uint64_t,uint64_t)){return {f(a[0],b[0]),f(a[1],b[1])};}
uint64_t andf(uint64_t a,uint64_t b){return a&b;} uint64_t orf(uint64_t a,uint64_t b){return a|b;} uint64_t xorf(uint64_t a,uint64_t b){return a^b;} uint64_t norf(uint64_t a,uint64_t b){return ~(a|b);}
}
Vec128 paddw(Vec128 a,Vec128 b){Vec128 r{};for(int i=0;i<4;i++){uint32_t x=uint32_t(a[i/2]>>(32*(i%2))),y=uint32_t(b[i/2]>>(32*(i%2)));uint32_t z=x+y;r[i/2]|=uint64_t(z)<<(32*(i%2));}return r;}
Vec128 psubw(Vec128 a,Vec128 b){Vec128 r{};for(int i=0;i<4;i++){uint32_t x=uint32_t(a[i/2]>>(32*(i%2))),y=uint32_t(b[i/2]>>(32*(i%2)));uint32_t z=x-y;r[i/2]|=uint64_t(z)<<(32*(i%2));}return r;}
Vec128 pand(Vec128 a,Vec128 b){return bitop(a,b,andf);} Vec128 por(Vec128 a,Vec128 b){return bitop(a,b,orf);} Vec128 pxor(Vec128 a,Vec128 b){return bitop(a,b,xorf);} Vec128 pnor(Vec128 a,Vec128 b){return bitop(a,b,norf);}
}