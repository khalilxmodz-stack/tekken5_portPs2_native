#include "ps2_memory.h"
#include "ps2_loader.h"
#include "ps2_dma_sif.h"
#include "ps2_gs.h"
#include "ps2_system.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using namespace ps2;
static void put16(std::vector<uint8_t>&b,size_t o,uint16_t v){b[o]=uint8_t(v);b[o+1]=uint8_t(v>>8);}
static void put32(std::vector<uint8_t>&b,size_t o,uint32_t v){for(int i=0;i<4;i++)b[o+i]=uint8_t(v>>(8*i));}
int main(){
 MemoryBus mem;
 assert(mem.write32(0x100,0x12345678));uint32_t v=0;assert(mem.read32(0x100,v)&&v==0x12345678);
 assert(mem.read32(0x80000100,v)&&v==0x12345678);
 assert(mem.write8(0x70000000,0x5a));uint8_t b=0;assert(mem.read8(0x70000000,b)&&b==0x5a);
 assert(mem.write32(0x1c000000,0xaabbccdd));assert(mem.read32(0x1c000000,v)&&v==0xaabbccdd);
 assert(!mem.read32(0x60000000,v));

 std::vector<uint8_t> elf(88,0);elf[0]=0x7f;elf[1]='E';elf[2]='L';elf[3]='F';elf[4]=1;elf[5]=1;elf[6]=1;
 put16(elf,16,2);put16(elf,18,8);put32(elf,24,0x1000);put32(elf,28,52);put16(elf,42,32);put16(elf,44,1);
 put32(elf,52,1);put32(elf,56,84);put32(elf,60,0x1000);put32(elf,68,4);put32(elf,72,8);put32(elf,76,5);
 elf[84]=1;elf[85]=2;elf[86]=3;elf[87]=4;
 ImageInfo info;std::string error;assert(load_elf_irx(elf,mem,info,error));assert(info.entry==0x1000&&info.segments.size()==1);
 uint8_t loaded[8]{};assert(mem.copy_from(0x1000,loaded,8));assert(loaded[0]==1&&loaded[3]==4&&loaded[4]==0&&loaded[7]==0);

 std::vector<uint8_t> irx(92,0);irx[0]=0x7f;irx[1]='E';irx[2]='L';irx[3]='F';irx[4]=1;irx[5]=1;irx[6]=1;
 put16(irx,16,1);put16(irx,18,8);put32(irx,32,52);put16(irx,46,40);put16(irx,48,1);
 assert(inspect_elf_irx(irx,info,error)&&info.is_irx);assert(!load_elf_irx(irx,mem,info,error));

 uint8_t block[32];for(int i=0;i<32;i++)block[i]=uint8_t(i+1);assert(mem.copy_to(0x2000,block,32));
 DmaController dma;assert(dma.start_normal(2,0x2000,0x3000,2,mem,error));uint8_t copied[32]{};assert(mem.copy_from(0x3000,copied,32));for(int i=0;i<32;i++)assert(copied[i]==block[i]);
 SifBridge sif;SifPacket packet{1,32,0x2000,0x4000};assert(sif.send(packet)&&sif.pending()==1);SifPacket got;assert(sif.receive(got)&&got.size==32);assert(sif.transfer(got,mem,error));

 GraphicsSynthesizer gs;uint8_t gif[32]{};uint64_t tag=1ULL|(1ULL<<15)|(1ULL<<60);
 for(int i=0;i<8;i++){gif[i]=uint8_t(tag>>(8*i));}
 gif[8]=1;const uint64_t color=0x44332211ULL;for(int i=0;i<8;i++)gif[16+i]=uint8_t(color>>(8*i));
 assert(gs.consume_gif(gif,sizeof(gif),error));assert(gs.register_value(1)==color&&gs.gif_qwords()==2);

 Ps2System system;
 // addiu v0,zero,7
 uint32_t addiu=(9u<<26)|(2u<<16)|7u;
 assert(system.memory.write32(0x1c000000,addiu));assert(system.step_iop(error));assert(system.iop_cpu.gpr[2]==7&&system.iop_cpu.pc==4);
 // beq v0,v0,+2; its delay slot must execute before the branch target.
 uint32_t beq=(4u<<26)|(2u<<21)|(2u<<16)|2u;
 assert(system.memory.write32(0x1c000004,beq));
 assert(system.memory.write32(0x1c000008,(9u<<26)|(0u<<21)|(3u<<16)|9u));
 assert(system.step_iop(error));assert(system.iop_cpu.pc==8&&system.iop_cpu.delay_pending);
 assert(system.step_iop(error));assert(system.iop_cpu.gpr[3]==9&&system.iop_cpu.pc==16&&!system.iop_cpu.delay_pending);
 // byte/halfword stores and signed/unsigned loads.
 assert(system.memory.write32(0x1c000010,(9u<<26)|(0u<<21)|(4u<<16)|0x80u));
 assert(system.step_iop(error)); // PC 16 -> instruction at 0x10
 assert(system.memory.write32(0x1c000014,(0x28u<<26)|(4u<<21)|(4u<<16)|0u));
 assert(system.step_iop(error));
 assert(system.memory.write32(0x1c000018,(0x20u<<26)|(4u<<21)|(5u<<16)|0u));
 assert(system.step_iop(error));assert(system.iop_cpu.gpr[5]==0xffffff80u);
 std::cout << "PS2 subsystem tests passed" << std::endl;
}