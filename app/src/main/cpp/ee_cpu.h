#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace ps2 { namespace ee {

// The EE exposes 128-bit GPRs. This first execution tier models the low 64 bits;
// upper lanes and COP/VU state are deliberately not implied to be implemented.
struct CpuState {
    uint64_t gpr[32]{};
    uint64_t hi=0, lo=0;
    uint32_t pc=0;
    uint32_t delayed_target=0;
    bool delay_pending=false;
    bool halted=false;
};

enum class Op {
    Nop, Sync, Movz, Movn, Addi, Addiu, Addu, Subu, And, Or, Xor, Nor, Slt, Sltu, Slti, Sltiu, Xori,
    Lui, Ori, Andi, Sll, Srl, Sra, Sllv, Srlv, Srav, Jr, Jalr, J, Jal,
    Beq, Bne, Blez, Bgtz, Bltz, Bgez, Bltzal, Bgezal,
    Mfhi, Mthi, Mflo, Mtlo, Mult, Multu, Div, Divu,
    Daddiu, Daddu, Dsubu, Dsll, Dsrl, Dsra, Dsll32, Dsrl32, Dsra32, Dsllv, Dsrlv, Dsrav,
    Lb, Lbu, Lh, Lhu, Lw, Lwu, Ld, Lwl, Lwr, Sb, Sh, Sw, Sd, Swl, Swr,
    Unknown
};

struct Decoded {
    Op op=Op::Unknown;
    uint8_t rs=0, rt=0, rd=0, shamt=0;
    uint16_t imm=0;
    uint32_t target=0;
};

Decoded decode(uint32_t word);

// Executes one instruction. Branches and jumps schedule their target after one
// delay-slot instruction. Memory is a little-endian, zero-based test/RAM window.
bool step(CpuState& cpu, uint32_t word, uint8_t* memory,
          size_t memory_size, std::string& error);

}} // namespace ps2::ee
