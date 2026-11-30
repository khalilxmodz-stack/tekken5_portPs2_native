#pragma once
#include <cstdint>
#include <string>
namespace ps2 { namespace ee {
struct CpuState { uint32_t gpr[32]{}; uint32_t pc=0; bool halted=false; };
enum class Op { Nop, Addiu, Addu, Subu, And, Or, Xor, Slt, Lui, Ori, Andi, Sll, Srl, Jr, J, Jal, Beq, Bne, Lw, Sw, Unknown };
struct Decoded { Op op=Op::Unknown; uint8_t rs=0,rt=0,rd=0,shamt=0; uint16_t imm=0; uint32_t target=0; };
Decoded decode(uint32_t word);
bool step(CpuState& cpu, uint32_t word, uint8_t* memory, size_t memory_size, std::string& error);
}}