#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>

namespace ps2 {
class MemoryBus {
public:
    static constexpr size_t kEeRamSize=32u*1024u*1024u;
    static constexpr size_t kIopRamSize=2u*1024u*1024u;
    static constexpr size_t kScratchpadSize=16u*1024u;
    MemoryBus();
    bool read8(uint32_t address,uint8_t& value) const;
    bool read16(uint32_t address,uint16_t& value) const;
    bool read32(uint32_t address,uint32_t& value) const;
    bool read64(uint32_t address,uint64_t& value) const;
    bool write8(uint32_t address,uint8_t value);
    bool write16(uint32_t address,uint16_t value);
    bool write32(uint32_t address,uint32_t value);
    bool write64(uint32_t address,uint64_t value);
    bool copy_to(uint32_t address,const uint8_t* data,size_t size);
    bool copy_from(uint32_t address,uint8_t* data,size_t size) const;
    uint8_t* ee_ram_data(){return ee_ram_.data();}
    size_t ee_ram_size() const{return ee_ram_.size();}
    uint8_t* iop_ram_data(){return iop_ram_.data();}
    size_t iop_ram_size() const{return iop_ram_.size();}
    const std::string& last_error() const{return error_;}
private:
    enum class Region { EeRam,IopRam,Scratchpad };
    bool locate(uint32_t address,size_t size,Region& region,size_t& offset) const;
    std::vector<uint8_t> ee_ram_,iop_ram_,scratchpad_;
    mutable std::string error_;
};
}
