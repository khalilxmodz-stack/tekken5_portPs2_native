#include "ps2_loader.h"
#include <algorithm>
namespace ps2 { namespace {
uint16_t u16(const std::vector<uint8_t>&b,size_t o){return uint16_t(b[o])|(uint16_t(b[o+1])<<8);}
uint32_t u32(const std::vector<uint8_t>&b,size_t o){return uint32_t(b[o])|(uint32_t(b[o+1])<<8)|(uint32_t(b[o+2])<<16)|(uint32_t(b[o+3])<<24);}
bool range(size_t n,uint64_t o,uint64_t len){return o<=n&&len<=uint64_t(n)-o;}
}
bool inspect_elf_irx(const std::vector<uint8_t>& b,ImageInfo& out,std::string& e){
 out=ImageInfo{};if(b.size()<52){e="file is shorter than ELF32 header";return false;}
 if(b[0]!=0x7f||b[1]!='E'||b[2]!='L'||b[3]!='F'||b[4]!=1||b[5]!=1||b[6]!=1){e="expected ELF32 little-endian image";return false;}
 out.type=u16(b,16);out.machine=u16(b,18);out.entry=u32(b,24);
 if(out.machine!=8){e="ELF machine is not MIPS";return false;}
 if(out.type!=2&&out.type!=3&&out.type!=1){e="unsupported ELF object type";return false;}
 const uint32_t phoff=u32(b,28),shoff=u32(b,32);const uint16_t phents=u16(b,42),phnum=u16(b,44),shents=u16(b,46),shnum=u16(b,48);
 // IRX modules are commonly relocatable MIPS ELF objects, not directly executable.
 out.is_irx=(out.type==1)||(b.size()>=3&&b[0]=='I'&&b[1]=='R'&&b[2]=='X');
 if(out.type==1){
   if(shents<40||!range(b.size(),shoff,uint64_t(shents)*shnum)){e="invalid IRX section table";return false;}
   for(uint16_t i=0;i<shnum;i++){size_t o=shoff+size_t(i)*shents;uint32_t name=u32(b,o),off=u32(b,o+16),sz=u32(b,o+20);if(!range(b.size(),off,sz)){e="IRX section outside file";return false;}(void)name;}
   out.module_name="MIPS relocatable module (section metadata validated; relocations not applied)";
   return true;
 }
 if(phents<32||!range(b.size(),phoff,uint64_t(phents)*phnum)){e="invalid ELF program header table";return false;}
 for(uint16_t i=0;i<phnum;i++){size_t o=phoff+size_t(i)*phents;if(u32(b,o)!=1)continue;LoadSegment s;s.address=u32(b,o+8);s.file_size=u32(b,o+16);s.memory_size=u32(b,o+20);s.flags=u32(b,o+24);uint32_t off=u32(b,o+4);if(s.file_size>s.memory_size||!range(b.size(),off,s.file_size)){e="invalid ELF load segment";return false;}if(uint64_t(s.address)+s.memory_size>0x100000000ULL){e="ELF segment address overflow";return false;}out.segments.push_back(s);}
 if(out.segments.empty()){e="ELF has no PT_LOAD segments";return false;}return true;
}
bool load_elf_irx(const std::vector<uint8_t>& b,MemoryBus& m,ImageInfo& info,std::string& e){
 if(!inspect_elf_irx(b,info,e)) return false;\n if(info.is_irx){e="IRX relocations and module imports are not implemented; module inspected only";return false;}
 for(const auto&s:info.segments){uint32_t off=0; // Re-read p_offset by matching program-header order.
   const uint32_t phoff=u32(b,28);const uint16_t ents=u16(b,42),num=u16(b,44);bool found=false;
   for(uint16_t i=0;i<num;i++){size_t p=phoff+size_t(i)*ents;if(u32(b,p)==1&&u32(b,p+8)==s.address&&u32(b,p+16)==s.file_size&&u32(b,p+20)==s.memory_size){off=u32(b,p+4);found=true;break;}}
   if(!found||!m.copy_to(s.address,b.data()+off,s.file_size)){e="ELF segment destination is unmapped";return false;}
   std::vector<uint8_t> zeros(s.memory_size-s.file_size,0);if(!zeros.empty()&&!m.copy_to(s.address+s.file_size,zeros.data(),zeros.size())){e="ELF BSS destination is unmapped";return false;}
 }
 return true;
}
}
