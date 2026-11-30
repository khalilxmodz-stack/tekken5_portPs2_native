#include "ee_cpu.h"

#include <limits>

namespace ps2 { namespace ee {
namespace {
uint64_t sign_extend(uint64_t value, unsigned bits) {
    const uint64_t sign = uint64_t{1} << (bits - 1);
    const uint64_t mask = (uint64_t{1} << bits) - 1;
    value &= mask;
    return (value ^ sign) - sign;
}

uint64_t sign_extend32(uint32_t value) { return sign_extend(value, 32); }

bool memory_range(uint32_t address, size_t width, size_t size,
                  uint8_t* memory, std::string& error) {
    if (!memory || (address % width) != 0 ||
        static_cast<uint64_t>(address) + width > size) {
        error = "unaligned or out-of-bounds EE memory access";
        return false;
    }
    return true;
}

uint64_t read_le(const uint8_t* p, size_t width) {
    uint64_t value = 0;
    for (size_t i = 0; i < width; ++i)
        value |= uint64_t(p[i]) << (i * 8);
    return value;
}
void write_le(uint8_t* p, size_t width, uint64_t value) {
    for (size_t i = 0; i < width; ++i)
        p[i] = static_cast<uint8_t>(value >> (i * 8));
}
}

Decoded decode(uint32_t w) {
    Decoded d;
    const uint32_t opcode = w >> 26, fn = w & 63;
    d.rs = (w >> 21) & 31; d.rt = (w >> 16) & 31;
    d.rd = (w >> 11) & 31; d.shamt = (w >> 6) & 31;
    d.imm = static_cast<uint16_t>(w); d.target = w & 0x03ffffffu;
    if (w == 0) { d.op = Op::Nop; return d; }
    if (opcode == 0x1c) {
        // EE MMI dispatch is split into opcode groups selected by funct,
        // with each group selecting an operation through sa (bits 10:6).
        switch (fn) {
            case 0x08: // MMI0
                if (d.shamt == 0) d.op = Op::Paddw;
                else if (d.shamt == 1) d.op = Op::Psubw;
                else if (d.shamt == 2) d.op = Op::Paddh;
                else if (d.shamt == 3) d.op = Op::Psubh;
                break;
            case 0x09: // MMI2
                if (d.shamt == 18) d.op = Op::Pand;
                else if (d.shamt == 19) d.op = Op::Pxor;
                break;
            case 0x29: // MMI3
                if (d.shamt == 18) d.op = Op::Por;
                else if (d.shamt == 19) d.op = Op::Pnor;
                break;
            default: break;
        }
    } else if (opcode == 0) {
        switch (fn) {
            case 0x00: d.op=Op::Sll; break; case 0x02: d.op=Op::Srl; break;
            case 0x0a: d.op=Op::Movz; break; case 0x0b: d.op=Op::Movn; break;
            case 0x0f: d.op=Op::Sync; break;
            case 0x03: d.op=Op::Sra; break; case 0x04: d.op=Op::Sllv; break;
            case 0x06: d.op=Op::Srlv; break; case 0x07: d.op=Op::Srav; break;
            case 0x08: d.op=Op::Jr; break; case 0x09: d.op=Op::Jalr; break;
            case 0x10: d.op=Op::Mfhi; break; case 0x11: d.op=Op::Mthi; break;
            case 0x12: d.op=Op::Mflo; break; case 0x13: d.op=Op::Mtlo; break;
            case 0x14: d.op=Op::Dsllv; break; case 0x16: d.op=Op::Dsrlv; break;
            case 0x17: d.op=Op::Dsrav; break; case 0x18: d.op=Op::Mult; break;
            case 0x19: d.op=Op::Multu; break; case 0x1a: d.op=Op::Div; break;
            case 0x1b: d.op=Op::Divu; break; case 0x21: d.op=Op::Addu; break;
            case 0x23: d.op=Op::Subu; break; case 0x24: d.op=Op::And; break;
            case 0x25: d.op=Op::Or; break; case 0x26: d.op=Op::Xor; break;
            case 0x27: d.op=Op::Nor; break; case 0x2a: d.op=Op::Slt; break;
            case 0x2b: d.op=Op::Sltu; break; case 0x2c: d.op=Op::Daddu; break;
            case 0x2e: d.op=Op::Dsubu; break; case 0x38: d.op=Op::Dsll; break;
            case 0x3a: d.op=Op::Dsrl; break; case 0x3b: d.op=Op::Dsra; break;
            case 0x3c: d.op=Op::Dsll32; break; case 0x3e: d.op=Op::Dsrl32; break;
            case 0x3f: d.op=Op::Dsra32; break;
            default: break;
        }
    } else {
        switch (opcode) {
            case 0x01: d.op=d.rt==0?Op::Bltz:d.rt==1?Op::Bgez:d.rt==16?Op::Bltzal:d.rt==17?Op::Bgezal:Op::Unknown; break;
            case 0x02: d.op=Op::J; break; case 0x03: d.op=Op::Jal; break;
            case 0x04: d.op=Op::Beq; break; case 0x05: d.op=Op::Bne; break;
            case 0x06: d.op=Op::Blez; break; case 0x07: d.op=Op::Bgtz; break;
            case 0x08: d.op=Op::Addi; break; case 0x09: d.op=Op::Addiu; break;
            case 0x0a: d.op=Op::Slti; break; case 0x0b: d.op=Op::Sltiu; break;
            case 0x0c: d.op=Op::Andi; break; case 0x0d: d.op=Op::Ori; break;
            case 0x0e: d.op=Op::Xori; break; case 0x0f: d.op=Op::Lui; break;
            case 0x19: d.op=Op::Daddiu; break;
            case 0x20: d.op=Op::Lb; break; case 0x21: d.op=Op::Lh; break;
            case 0x23: d.op=Op::Lw; break; case 0x24: d.op=Op::Lbu; break;
            case 0x22: d.op=Op::Lwl; break; case 0x25: d.op=Op::Lhu; break;
            case 0x26: d.op=Op::Lwr; break; case 0x27: d.op=Op::Lwu; break;
            case 0x37: d.op=Op::Ld; break; case 0x28: d.op=Op::Sb; break;
            case 0x29: d.op=Op::Sh; break; case 0x2a: d.op=Op::Swl; break;
            case 0x2b: d.op=Op::Sw; break; case 0x2e: d.op=Op::Swr; break;
            case 0x3f: d.op=Op::Sd; break; default: break;
        }
    }
    return d;
}
bool step(CpuState& c, uint32_t word, uint8_t* memory, size_t memory_size,
          std::string& error) {
    if (c.halted) return false;
    const Decoded d = decode(word);
    if (d.op == Op::Unknown) {
        error = "unsupported EE instruction";
        return false;
    }

    const uint32_t old_pc = c.pc;
    const bool completing_delay = c.delay_pending;
    const uint32_t delayed_target = c.delayed_target;
    uint32_t next_pc = old_pc + 4;
    const int64_t signed_imm = static_cast<int16_t>(d.imm);
    uint32_t address = static_cast<uint32_t>(c.gpr[d.rs] + signed_imm);
    if ((address & 0xe0000000u) == 0x80000000u ||
        (address & 0xe0000000u) == 0xa0000000u)
        address &= 0x1fffffffu;
    bool schedules_branch = false;
    uint32_t branch_target = 0;

    switch (d.op) {
        case Op::Nop: case Op::Sync: break;
        case Op::Paddw: case Op::Psubw: case Op::Paddh: case Op::Psubh: case Op::Pand: case Op::Por: case Op::Pxor: case Op::Pnor: {
            uint64_t lo=0,hi=0;
            const unsigned lane_count=(d.op==Op::Paddh||d.op==Op::Psubh)?8u:4u;
            for(unsigned lane=0;lane<lane_count;++lane){
                const unsigned bits=(d.op==Op::Paddh||d.op==Op::Psubh)?16u:32u;
                const unsigned shift=bits==16u?(lane%4)*16u:(lane%2)*32u;
                const uint64_t source_a=bits==16u?(lane<4?c.gpr[d.rs]:c.gpr_hi[d.rs]):(lane<2?c.gpr[d.rs]:c.gpr_hi[d.rs]);
                const uint64_t source_b=bits==16u?(lane<4?c.gpr[d.rt]:c.gpr_hi[d.rt]):(lane<2?c.gpr[d.rt]:c.gpr_hi[d.rt]);
                uint32_t x=uint32_t(source_a>>shift),y=uint32_t(source_b>>shift);
                if(bits==16u){x&=0xffffu;y&=0xffffu;}
                uint32_t z=0;
                switch(d.op){case Op::Paddw:z=x+y;break;case Op::Psubw:z=x-y;break;case Op::Paddh:z=(x&0xffffu)+(y&0xffffu);break;case Op::Psubh:z=(x&0xffffu)-(y&0xffffu);break;case Op::Pand:z=x&y;break;case Op::Por:z=x|y;break;case Op::Pxor:z=x^y;break;case Op::Pnor:z=~(x|y);break;default:break;}
                if(bits==16u)z&=0xffffu;
                if(bits==16u){if(lane<4)lo|=uint64_t(z)<<(lane*16u);else hi|=uint64_t(z)<<((lane-4)*16u);}
                else {if(lane<2)lo|=uint64_t(z)<<(lane*32u);else hi|=uint64_t(z)<<((lane-2)*32u);}
            }
            c.gpr[d.rd]=lo;c.gpr_hi[d.rd]=hi;break;
        }

        case Op::Movz: if(c.gpr[d.rt]==0)c.gpr[d.rd]=c.gpr[d.rs]; break;
        case Op::Movn: if(c.gpr[d.rt]!=0)c.gpr[d.rd]=c.gpr[d.rs]; break;
        case Op::Addi: case Op::Addiu: c.gpr[d.rt] = sign_extend32(static_cast<uint32_t>(c.gpr[d.rs] + signed_imm)); break;
        case Op::Slti: c.gpr[d.rt] = static_cast<int64_t>(c.gpr[d.rs]) < signed_imm; break;
        case Op::Sltiu: c.gpr[d.rt] = c.gpr[d.rs] < static_cast<uint64_t>(signed_imm); break;
        case Op::Xori: c.gpr[d.rt] = c.gpr[d.rs] ^ d.imm; break;
        case Op::Daddiu: c.gpr[d.rt] = c.gpr[d.rs] + signed_imm; break;
        case Op::Addu: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(c.gpr[d.rs] + c.gpr[d.rt])); break;
        case Op::Subu: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(c.gpr[d.rs] - c.gpr[d.rt])); break;
        case Op::Daddu: c.gpr[d.rd] = c.gpr[d.rs] + c.gpr[d.rt]; break;
        case Op::Dsubu: c.gpr[d.rd] = c.gpr[d.rs] - c.gpr[d.rt]; break;
        case Op::And: c.gpr[d.rd] = c.gpr[d.rs] & c.gpr[d.rt]; break;
        case Op::Or: c.gpr[d.rd] = c.gpr[d.rs] | c.gpr[d.rt]; break;
        case Op::Xor: c.gpr[d.rd] = c.gpr[d.rs] ^ c.gpr[d.rt]; break;
        case Op::Nor: c.gpr[d.rd] = ~(c.gpr[d.rs] | c.gpr[d.rt]); break;
        case Op::Mfhi: c.gpr[d.rd] = c.hi; break;
        case Op::Mthi: c.hi = c.gpr[d.rs]; break;
        case Op::Mflo: c.gpr[d.rd] = c.lo; break;
        case Op::Mtlo: c.lo = c.gpr[d.rs]; break;
        case Op::Mult: { uint64_t p=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(c.gpr[d.rs]))*static_cast<int64_t>(static_cast<int32_t>(c.gpr[d.rt]))); c.lo=sign_extend32(static_cast<uint32_t>(p)); c.hi=sign_extend32(static_cast<uint32_t>(p>>32)); break; }
        case Op::Multu: { uint64_t p=uint64_t(static_cast<uint32_t>(c.gpr[d.rs]))*uint64_t(static_cast<uint32_t>(c.gpr[d.rt])); c.lo=sign_extend32(static_cast<uint32_t>(p)); c.hi=sign_extend32(static_cast<uint32_t>(p>>32)); break; }
        case Op::Div: { int32_t x=static_cast<int32_t>(c.gpr[d.rs]),y=static_cast<int32_t>(c.gpr[d.rt]); if(y==0){c.lo=x>=0?0xffffffffu:1u;c.hi=sign_extend32(static_cast<uint32_t>(x));}else if(x==std::numeric_limits<int32_t>::min()&&y==-1){c.lo=sign_extend32(static_cast<uint32_t>(x));c.hi=0;}else{c.lo=sign_extend32(static_cast<uint32_t>(x/y));c.hi=sign_extend32(static_cast<uint32_t>(x%y));} break; }
        case Op::Divu: { uint32_t x=static_cast<uint32_t>(c.gpr[d.rs]),y=static_cast<uint32_t>(c.gpr[d.rt]); if(y==0){c.lo=0xffffffffu;c.hi=x;}else{c.lo=sign_extend32(x/y);c.hi=sign_extend32(x%y);} break; }
        case Op::Slt: c.gpr[d.rd] = static_cast<int64_t>(c.gpr[d.rs]) < static_cast<int64_t>(c.gpr[d.rt]); break;
        case Op::Sltu: c.gpr[d.rd] = c.gpr[d.rs] < c.gpr[d.rt]; break;
        case Op::Lui: c.gpr[d.rt] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(d.imm)) * 65536LL); break;
        case Op::Ori: c.gpr[d.rt] = c.gpr[d.rs] | d.imm; break;
        case Op::Andi: c.gpr[d.rt] = c.gpr[d.rs] & d.imm; break;
        case Op::Sll: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(c.gpr[d.rt]) << d.shamt); break;
        case Op::Srl: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(c.gpr[d.rt]) >> d.shamt); break;
        case Op::Sra: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(static_cast<int32_t>(c.gpr[d.rt]) >> d.shamt)); break;
        case Op::Sllv: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(c.gpr[d.rt]) << (c.gpr[d.rs]&31)); break;
        case Op::Srlv: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(c.gpr[d.rt]) >> (c.gpr[d.rs]&31)); break;
        case Op::Srav: c.gpr[d.rd] = sign_extend32(static_cast<uint32_t>(static_cast<int32_t>(c.gpr[d.rt]) >> (c.gpr[d.rs]&31))); break;
        case Op::Dsll: c.gpr[d.rd] = c.gpr[d.rt] << d.shamt; break;
        case Op::Dsrl: c.gpr[d.rd] = c.gpr[d.rt] >> d.shamt; break;
        case Op::Dsra: c.gpr[d.rd] = static_cast<uint64_t>(static_cast<int64_t>(c.gpr[d.rt]) >> d.shamt); break;
        case Op::Dsll32: c.gpr[d.rd] = c.gpr[d.rt] << (d.shamt+32u); break;
        case Op::Dsrl32: c.gpr[d.rd] = c.gpr[d.rt] >> (d.shamt+32u); break;
        case Op::Dsra32: c.gpr[d.rd] = static_cast<uint64_t>(static_cast<int64_t>(c.gpr[d.rt]) >> (d.shamt+32u)); break;
        case Op::Dsllv: c.gpr[d.rd] = c.gpr[d.rt] << (c.gpr[d.rs]&63); break;
        case Op::Dsrlv: c.gpr[d.rd] = c.gpr[d.rt] >> (c.gpr[d.rs]&63); break;
        case Op::Dsrav: c.gpr[d.rd] = static_cast<uint64_t>(static_cast<int64_t>(c.gpr[d.rt]) >> (c.gpr[d.rs]&63)); break;
        case Op::Jr: case Op::Jalr:
            if(d.op==Op::Jalr)c.gpr[d.rd]=old_pc+8;
            schedules_branch = true; branch_target = static_cast<uint32_t>(c.gpr[d.rs]); break;
        case Op::J: case Op::Jal:
            if (d.op == Op::Jal) c.gpr[31] = old_pc + 8;
            schedules_branch = true;
            branch_target = ((old_pc + 4) & 0xf0000000u) | (d.target << 2);
            break;
        case Op::Beq: case Op::Bne: case Op::Blez: case Op::Bgtz:
        case Op::Bltz: case Op::Bgez: case Op::Bltzal: case Op::Bgezal: {
            const bool equal=c.gpr[d.rs]==c.gpr[d.rt];
            const int64_t value=static_cast<int64_t>(c.gpr[d.rs]);
            const bool take=d.op==Op::Beq?equal:d.op==Op::Bne?!equal:
                d.op==Op::Blez?value<=0:d.op==Op::Bgtz?value>0:
                (d.op==Op::Bltz||d.op==Op::Bltzal)?value<0:value>=0;
            if(take){if(d.op==Op::Bltzal||d.op==Op::Bgezal)c.gpr[31]=old_pc+8;
                schedules_branch=true;branch_target=static_cast<uint32_t>(old_pc+4+signed_imm*4);}
            break;
        }
        case Op::Lwl: case Op::Lwr: {
            const uint32_t aligned=address&~3u;
            if (!memory_range(aligned,4,memory_size,memory,error)) return false;
            const uint32_t word=static_cast<uint32_t>(read_le(memory+aligned,4));
            const uint32_t old=static_cast<uint32_t>(c.gpr[d.rt]);
            const uint32_t offset=address&3u;
            uint32_t value=0;
            if (d.op==Op::Lwl) {
                const uint32_t shift=(3u-offset)*8u;
                const uint32_t preserve=shift?((1u<<shift)-1u):0u;
                value=(old&preserve)|(word<<shift);
            } else {
                const uint32_t shift=offset*8u;
                const uint32_t preserve=shift?(0xffffffffu<<(32u-shift)):0u;
                value=(old&preserve)|(word>>shift);
            }
            c.gpr[d.rt]=sign_extend32(value);
            break;
        }
        case Op::Swl: case Op::Swr: {
            const uint32_t aligned=address&~3u;
            if (!memory_range(aligned,4,memory_size,memory,error)) return false;
            const uint32_t word=static_cast<uint32_t>(read_le(memory+aligned,4));
            const uint32_t source=static_cast<uint32_t>(c.gpr[d.rt]);
            const uint32_t offset=address&3u;
            uint32_t mask=0,merged=0;
            if (d.op==Op::Swl) {
                const uint32_t shift=(3u-offset)*8u;
                mask=offset==3u?0xffffffffu:((1u<<((offset+1u)*8u))-1u);
                merged=(word&~mask)|((source>>shift)&mask);
            } else {
                mask=offset==0u?0xffffffffu:(0xffffffffu<<(offset*8u));
                merged=(word&~mask)|((source<<(offset*8u))&mask);
            }
            write_le(memory+aligned,4,merged);
            break;
        }
        case Op::Lb: case Op::Lbu: case Op::Lh: case Op::Lhu:
        case Op::Lw: case Op::Lwu: case Op::Ld:
        case Op::Sb: case Op::Sh: case Op::Sw: case Op::Sd: {
            const size_t width = (d.op == Op::Lb || d.op == Op::Lbu || d.op == Op::Sb) ? 1 :
                (d.op == Op::Lh || d.op == Op::Lhu || d.op == Op::Sh) ? 2 :
                (d.op == Op::Ld || d.op == Op::Sd) ? 8 : 4;
            if (!memory_range(address, width, memory_size, memory, error)) return false;
            if (d.op == Op::Sb || d.op == Op::Sh || d.op == Op::Sw || d.op == Op::Sd) {
                write_le(memory + address, width, c.gpr[d.rt]);
            } else {
                uint64_t value = read_le(memory + address, width);
                if (d.op == Op::Lb) value = sign_extend(value, 8);
                if (d.op == Op::Lh) value = sign_extend(value, 16);
                if (d.op == Op::Lw) value = sign_extend(value, 32);
                c.gpr[d.rt] = value;
            }
            break;
        }
        case Op::Unknown: error = "unsupported EE instruction"; return false;
    }

    c.gpr[0] = 0;
    c.delay_pending = false;
    if (completing_delay) {
        // A control transfer in another transfer's delay slot is architecturally
        // undefined on this simplified execution tier; do not silently mis-run it.
        if (schedules_branch) {
            error = "control transfer in a branch delay slot is unsupported";
            return false;
        }
        c.pc = delayed_target;
    } else if (schedules_branch) {
        c.delay_pending = true;
        c.delayed_target = branch_target;
        c.pc = next_pc;
    } else {
        c.pc = next_pc;
    }
    return true;
}
}} // namespace ps2::ee
