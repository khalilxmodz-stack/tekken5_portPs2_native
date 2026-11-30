#pragma once
#include "ps2_memory.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace ps2 {
struct LoadSegment {uint32_t address=0,file_size=0,memory_size=0,flags=0;};
struct LoadedSection {std::string name;uint32_t address=0,size=0,flags=0;};
using ImportResolver=std::function<bool(const std::string&,uint32_t&)>;
struct ImageInfo {
 bool is_irx=false;uint16_t type=0,machine=0;uint32_t entry=0;
 std::vector<LoadSegment> segments;
 std::vector<LoadedSection> sections;
 std::string module_name;
};
bool inspect_elf_irx(const std::vector<uint8_t>& image,ImageInfo& info,std::string& error);
// Loads ET_EXEC/ET_DYN PT_LOAD images and relocatable IRX ET_REL sections.
// Undefined IRX symbols are resolved only through the optional import resolver.
bool load_elf_irx(const std::vector<uint8_t>& image,MemoryBus& memory,ImageInfo& info,std::string& error,const ImportResolver& resolver={});
}
