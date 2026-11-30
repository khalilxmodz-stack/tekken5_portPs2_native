#include "ps2_loader.h"
#include <algorithm>
#include <limits>
#include <map>
namespace ps2 { namespace {
uint16_t u16(const std::vector<uint8_t>&b,size_t o){return uint16_t(b[o])|(uint16_t(b[o+1])<<8);}
uint32_t u32(const std::vector<uint8_t>&b,size_t o){return uint32_t(b[o])|(uint32_t(b[o+1])<<8)|(uint32_t(b[o+2])<<16)|(uint32_t(b[o+3])<<24);}
void put32(std::vector<uint8_t>&b,size_t o,uint32_t v){for(unsigned i=0;i<4;i++)b[o+i]=uint8_t(v>>(8*i));}
bool range(size_t n,uint64_t o,uint64_t len){return o<=n&&len<=uint64_t(n)-o;}
struct Section {uint32_t name=0,type=0,flags=0,address=0,offset=0,size=0,link=0,info=0,align=0,entsize=0;};
struct Write {uint32_t address=0;std::vector<uint8_t> bytes;};
std::string str_at(const std::vector<uint8_t>&b,const Section&s,uint32_t off){
 if(off>=s.size||!range(b.size(),uint64_t(s.offset)+off,1))return {};
 size_t p=s.offset+off,end=s.offset+s.size,q=p;while(q<end&&b[q])++q;
 return std::string(reinterpret_cast<const char*>(b.data()+p),q-p);
}
}
bool inspect_elf_irx(const std::vector<uint8_t>& b,ImageInfo& out,std::string& e){
 out=ImageInfo{};if(b.size()<52){e="file is shorter than ELF32 header";return false;}
 if(b[0]!=0x7f||b[1]!='E'||b[2]!='L'||b[3]!='F'||b[4]!=1||b[5]!=1||b[6]!=1){e="expected ELF32 little-endian image";return false;}
 out.type=u16(b,16);out.machine=u16(b,18);out.entry=u32(b,24);
 if(out.machine!=8){e="ELF machine is not MIPS";return false;}
 if(out.type!=2&&out.type!=3&&out.type!=1){e="unsupported ELF object type";return false;}
 const uint32_t phoff=u32(b,28),shoff=u32(b,32);const uint16_t ehsize=u16(b,40),phents=u16(b,42),phnum=u16(b,44),shents=u16(b,46),shnum=u16(b,48);
 if(ehsize<52){e="invalid ELF header size";return false;}
 out.is_irx=out.type==1;
 if(out.type==1){
  if(shents<40||shnum==0||!range(b.size(),shoff,uint64_t(shents)*shnum)){e="invalid IRX section table";return false;}
  for(uint16_t i=0;i<shnum;i++){size_t o=shoff+size_t(i)*shents;uint32_t type=u32(b,o+4),off=u32(b,o+16),sz=u32(b,o+20);if(type!=8&&!range(b.size(),off,sz)){e="IRX section outside file";return false;}}
  out.module_name="MIPS relocatable module";return true;
 }
 if(phents<32||phnum==0||!range(b.size(),phoff,uint64_t(phents)*phnum)){e="invalid ELF program header table";return false;}
 for(uint16_t i=0;i<phnum;i++){size_t o=phoff+size_t(i)*phents;if(u32(b,o)!=1)continue;LoadSegment s;s.address=u32(b,o+8);s.file_size=u32(b,o+16);s.memory_size=u32(b,o+20);s.flags=u32(b,o+24);uint32_t off=u32(b,o+4),align=u32(b,o+28);if(s.file_size>s.memory_size||!range(b.size(),off,s.file_size)){e="invalid ELF load segment";return false;}if(align>1&&((align&(align-1))!=0||(off%align)!=(s.address%align))){e="invalid ELF segment alignment";return false;}uint32_t physical=s.address;if((physical&0xe0000000u)==0x80000000u||(physical&0xe0000000u)==0xa0000000u)physical&=0x1fffffffu;if(uint64_t(physical)+s.memory_size>MemoryBus::kEeRamSize){e="ELF segment is outside mapped EE RAM";return false;}out.segments.push_back(s);}
 if(out.segments.empty()){e="ELF has no PT_LOAD segments";return false;}
 bool executable_entry=false;uint32_t entry=out.entry;if((entry&0xe0000000u)==0x80000000u||(entry&0xe0000000u)==0xa0000000u)entry&=0x1fffffffu;
 for(const auto&s:out.segments){uint32_t start=s.address;if((start&0xe0000000u)==0x80000000u||(start&0xe0000000u)==0xa0000000u)start&=0x1fffffffu;if((s.flags&1u)&&entry>=start&&uint64_t(entry)<uint64_t(start)+s.memory_size)executable_entry=true;}
 if(!executable_entry){e="ELF entry point is not inside an executable PT_LOAD segment";return false;}return true;
}
bool load_elf_irx(const std::vector<uint8_t>& b,MemoryBus& m,ImageInfo& info,std::string& e,const ImportResolver& resolver){
 if(!inspect_elf_irx(b,info,e))return false;
 if(!info.is_irx){
  const uint32_t phoff=u32(b,28);const uint16_t ents=u16(b,42),num=u16(b,44);std::vector<Write>writes;
  for(uint16_t i=0;i<num;i++){size_t p=phoff+size_t(i)*ents;if(u32(b,p)!=1)continue;const uint32_t off=u32(b,p+4),addr=u32(b,p+8),filesz=u32(b,p+16),memsz=u32(b,p+20);
   uint32_t physical=addr;if((physical&0xe0000000u)==0x80000000u||(physical&0xe0000000u)==0xa0000000u)physical&=0x1fffffffu;if(uint64_t(physical)+memsz>MemoryBus::kEeRamSize){e="ELF segment is outside mapped EE RAM";return false;}
   Write w;w.address=addr;w.bytes.assign(memsz,0);std::copy(b.begin()+off,b.begin()+off+filesz,w.bytes.begin());writes.push_back(std::move(w));
  }
  for(const auto&w:writes)if(!m.copy_to(w.address,w.bytes.data(),w.bytes.size())){e="ELF segment destination is unmapped";return false;}
  return true;
 }
 const uint32_t shoff=u32(b,32);const uint16_t shents=u16(b,46),shnum=u16(b,48),shstr=u16(b,50);
 if(shents<40||shnum==0||shstr>=shnum){e="invalid IRX section metadata";return false;}
 std::vector<Section> sh(shnum);
 for(uint16_t i=0;i<shnum;i++){size_t p=shoff+size_t(i)*shents;sh[i]={u32(b,p),u32(b,p+4),u32(b,p+8),u32(b,p+12),u32(b,p+16),u32(b,p+20),u32(b,p+24),u32(b,p+28),u32(b,p+32),u32(b,p+36)};}
 const Section& names=sh[shstr];if(names.type!=3||!range(b.size(),names.offset,names.size)){e="invalid IRX section-name string table";return false;}
 constexpr uint32_t kIopBase=0x1c000000u;uint32_t cursor=0x1000;
 std::vector<Write>writes(shnum);std::vector<uint32_t> addresses(shnum,0);
 for(uint16_t i=0;i<shnum;i++){
  const Section&s=sh[i];if(!(s.flags&2)||s.size==0)continue;
  uint32_t a=s.align>1?s.align:1;if((a&(a-1))!=0||a>0x100000){e="invalid IRX section alignment";return false;}
  cursor=(cursor+a-1)&~(a-1);if(uint64_t(cursor)+s.size>MemoryBus::kIopRamSize){e="IRX allocatable sections exceed IOP RAM";return false;}
  addresses[i]=kIopBase+cursor;writes[i].address=addresses[i];writes[i].bytes.assign(s.size,0);
  if(s.type!=8){if(!range(b.size(),s.offset,s.size)){e="IRX section data outside file";return false;}std::copy(b.begin()+s.offset,b.begin()+s.offset+s.size,writes[i].bytes.begin());}
  cursor+=s.size;info.sections.push_back({str_at(b,names,s.name),addresses[i],s.size,s.flags});
 }
 struct PendingHi{size_t offset;uint32_t addend;}; 
 for(uint16_t ri=0;ri<shnum;ri++){
  const Section&r=sh[ri];if(r.type!=9)continue;
  if(r.info>=shnum||r.link>=shnum||sh[r.info].size==0||sh[r.link].type!=2||r.entsize<8||r.size%r.entsize){e="invalid IRX relocation section";return false;}
  const Section&symtab=sh[r.link];if(symtab.entsize<16||symtab.size%symtab.entsize||symtab.link>=shnum||sh[symtab.link].type!=3){e="invalid IRX symbol table";return false;}
  const Section&strtab=sh[symtab.link];uint32_t gp=0;bool has_gp=false;
  for(uint32_t so=0;so+16<=symtab.size;so+=symtab.entsize){size_t p=symtab.offset+so;std::string n=str_at(b,strtab,u32(b,p));uint16_t ndx=u16(b,p+14);if(n=="_gp"&&ndx<shnum&&addresses[ndx]){gp=addresses[ndx]+u32(b,p+4);has_gp=true;break;}}
  std::map<uint32_t,std::vector<PendingHi>> pending;
  for(uint32_t ro=0;ro<r.size;ro+=r.entsize){
   const uint32_t off=u32(b,r.offset+ro),riinfo=u32(b,r.offset+ro+4),sym=riinfo>>8,type=riinfo&255;
   if(!range(writes[r.info].bytes.size(),off,4)){e="IRX relocation offset outside target section";return false;}
   if(uint64_t(sym)*symtab.entsize+16>symtab.size){e="IRX relocation symbol index outside table";return false;}
   const size_t so=symtab.offset+size_t(sym)*symtab.entsize;const uint32_t nameoff=u32(b,so),value=u32(b,so+4);const uint16_t shndx=u16(b,so+14);const std::string symbol_name=str_at(b,strtab,nameoff);
   uint32_t S=0;
   if(shndx==0){const std::string name=str_at(b,strtab,nameoff);if(name.empty()||!resolver||!resolver(name,S)){e="unresolved IRX import: "+name;return false;}}
   else if(shndx==0xfff1)S=value;
   else if(shndx<shnum)S=addresses[shndx]+value;
   else {e="unsupported IRX symbol section index";return false;}
   uint32_t A=u32(writes[r.info].bytes,off),P=addresses[r.info]+off;
   switch(type){
    case 0:break;
    case 1:put32(writes[r.info].bytes,off,uint32_t(int32_t(int16_t(A))+int32_t(S)));break;
    case 7:{if(!has_gp){e="R_MIPS_GPREL16 requires a defined _gp symbol";return false;}int64_t value=int64_t(S)+int16_t(A&0xffffu)-int64_t(gp);if(value<-32768||value>32767){e="R_MIPS_GPREL16 overflow";return false;}put32(writes[r.info].bytes,off,(A&0xffff0000u)|(uint16_t(value)));break;}
    case 10:{int64_t addend=int64_t(int16_t(A&0xffffu))*4;int64_t delta=int64_t(S)+addend-int64_t(P+4);if((delta&3)!=0||delta/4<-32768||delta/4>32767){e="R_MIPS_PC16 branch displacement overflow";return false;}put32(writes[r.info].bytes,off,(A&0xffff0000u)|uint16_t(delta/4));break;}
    case 12:{if(!has_gp){e="R_MIPS_GPREL32 requires a defined _gp symbol";return false;}put32(writes[r.info].bytes,off,A+S-gp);break;}
    case 2:put32(writes[r.info].bytes,off,A+S);break;
    case 4:{uint32_t instr=A;uint32_t addend=(instr&0x03ffffffu)<<2;uint32_t target_addr=S+addend;if((target_addr&3)||((target_addr^ (P+4))&0xf0000000u)){e="R_MIPS_26 target is unaligned or outside jump region";return false;}put32(writes[r.info].bytes,off,(instr&0xfc000000u)|((target_addr>>2)&0x03ffffffu));break;}
    case 5:pending[sym].push_back({off,(A&0xffffu)<<16});break;
    case 6:{int32_t low=int16_t(A&0xffffu);for(const auto&hi:pending[sym]){uint32_t v=S+uint32_t(hi.addend)+uint32_t(low);uint32_t old=u32(writes[r.info].bytes,hi.offset);put32(writes[r.info].bytes,hi.offset,(old&0xffff0000u)|((v+0x8000u)>>16));}pending[sym].clear();put32(writes[r.info].bytes,off,(A&0xffff0000u)|((S+uint32_t(low))&0xffffu));break;}
    default:e="unsupported IRX MIPS relocation type "+std::to_string(type);return false;
   }
  }
  for(const auto&entry:pending)if(!entry.second.empty()){e="IRX HI16 relocation has no matching LO16";return false;}
 }
 info.entry=0;
 for(uint16_t si=0;si<shnum;si++)if(sh[si].type==2&&sh[si].entsize>=16&&sh[si].link<shnum&&sh[sh[si].link].type==3){const Section&st=sh[si];const Section&strings=sh[st.link];for(uint32_t so=0;so+16<=st.size;so+=st.entsize){size_t p=st.offset+so;std::string n=str_at(b,strings,u32(b,p));uint16_t ndx=u16(b,p+14);if((n=="_start"||n=="module_start")&&ndx<shnum&&addresses[ndx]){info.entry=addresses[ndx]+u32(b,p+4);break;}}if(info.entry)break;}
 if(!info.entry){e="IRX module has no _start or module_start symbol";return false;}
 // Commit only after every section, relocation and startup symbol has validated.
 for(const auto&w:writes)if(!w.bytes.empty()&&!m.copy_to(w.address,w.bytes.data(),w.bytes.size())){e="IRX section destination is unmapped";return false;}
 return true;
}
}
