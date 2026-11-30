#pragma once
#include "ps2_memory.h"
#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>
namespace ps2 {
struct DmaChannel {uint32_t madr=0,qwc=0,tadr=0;bool busy=false,complete=false;uint64_t transferred_qwc=0;};
class DmaController {
public:
 static constexpr size_t kChannels=10;
 DmaChannel& channel(size_t i){return channels_.at(i);}
 bool start_normal(size_t channel,uint32_t source,uint32_t destination,uint32_t qwc,MemoryBus& bus,std::string& error);
 bool start_chain(size_t channel,uint32_t tag_address,uint32_t destination,MemoryBus& bus,std::string& error);
private:std::array<DmaChannel,kChannels> channels_{};
};
struct SifPacket {uint32_t command=0,size=0,source=0,destination=0;};
class SifBridge {
public:
 bool send(const SifPacket& packet);
 bool receive(SifPacket& packet);
 size_t pending()const{return fifo_.size();}
 bool transfer(const SifPacket& packet,MemoryBus& memory,std::string& error);
private:std::deque<SifPacket> fifo_;
};
}
