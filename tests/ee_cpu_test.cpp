#include "ee_cpu.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
using namespace ps2::ee;

static uint32_t i(unsigned op, unsigned rs, unsigned rt, int imm) {
    return (op << 26) | (rs << 21) | (rt << 16) |
           static_cast<uint16_t>(imm);
}
static uint32_t r(unsigned rs, unsigned rt, unsigned rd, unsigned fn) {
    return (rs << 21) | (rt << 16) | (rd << 11) | fn;
}
static uint32_t mmi(unsigned rs, unsigned rt, unsigned rd, unsigned sa, unsigned fn) {
    return (0x1cu << 26) | (rs << 21) | (rt << 16) | (rd << 11) | (sa << 6) | fn;
}

int main() {
    std::string error;
    CpuState c{};
    uint8_t ram[64]{};

    // 64-bit arithmetic and hard-wired zero register.
    c.gpr[1] = 0x100000001ULL;
    assert(step(c, i(0x19, 1, 2, 7), ram, sizeof(ram), error));
    assert(c.gpr[2] == 0x100000008ULL && c.pc == 4);
    assert(step(c, r(2, 1, 3, 0x2c), ram, sizeof(ram), error));
    assert(c.gpr[3] == 0x200000009ULL && c.gpr[0] == 0);

    // 32-bit operations sign-extend their result into the 64-bit GPR view.
    c.pc = 8;
    assert(step(c, i(0x0f, 0, 10, 0x8000), ram, sizeof(ram), error));
    assert(c.gpr[10] == 0xffffffff80000000ULL);

    // Signed byte load and little-endian byte store.
    c.gpr[4] = 0x80;
    c.pc = 12;
    assert(step(c, i(0x28, 0, 4, 3), ram, sizeof(ram), error));
    c.pc = 16;
    assert(step(c, i(0x20, 0, 5, 3), ram, sizeof(ram), error));
    assert(c.gpr[5] == 0xffffffffffffff80ULL);

    // A taken branch executes exactly one delay-slot instruction.
    c.pc = 20;
    c.gpr[6] = 5;
    c.gpr[7] = 5;
    assert(step(c, i(0x04, 6, 7, 2), ram, sizeof(ram), error));
    assert(c.pc == 24 && c.delay_pending);
    assert(step(c, i(0x09, 0, 8, 9), ram, sizeof(ram), error));
    assert(c.gpr[8] == 9 && c.pc == 32 && !c.delay_pending);

    // 32-bit multiply and MFLO use the EE HI/LO state.
    c.gpr[1] = 7; c.gpr[2] = 6; c.pc = 32;
    assert(step(c, r(1, 2, 0, 0x18), ram, sizeof(ram), error));
    assert(c.lo == 42 && c.hi == 0);
    assert(step(c, r(0, 0, 9, 0x12), ram, sizeof(ram), error));
    assert(c.gpr[9] == 42);

    // KSEG0 cached aliases translate to physical EE RAM.
    ram[16] = 0x78; ram[17] = 0x56; ram[18] = 0x34; ram[19] = 0x12;
    c.pc = 40; c.gpr[1] = 0x80000010ULL;
    assert(step(c, i(0x23, 1, 9, 0), ram, sizeof(ram), error));
    assert(c.gpr[9] == 0x12345678ULL);

    // JALR writes the link register and applies the target after one delay slot.
    c.pc = 44; c.gpr[10] = 0x60;
    assert(step(c, r(10, 0, 31, 0x09), ram, sizeof(ram), error));
    assert(c.gpr[31] == 52 && c.pc == 48 && c.delay_pending);
    assert(step(c, 0, ram, sizeof(ram), error));
    assert(c.pc == 0x60 && !c.delay_pending);

    // Out-of-range access fails without advancing the program counter.
    c.pc = 0x60;
    c.gpr[1] = 63;
    assert(!step(c, i(0x23, 1, 9, 0), ram, sizeof(ram), error));
    assert(c.pc == 0x60 && !error.empty());

    // EE little-endian LWL/LWR merge loads and SWL/SWR merge stores.
    c.gpr[1] = 0x80000020ULL;
    c.gpr[10] = 0x11223344u;
    ram[32]=0xdd; ram[33]=0xcc; ram[34]=0xbb; ram[35]=0xaa;
    c.pc = 0x64;
    assert(step(c, i(0x22, 1, 10, 0), ram, sizeof(ram), error));
    assert(c.gpr[10] == 0xffffffffdd223344ULL);
    c.gpr[10] = 0x11223344u; c.pc = 0x68;
    assert(step(c, i(0x26, 1, 10, 3), ram, sizeof(ram), error));
    assert(c.gpr[10] == 0x112233aaULL);
    c.gpr[10] = 0x11223344u; c.pc = 0x6c;
    assert(step(c, i(0x2a, 1, 10, 0), ram, sizeof(ram), error));
    assert(ram[32]==0x11 && ram[33]==0xcc && ram[34]==0xbb && ram[35]==0xaa);
    ram[32]=0xdd; ram[33]=0xcc; ram[34]=0xbb; ram[35]=0xaa;
    c.pc = 0x70;
    assert(step(c, i(0x2e, 1, 10, 3), ram, sizeof(ram), error));
    assert(ram[32]==0xdd && ram[33]==0xcc && ram[34]==0xbb && ram[35]==0x44);

    // EE 64-bit shifts with a 32-bit shift amount encoded in the instruction.
    c.gpr[2]=1;c.pc=0x74;
    assert(step(c,r(0,2,11,0x3c),ram,sizeof(ram),error));
    assert(c.gpr[11]==0x100000000ULL);
    c.gpr[2]=0x8000000000000000ULL;c.pc=0x78;
    assert(step(c,r(0,2,12,0x3f),ram,sizeof(ram),error));
    assert(c.gpr[12]==0xffffffff80000000ULL);

    // MOVZ/MOVN conditional register moves and SYNC barrier decode.
    c.gpr[1]=0x123456789abcdef0ULL;c.gpr[2]=0;c.gpr[3]=7;c.pc=0x7c;
    assert(step(c,r(1,2,4,0x0a),ram,sizeof(ram),error));
    assert(c.gpr[4]==c.gpr[1]);
    c.gpr[2]=1;c.gpr[4]=0;c.pc=0x80;
    assert(step(c,r(1,2,4,0x0b),ram,sizeof(ram),error));
    assert(c.gpr[4]==c.gpr[1]);
    c.pc=0x84;
    assert(step(c,r(0,0,0,0x0f),ram,sizeof(ram),error));
    assert(c.pc==0x88);

    // Executed MMI subset: verify all decoded packed operations and upper lanes.
    c.gpr[1]=0x00000002ffffffffULL;c.gpr_hi[1]=0x0000000400000005ULL;
    c.gpr[2]=0x0000000100000001ULL;c.gpr_hi[2]=0x0000000200000003ULL;
    c.pc=0x88;
    assert(step(c,mmi(1,2,3,0,0x08),ram,sizeof(ram),error));
    assert(c.gpr[3]==0x0000000300000000ULL&&c.gpr_hi[3]==0x0000000600000008ULL);
    c.gpr[1]=0x0000000500000005ULL;c.gpr_hi[1]=0x0000000500000005ULL;
    c.gpr[2]=0x0000000200000002ULL;c.gpr_hi[2]=0x0000000200000002ULL;c.pc=0x8c;
    assert(step(c,mmi(1,2,4,1,0x08),ram,sizeof(ram),error));
    assert(c.gpr[4]==0x0000000300000003ULL&&c.gpr_hi[4]==0x0000000300000003ULL);
    c.gpr[1]=0xf0f0f0f0f0f0f0f0ULL;c.gpr_hi[1]=c.gpr[1];c.gpr[2]=0x0f0f0f0f0f0f0f0fULL;c.gpr_hi[2]=c.gpr[2];
    assert(step(c,mmi(1,2,3,18,0x09),ram,sizeof(ram),error)); // PAND
    c.pc+=4;assert(step(c,mmi(1,2,4,19,0x09),ram,sizeof(ram),error)); // PXOR
    c.pc+=4;assert(step(c,mmi(1,2,5,18,0x29),ram,sizeof(ram),error)); // POR
    c.pc+=4;assert(step(c,mmi(1,2,6,19,0x29),ram,sizeof(ram),error)); // PNOR
    assert(c.gpr[3]==0&&c.gpr_hi[3]==0);
    assert(c.gpr[4]==0xffffffffffffffffULL&&c.gpr_hi[4]==0xffffffffffffffffULL);
    assert(c.gpr[5]==0xffffffffffffffffULL&&c.gpr_hi[5]==0xffffffffffffffffULL);
    assert(c.gpr[6]==0&&c.gpr_hi[6]==0);

    // Packed halfword MMI operations: eight independent 16-bit lanes.
    c.gpr[1]=0x0002ffff00010002ULL;c.gpr_hi[1]=0x80007fff0000ffffULL;
    c.gpr[2]=0x0001000100010001ULL;c.gpr_hi[2]=0x0001000100010001ULL;c.pc=0x90;
    assert(step(c,mmi(1,2,7,2,0x08),ram,sizeof(ram),error)); // PADDH
    assert(c.gpr[7]==0x0003000000020003ULL&&c.gpr_hi[7]==0x8001800000010000ULL);
    c.pc=0x94;assert(step(c,mmi(1,2,8,3,0x08),ram,sizeof(ram),error)); // PSUBH
    assert(c.gpr[8]==0x0001fffe00000001ULL&&c.gpr_hi[8]==0x7fff7ffefffffffeULL);

    std::cout << "EE interpreter tests passed\n";
    return 0;
}
