#pragma once
#include "ee_cpu.h"
#include "ps2_dma_sif.h"
#include "ps2_gs.h"
#include "ps2_loader.h"
#include "iso9660.h"
#include <cstddef>
#include <cstdint>
#include <string>
namespace ps2 {
struct IopState {
 uint32_t gpr[32]{};
 uint32_t pc=0;
 uint32_t cop0[16]{};
 uint32_t hi=0,lo=0;
 uint32_t exception_count=0;
 uint32_t delayed_target=0;
 bool delay_pending=false;
 bool halted=false;
 uint64_t instructions=0;
};
class Ps2System {
public:
 MemoryBus memory;DmaController dma;SifBridge sif;GraphicsSynthesizer gs;
 ee::CpuState ee_cpu;IopState iop_cpu;
 bool load_elf(const std::vector<uint8_t>& image,ImageInfo& info,std::string& error);
 bool boot_iso(const std::vector<uint8_t>& image,ImageInfo& info,std::string& error);
 bool load_irx(const std::vector<uint8_t>& image,ImageInfo& info,std::string& error,const ImportResolver& resolver={});
 bool step_iop(std::string& error);
 bool step_ee(std::string& error);
 bool process_sif_packet(std::string& error);
 bool submit_gif_from_memory(uint32_t address,size_t bytes,std::string& error);
 bool write_dma_register(size_t channel,DmaRegister reg,uint32_t value,std::string& error);
};
}