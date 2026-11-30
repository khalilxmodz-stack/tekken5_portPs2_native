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
 put16(elf,16,2);put16(elf,18,8);put16(elf,40,52);put32(elf,24,0x1000);put32(elf,28,52);put16(elf,42,32);put16(elf,44,1);
 put32(elf,52,1);put32(elf,56,84);put32(elf,60,0x1000);put32(elf,68,4);put32(elf,72,8);put32(elf,76,5);
 elf[84]=1;elf[85]=2;elf[86]=3;elf[87]=4;
 ImageInfo info;std::string error;assert(load_elf_irx(elf,mem,info,error));assert(info.entry==0x1000&&info.segments.size()==1);
 uint8_t loaded[8]{};assert(mem.copy_from(0x1000,loaded,8));assert(loaded[0]==1&&loaded[3]==4&&loaded[4]==0&&loaded[7]==0);

 std::vector<uint8_t> irx(92,0);irx[0]=0x7f;irx[1]='E';irx[2]='L';irx[3]='F';irx[4]=1;irx[5]=1;irx[6]=1;
 put16(irx,16,1);put16(irx,18,8);put16(irx,40,52);put32(irx,32,52);put16(irx,46,40);put16(irx,48,1);
 assert(inspect_elf_irx(irx,info,error)&&info.is_irx);assert(!load_elf_irx(irx,mem,info,error));

 uint8_t block[32];for(int i=0;i<32;i++)block[i]=uint8_t(i+1);assert(mem.copy_to(0x2000,block,32));
 DmaController dma;assert(dma.start_normal(2,0x2000,0x3000,2,mem,error));uint8_t copied[32]{};assert(mem.copy_from(0x3000,copied,32));for(int i=0;i<32;i++)assert(copied[i]==block[i]);
 // REF reads its QWC payload from ADDR, then continues with the next tag.
 assert(mem.write32(0x5000,1u|(3u<<28)));assert(mem.write32(0x5004,0x2000));
 assert(mem.write32(0x5010,(7u<<28)));assert(mem.write32(0x5014,0));
 assert(dma.start_chain(3,0x5000,0x6000,mem,error));assert(dma.channel(3).complete&&dma.channel(3).transferred_qwc==1);
 uint8_t chain_copy[16]{};assert(mem.copy_from(0x6000,chain_copy,16));for(int i=0;i<16;i++)assert(chain_copy[i]==block[i]);
 // CALL/RET uses a bounded return stack and resumes at the tag after CALL.
 assert(mem.write32(0x5200,(5u<<28)));assert(mem.write32(0x5204,0x5300));
 assert(mem.write32(0x5210,(7u<<28)));assert(mem.write32(0x5214,0));
 assert(mem.write32(0x5300,(6u<<28)));assert(mem.write32(0x5304,0));
 assert(dma.start_chain(4,0x5200,0x6100,mem,error));assert(dma.channel(4).complete);
 SifBridge sif;SifPacket packet{1,32,0x2000,0x4000};assert(sif.send(packet)&&sif.pending()==1);SifPacket got;assert(sif.receive(got)&&got.size==32);assert(sif.transfer(got,mem,error));
 assert(sif.send(SifPacket{2,16,0x2000,0x4100}));assert(sif.process_one(mem,got,error)&&got.command==2&&sif.pending()==0);
 uint8_t sif_copy[16]{};assert(mem.copy_from(0x4100,sif_copy,16));for(int i=0;i<16;i++)assert(sif_copy[i]==block[i]);

 GraphicsSynthesizer gs;uint8_t gif[32]{};uint64_t tag=1ULL|(1ULL<<15)|(1ULL<<60);
 for(int i=0;i<8;i++){gif[i]=uint8_t(tag>>(8*i));}
 gif[8]=1;const uint64_t color=0x44332211ULL;for(int i=0;i<8;i++)gif[16+i]=uint8_t(color>>(8*i));
 assert(gs.consume_gif(gif,sizeof(gif),error));assert(gs.register_value(1)==color&&gs.gif_qwords()==2);
 // PACKED A+D takes the destination GS register from the high 64 bits.
 uint8_t ad[32]{};uint64_t adtag=1ULL|(1ULL<<15)|(1ULL<<60);
 for(int i=0;i<8;i++)ad[i]=uint8_t(adtag>>(8*i));
 ad[8]=0x0e;for(int i=0;i<8;i++)ad[16+i]=uint8_t(color>>(8*i));ad[24]=1;
 assert(gs.consume_gif(ad,sizeof(ad),error));assert(gs.register_value(1)==color);
 // IMAGE mode consumes exactly NLOOP qwords, not one qword per loop body.
 uint8_t image_gif[32]{};uint64_t image_tag=1ULL|(1ULL<<15)|(2ULL<<58);
 for(int i=0;i<8;i++)image_gif[i]=uint8_t(image_tag>>(8*i));
 for(int i=0;i<16;i++)image_gif[16+i]=uint8_t(0xa0+i);
 assert(gs.consume_gif(image_gif,sizeof(image_gif),error));
 for(int i=0;i<16;i++)assert(gs.vram()[i]==uint8_t(0xa0+i));

 Ps2System system;
 // Exercise the integrated SIF queue and EE-memory-to-GIF path.
 assert(system.memory.copy_to(0x1000,gif,sizeof(gif)));
 assert(system.submit_gif_from_memory(0x1000,sizeof(gif),error));
 assert(system.gs.register_value(1)==color);
 assert(system.memory.copy_to(0x1100,block,16));
 assert(system.sif.send(SifPacket{3,16,0x1100,0x1200}));
 assert(system.process_sif_packet(error));
 uint8_t integrated_sif[16]{};assert(system.memory.copy_from(0x1200,integrated_sif,16));
 for(int i=0;i<16;i++)assert(integrated_sif[i]==block[i]);
 // Device-facing DMA register path: EE DMA channel 2 feeds the GS GIF parser.
 std::vector<uint8_t> triangle_gif(16+9*16,0);
 auto put64=[](std::vector<uint8_t>&v,size_t p,uint64_t x){for(int n=0;n<8;n++)v[p+size_t(n)]=uint8_t(x>>(8*n));};
 put64(triangle_gif,0,9u|(1u<<15)|(1ULL<<60));put64(triangle_gif,8,0x0e);
 const uint64_t gs_values[]={uint64_t(1u<<16),uint64_t(63u<<16)|(uint64_t(63u)<<48),
  uint64_t(1u)|(uint64_t(0x30u)<<24),(1u<<16)|(1u<<17),3u,0xff0000ffu,
  uint64_t(256u)|(uint64_t(256u)<<16)|(uint64_t(0x1234u)<<32),
  uint64_t(768u)|(uint64_t(256u)<<16)|(uint64_t(0x1234u)<<32),
  uint64_t(256u)|(uint64_t(768u)<<16)|(uint64_t(0x1234u)<<32)};
 const uint64_t gs_regs[]={0x4c,0x40,0x4e,0x47,0x00,0x01,0x05,0x05,0x05};
 for(size_t n=0;n<9;n++){put64(triangle_gif,16+n*16,gs_values[n]);put64(triangle_gif,24+n*16,gs_regs[n]);}
 GraphicsSynthesizer raster_test;assert(raster_test.consume_gif(triangle_gif.data(),triangle_gif.size(),error));
 assert(raster_test.rasterized_pixels()>0);
 const size_t red_pixel=(20u*64u+20u)*4u;
 assert(raster_test.vram()[red_pixel]==255&&raster_test.vram()[red_pixel+1]==0&&raster_test.vram()[red_pixel+3]==255);
 const size_t depth_pixel=8192u+(20u*64u+20u)*4u;
 assert(raster_test.vram()[depth_pixel]==0x34&&raster_test.vram()[depth_pixel+1]==0x12);
 // Nearest-neighbour PSMCT32 texture lookup with modulated vertex color.
 GraphicsSynthesizer texture_test;
 uint8_t texture_seed[32]{};
 auto seed_tag=uint64_t(1u)|(1ULL<<15)|(2ULL<<58);
 for(int n=0;n<8;n++)texture_seed[n]=uint8_t(seed_tag>>(8*n));
 texture_seed[18]=0xff;texture_seed[19]=0xff; // opaque blue texel in little-endian RGBA
 assert(texture_test.consume_gif(texture_seed,sizeof(texture_seed),error));
 std::vector<uint8_t> textured_gif(16+11*16,0);
 put64(textured_gif,0,11u|(1u<<15)|(1ULL<<60));put64(textured_gif,8,0x0e);
 const uint64_t textured_values[]={uint64_t(1u)|(uint64_t(1u)<<16),
  uint64_t(63u<<16)|(uint64_t(63u)<<48),
  uint64_t(1u<<14)|(1ULL<<34),uint64_t(3u|(1u<<4)),0x80808080u,
  0u,uint64_t(256u)|(uint64_t(256u)<<16)|(uint64_t(0x100u)<<32),
  0u,uint64_t(768u)|(uint64_t(256u)<<16)|(uint64_t(0x100u)<<32),
  0u,uint64_t(256u)|(uint64_t(768u)<<16)|(uint64_t(0x100u)<<32)};
 const uint64_t textured_regs[]={0x4c,0x40,0x06,0x00,0x01,0x03,0x05,0x03,0x05,0x03,0x05};
 for(size_t n=0;n<11;n++){put64(textured_gif,16+n*16,textured_values[n]);put64(textured_gif,24+n*16,textured_regs[n]);}
 assert(texture_test.consume_gif(textured_gif.data(),textured_gif.size(),error));
 const size_t textured_pixel=8192u+(20u*64u+20u)*4u;
 assert(texture_test.vram()[textured_pixel]==0&&texture_test.vram()[textured_pixel+1]==0&&
        texture_test.vram()[textured_pixel+2]==255&&texture_test.vram()[textured_pixel+3]==255);
 // BITBLTBUF/TRXPOS/TRXREG/TRXDIR route IMAGE pixels to a selected VRAM rectangle.
 GraphicsSynthesizer transfer_test;
 std::vector<uint8_t> transfer_gif(16+4*16+16+16,0);
 put64(transfer_gif,0,4u|(1u<<15)|(1ULL<<60));put64(transfer_gif,8,0x0e);
 const uint64_t transfer_regs[]={0x50,0x51,0x52,0x53};
 const uint64_t transfer_values[]={(uint64_t(2u)<<32)|(uint64_t(1u)<<48),
  (uint64_t(2u)<<32)|(uint64_t(3u)<<48),uint64_t(2u)|(uint64_t(2u)<<32),0u};
 for(size_t n=0;n<4;n++){put64(transfer_gif,16+n*16,transfer_values[n]);put64(transfer_gif,24+n*16,transfer_regs[n]);}
 const size_t image_tag_offset=16+4*16;
 put64(transfer_gif,image_tag_offset,1u|(1u<<15)|(2ULL<<58));
 for(size_t n=0;n<16;n++)transfer_gif[image_tag_offset+16+n]=uint8_t(0x40+n);
 assert(transfer_test.consume_gif(transfer_gif.data(),transfer_gif.size(),error));
 const size_t transfer_pixel=2u*8192u+(3u*64u+2u)*4u;
 std::cerr<<"GS BLT "<<transfer_test.register_value(0x50)<<" POS "<<transfer_test.register_value(0x51)
          <<" REG "<<transfer_test.register_value(0x52)<<" DIR "<<transfer_test.register_value(0x53)
          <<" PIX "<<unsigned(transfer_test.vram()[transfer_pixel])<<" BASE "<<unsigned(transfer_test.vram()[0])<<std::endl;
 for(size_t n=0;n<4;n++)assert(transfer_test.vram()[transfer_pixel+n]==0x40+n);
 Ps2System device_dma;
 assert(device_dma.memory.copy_to(0x20000,triangle_gif.data(),triangle_gif.size()));
 assert(device_dma.write_dma_register(2,DmaRegister::MADR,0x20000,error));
 assert(device_dma.write_dma_register(2,DmaRegister::QWC,10,error));
 assert(device_dma.write_dma_register(2,DmaRegister::CHCR,0x101u,error));
 assert(device_dma.gs.rasterized_pixels()>0&&device_dma.dma.channel(2).complete);
 assert((device_dma.dma.read_register(2,DmaRegister::CHCR)&0x100u)==0);
 // EE GIF DMA chain mode routes REF payload directly into the GS endpoint.
 Ps2System chain_gif;
 assert(chain_gif.memory.copy_to(0x20000,triangle_gif.data(),triangle_gif.size()));
 assert(chain_gif.memory.write32(0x23000,10u|(0u<<28))); // REFE, QWC=10
 assert(chain_gif.memory.write32(0x23004,0x20000));
 assert(chain_gif.write_dma_register(2,DmaRegister::TADR,0x23000,error));
 assert(chain_gif.write_dma_register(2,DmaRegister::CHCR,0x105u,error));
 assert(chain_gif.gs.rasterized_pixels()>0&&chain_gif.dma.channel(2).complete);
 assert((chain_gif.dma.read_register(2,DmaRegister::CHCR)&0x100u)==0);
 // SIF0 channel-5 chain descriptor transfers EE RAM into IOP RAM.
 Ps2System sif_chain;
 assert(sif_chain.memory.copy_to(0x31000,block,16));
 assert(sif_chain.memory.write32(0x34000,0x71));
 assert(sif_chain.memory.write32(0x34004,16));
 assert(sif_chain.memory.write32(0x34008,0x31000));
 assert(sif_chain.memory.write32(0x3400c,0x1c000500));
 assert(sif_chain.memory.write32(0x35000,1u|(0u<<28))); // REFE, one descriptor QWC
 assert(sif_chain.memory.write32(0x35004,0x34000));
 assert(sif_chain.write_dma_register(5,DmaRegister::TADR,0x35000,error));
 assert(sif_chain.write_dma_register(5,DmaRegister::CHCR,0x105u,error));
 assert(sif_chain.dma.channel(5).complete&&sif_chain.dma.channel(5).transferred_qwc==2);
 uint8_t sif_iop_data[16]{};assert(sif_chain.memory.copy_from(0x1c000500,sif_iop_data,16));
 for(int n=0;n<16;n++)assert(sif_iop_data[n]==block[n]);
 // SIF1 channel-6 chain descriptor transfers IOP RAM back into EE RAM.
 assert(sif_chain.memory.copy_to(0x1c000600,block,16));
 assert(sif_chain.memory.write32(0x34100,0x72));
 assert(sif_chain.memory.write32(0x34104,16));
 assert(sif_chain.memory.write32(0x34108,0x1c000600));
 assert(sif_chain.memory.write32(0x3410c,0x32000));
 assert(sif_chain.memory.write32(0x35100,1u|(0u<<28)));
 assert(sif_chain.memory.write32(0x35104,0x34100));
 assert(sif_chain.write_dma_register(6,DmaRegister::TADR,0x35100,error));
 assert(sif_chain.write_dma_register(6,DmaRegister::CHCR,0x104u,error));
 assert(sif_chain.dma.channel(6).complete);
 uint8_t sif_ee_data[16]{};assert(sif_chain.memory.copy_from(0x32000,sif_ee_data,16));
 for(int n=0;n<16;n++)assert(sif_ee_data[n]==block[n]);
 // SIF0/SIF1 device channels consume queued transfers and expose completion.
 assert(device_dma.memory.copy_to(0x21000,block,16));
 assert(device_dma.sif.send(SifPacket{0x55,16,0x21000,0x22000}));
 assert(device_dma.write_dma_register(5,DmaRegister::MADR,0x21000,error));
 assert(device_dma.write_dma_register(5,DmaRegister::QWC,1,error));
 assert(device_dma.write_dma_register(5,DmaRegister::CHCR,0x100u,error));
 assert(device_dma.dma.channel(5).complete&&device_dma.sif.pending()==0);
 uint8_t sif_dma_bytes[16]{};assert(device_dma.memory.copy_from(0x22000,sif_dma_bytes,16));
 for(int n=0;n<16;n++)assert(sif_dma_bytes[n]==block[n]);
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

 // A real ET_REL fixture: one allocated .text section and one R_MIPS_32 relocation.
 std::vector<uint8_t> mod(52+6*40+4+43+48+14+8,0);
 mod[0]=0x7f;mod[1]='E';mod[2]='L';mod[3]='F';mod[4]=1;mod[5]=1;mod[6]=1;
 put16(mod,16,1);put16(mod,18,8);put16(mod,40,52);put32(mod,32,52);put16(mod,46,40);put16(mod,48,6);put16(mod,50,2);
 const size_t textOff=52+6*40, namesOff=textOff+4, symOff=namesOff+43, strOff=symOff+48, relOff=strOff+14;
 put32(mod,textOff,0x10);
 const uint8_t namesTab[]={0,46,116,101,120,116,0,46,115,104,115,116,114,116,97,98,0,46,115,121,109,116,97,98,0,46,115,116,114,116,97,98,0,46,114,101,108,46,116,101,120,116,0};
 for(size_t i=0;i<sizeof(namesTab);i++)mod[namesOff+i]=uint8_t(namesTab[i]);
 const uint8_t stringsTab[]={0,108,111,99,97,108,0,95,115,116,97,114,116,0};for(size_t i=0;i<sizeof(stringsTab);i++)mod[strOff+i]=uint8_t(stringsTab[i]);
 // Section 1: allocatable text, section 2: names, 3: symbols, 4: strings, 5: REL.
 auto section=[&](int n,uint32_t name,uint32_t type,uint32_t flags,uint32_t off,uint32_t size,uint32_t link,uint32_t info,uint32_t align,uint32_t ents){size_t p=52+size_t(n)*40;put32(mod,p,name);put32(mod,p+4,type);put32(mod,p+8,flags);put32(mod,p+16,off);put32(mod,p+20,size);put32(mod,p+24,link);put32(mod,p+28,info);put32(mod,p+32,align);put32(mod,p+36,ents);};
 section(1,1,1,2,uint32_t(textOff),4,0,0,4,0);
 section(2,7,3,0,uint32_t(namesOff),43,0,0,1,0);
 section(3,17,2,0,uint32_t(symOff),48,4,1,4,16);
 section(4,25,3,0,uint32_t(strOff),14,0,0,1,0);
 section(5,33,9,0,uint32_t(relOff),8,3,1,4,8);
 put32(mod,symOff+16,1);put32(mod,symOff+20,0x20);put16(mod,symOff+30,1);put32(mod,symOff+32,7);put16(mod,symOff+46,1);
 put32(mod,relOff,0);put32(mod,relOff+4,(1u<<8)|2u);
 ImageInfo moduleInfo;std::string moduleError;assert(inspect_elf_irx(mod,moduleInfo,moduleError));
 assert(load_elf_irx(mod,mem,moduleInfo,moduleError));assert(moduleInfo.sections.size()==1);
 uint32_t relocated=0;assert(mem.read32(0x1c001000,relocated));assert(relocated==0x1c001030);
 Ps2System moduleSystem;ImageInfo loadedModule;std::string loadError;assert(moduleSystem.load_irx(mod,loadedModule,loadError));assert(moduleSystem.iop_cpu.pc==0x1000);

 // IOP signed multiply, MFLO, and syscall exception state.
 assert(system.memory.write32(0x1c00001c,(5u<<21)|(2u<<16)|0x18u));
 assert(system.step_iop(error));assert(system.iop_cpu.lo==0xfffffc80u);
 assert(system.memory.write32(0x1c000020,(6u<<11)|0x12u));
 assert(system.step_iop(error));assert(system.iop_cpu.gpr[6]==0xfffffc80u);
 assert(system.memory.write32(0x1c000024,0x0000000cu));
 assert(system.step_iop(error));assert(system.iop_cpu.pc==0x80000080u);
 assert(system.iop_cpu.cop0[14]==36u&&((system.iop_cpu.cop0[13]>>2)&31u)==8u);
 assert(system.memory.write32(0x1c000080,(0x10u<<26)|(2u<<16)|(14u<<11)));
 assert(system.step_iop(error));assert(system.iop_cpu.gpr[2]==36u&&system.iop_cpu.pc==0x80000084u);
 // R3000A little-endian unaligned word merge operations.
 assert(system.memory.write32(0x1c000200,0xaabbccddu));
 system.iop_cpu.gpr[1]=0x200;system.iop_cpu.gpr[10]=0x11223344u;
 system.iop_cpu.pc=0x100;
 assert(system.memory.write32(0x1c000100,(0x22u<<26)|(1u<<21)|(10u<<16)));
 assert(system.step_iop(error));assert(system.iop_cpu.gpr[10]==0xdd223344u);
 system.iop_cpu.gpr[10]=0x11223344u;system.iop_cpu.pc=0x104;
 assert(system.memory.write32(0x1c000104,(0x26u<<26)|(1u<<21)|(10u<<16)|3u));
 assert(system.step_iop(error));assert(system.iop_cpu.gpr[10]==0x112233aau);
 system.iop_cpu.gpr[10]=0x11223344u;system.iop_cpu.pc=0x108;
 assert(system.memory.write32(0x1c000108,(0x2au<<26)|(1u<<21)|(10u<<16)));
 assert(system.step_iop(error));assert(system.memory.read32(0x1c000200,relocated)&&relocated==0xaabbcc11u);
 assert(system.memory.write32(0x1c000200,0xaabbccddu));system.iop_cpu.pc=0x10c;
 assert(system.memory.write32(0x1c00010c,(0x2eu<<26)|(1u<<21)|(10u<<16)|3u));
 assert(system.step_iop(error));assert(system.memory.read32(0x1c000200,relocated)&&relocated==0x44bbccddu);

 // IOP REGIMM link branches and JALR's explicitly selected link register.
 system.iop_cpu.pc=0x300;system.iop_cpu.gpr[1]=0xffffffffu;
 assert(system.memory.write32(0x1c000300,(1u<<26)|(1u<<21)|(16u<<16)|1u));
 assert(system.memory.write32(0x1c000304,(9u<<26)|(2u<<16)|9u));
 assert(system.step_iop(error));
 assert(system.iop_cpu.gpr[31]==0x308u&&system.iop_cpu.delay_pending&&system.iop_cpu.pc==0x304u);
 assert(system.step_iop(error));
 assert(system.iop_cpu.gpr[2]==9u&&system.iop_cpu.pc==0x308u&&!system.iop_cpu.delay_pending);
 system.iop_cpu.pc=0x320;system.iop_cpu.gpr[1]=0x340;system.iop_cpu.gpr[31]=0xdeadbeefu;
 assert(system.memory.write32(0x1c000320,(1u<<21)|0x09u));
 assert(system.memory.write32(0x1c000324,0));
 assert(system.step_iop(error));assert(system.iop_cpu.gpr[31]==0xdeadbeefu&&system.iop_cpu.delay_pending);
 assert(system.step_iop(error));assert(system.iop_cpu.pc==0x340u);
 // IOP ADDI and ADD overflow enter the arithmetic exception vector.
 system.iop_cpu.pc=0x380;system.iop_cpu.gpr[1]=0x7fffffffu;
 assert(system.memory.write32(0x1c000380,(0x08u<<26)|(1u<<21)|(2u<<16)|1u));
 assert(system.step_iop(error));assert(system.iop_cpu.pc==0x80000080u);
 assert(system.iop_cpu.cop0[14]==0x380u&&((system.iop_cpu.cop0[13]>>2)&31u)==12u);
 system.iop_cpu.pc=0x3a0;system.iop_cpu.gpr[1]=0x7fffffffu;system.iop_cpu.gpr[2]=1;
 assert(system.memory.write32(0x1c0003a0,(1u<<21)|(2u<<16)|(3u<<11)|0x20u));
 assert(system.step_iop(error));assert(system.iop_cpu.pc==0x80000080u);
 assert(system.iop_cpu.cop0[14]==0x3a0u&&((system.iop_cpu.cop0[13]>>2)&31u)==12u);
 std::cout << "PS2 subsystem tests passed" << std::endl;
}