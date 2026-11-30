#pragma once
#include "ps2_memory.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace ps2 {

enum class DmaRegister : uint8_t { CHCR, MADR, QWC, TADR };
struct DmaChannel {
    uint32_t chcr=0, madr=0, qwc=0, tadr=0;
    bool busy=false, complete=false, irq=false;
    uint64_t transferred_qwc=0;
};

class DmaController {
public:
    static constexpr size_t kChannels=10;
    static constexpr size_t kMaxChainTags=65536;
    bool write_register(size_t channel,DmaRegister reg,uint32_t value,std::string& error);
    uint32_t read_register(size_t channel,DmaRegister reg) const;
    void finish_device_transfer(size_t channel,bool success,bool irq=false);
    DmaChannel& channel(size_t i) { return channels_.at(i); }
    const DmaChannel& channel(size_t i) const { return channels_.at(i); }
    bool start_normal(size_t channel, uint32_t source, uint32_t destination,
                      uint32_t qwc, MemoryBus& bus, std::string& error);
    // Executes the PS2 DMAtag ID flow: REFE, CNT, NEXT, REF, REFS,
    // CALL, RET and END. Payload is copied in 16-byte QWC units.
    bool start_chain(size_t channel, uint32_t tag_address, uint32_t destination,
                     MemoryBus& bus, std::string& error,
                     const std::function<bool(const std::vector<uint8_t>&,std::string&)>& device_sink = {});
private:
    std::array<DmaChannel,kChannels> channels_{};
};

struct SifPacket {
    uint32_t command=0, size=0, source=0, destination=0;
};

class SifBridge {
public:
    static constexpr size_t kQueueCapacity=256;
    static constexpr uint32_t kMaxTransferBytes=16u*1024u*1024u;
    bool send(const SifPacket& packet);
    bool receive(SifPacket& packet);
    size_t pending() const { return fifo_.size(); }
    bool transfer(const SifPacket& packet, MemoryBus& memory, std::string& error);
    // Process exactly one queued SIF packet. Failed transfers are reported and
    // the packet is consumed, matching a completed (but failed) software request.
    bool process_one(MemoryBus& memory, SifPacket& processed, std::string& error);
    // Chain payload consists of bounded 16-byte SIF descriptors: command,size,source,destination.
    // Channel 5 is EE-to-IOP; channel 6 is IOP-to-EE.
    bool process_chain_payload(const std::vector<uint8_t>& payload, MemoryBus& memory,
                               bool ee_to_iop, uint64_t& transferred_qwc, std::string& error);
private:
    std::deque<SifPacket> fifo_;
};

}
