#include "ps2_memory.h"
namespace ps2 {
MemoryBus::MemoryBus():ee_ram_(kEeRamSize),iop_ram_(kIopRamSize),scratchpad_(kScratchpadSize){}
bool MemoryBus::locate(uint32_t a,size_t n,Region& r,size_t& o) const {
    // EE cached/uncached KSEG aliases map to the same 29-bit physical window.
    if((a&0xe0000000u)==0x80000000u||(a&0xe0000000u)==0xa0000000u) a&=0x1fffffffu;
    if(uint64_t(a)+n>0x100000000ULL){error_="address overflow";return false;}
    if(a<kEeRamSize && uint64_t(a)+n<=kEeRamSize){r=Region::EeRam;o=a;return true;}
    if(a>=0x70000000u && uint64_t(a-0x70000000u)+n<=scratchpad_.size()){r=Region::Scratchpad;o=a-0x70000000u;return true;}
    if(a>=0x1c000000u && uint64_t(a-0x1c000000u)+n<=iop_ram_.size()){r=Region::IopRam;o=a-0x1c000000u;return true;}
    error_="unmapped PS2 address";return false;
}
bool MemoryBus::read8(uint32_t a,uint8_t& v)const{Region r;size_t o;if(!locate(a,1,r,o))return false;const auto& b=r==Region::EeRam?ee_ram_:(r==Region::IopRam?iop_ram_:scratchpad_);v=b[o];return true;}
bool MemoryBus::read16(uint32_t a,uint16_t& v)const{uint8_t b[2];if((a&1)||!copy_from(a,b,2)){error_="unaligned halfword read";return false;}v=uint16_t(b[0])|(uint16_t(b[1])<<8);return true;}
bool MemoryBus::read32(uint32_t a,uint32_t& v)const{uint8_t b[4];if((a&3)||!copy_from(a,b,4)){error_="unaligned word read";return false;}v=uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);return true;}
bool MemoryBus::read64(uint32_t a,uint64_t& v)const{uint8_t b[8];if((a&7)||!copy_from(a,b,8)){error_="unaligned doubleword read";return false;}v=0;for(int i=0;i<8;i++)v|=uint64_t(b[i])<<(8*i);return true;}
bool MemoryBus::write8(uint32_t a,uint8_t v){Region r;size_t o;if(!locate(a,1,r,o))return false;auto& b=r==Region::EeRam?ee_ram_:(r==Region::IopRam?iop_ram_:scratchpad_);b[o]=v;return true;}
bool MemoryBus::write16(uint32_t a,uint16_t v){uint8_t b[2]={uint8_t(v),uint8_t(v>>8)};if(a&1){error_="unaligned halfword write";return false;}return copy_to(a,b,2);}
bool MemoryBus::write32(uint32_t a,uint32_t v){uint8_t b[4];for(int i=0;i<4;i++)b[i]=uint8_t(v>>(8*i));if(a&3){error_="unaligned word write";return false;}return copy_to(a,b,4);}
bool MemoryBus::write64(uint32_t a,uint64_t v){uint8_t b[8];for(int i=0;i<8;i++)b[i]=uint8_t(v>>(8*i));if(a&7){error_="unaligned doubleword write";return false;}return copy_to(a,b,8);}
bool MemoryBus::copy_to(uint32_t a,const uint8_t* p,size_t n){Region r;size_t o;if((!p&&n)||!locate(a,n,r,o))return false;auto& b=r==Region::EeRam?ee_ram_:(r==Region::IopRam?iop_ram_:scratchpad_);for(size_t i=0;i<n;i++)b[o+i]=p[i];return true;}
bool MemoryBus::copy_from(uint32_t a,uint8_t* p,size_t n)const{Region r;size_t o;if((!p&&n)||!locate(a,n,r,o))return false;const auto& b=r==Region::EeRam?ee_ram_:(r==Region::IopRam?iop_ram_:scratchpad_);for(size_t i=0;i<n;i++)p[i]=b[o+i];return true;}
}
