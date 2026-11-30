#pragma once
#include "ps2_memory.h"
#include <cstdint>
#include <string>
#include <vector>
namespace ps2 {
struct LoadSegment {uint32_t address=0,file_size=0,memory_size=0,flags=0;};
struct ImageInfo {bool is_irx=false;uint16_t type=0,machine=0;uint32_t entry=0;std::vector<LoadSegment> segments;std::string module_name;};
bool inspect_elf_irx(const std::vector<uint8_t>& image,ImageInfo& info,std::string& error);
bool load_elf_irx(const std::vector<uint8_t>& image,MemoryBus& memory,ImageInfo& info,std::string& error);
}
