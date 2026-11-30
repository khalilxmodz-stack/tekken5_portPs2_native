#include "ps2_dma_sif.h"

#include <limits>

namespace ps2 {
namespace {
uint32_t load32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1])<<8) |
           (uint32_t(p[2])<<16) | (uint32_t(p[3])<<24);
}
bool copy_qwc(MemoryBus& bus, uint32_t source, uint32_t& destination,
              uint32_t qwc, DmaChannel& state, std::string& error) {
    constexpr uint32_t kMaxQwc=0x100000u;
    if (qwc>kMaxQwc) { error="DMA tag QWC exceeds safety limit"; return false; }
    const uint64_t bytes64=uint64_t(qwc)*16u;
    if (bytes64>SIZE_MAX || uint64_t(source)+bytes64>0x100000000ULL ||
        uint64_t(destination)+bytes64>0x100000000ULL) {
        error="DMA payload address overflow"; return false;
    }
    const size_t bytes=static_cast<size_t>(bytes64);
    std::vector<uint8_t> buffer(bytes);
    if (bytes && !bus.copy_from(source,buffer.data(),bytes)) {
        error="DMA payload source is unmapped"; return false;
    }
    if (bytes && !bus.copy_to(destination,buffer.data(),bytes)) {
        error="DMA payload destination is unmapped"; return false;
    }
    destination+=static_cast<uint32_t>(bytes);
    state.transferred_qwc+=qwc;
    return true;
}
}

bool DmaController::write_register(size_t id,DmaRegister reg,uint32_t value,std::string& error) {
    if(id>=kChannels){error="invalid DMA channel";return false;}
    auto& c=channels_[id];
    switch(reg){
        case DmaRegister::CHCR: c.chcr=value; c.complete=false; c.irq=false; break;
        case DmaRegister::MADR: c.madr=value; break;
        case DmaRegister::QWC: c.qwc=value; break;
        case DmaRegister::TADR: c.tadr=value; break;
    }
    return true;
}
uint32_t DmaController::read_register(size_t id,DmaRegister reg) const {
    const auto& c=channels_.at(id);
    switch(reg){
        case DmaRegister::CHCR:return c.chcr;
        case DmaRegister::MADR:return c.madr;
        case DmaRegister::QWC:return c.qwc;
        case DmaRegister::TADR:return c.tadr;
    }
    return 0;
}
void DmaController::finish_device_transfer(size_t id,bool success,bool irq) {
    auto& c=channels_.at(id);
    c.busy=false;c.complete=success;c.irq=success&&irq;
    c.chcr&=~0x100u;
    if(success)c.qwc=0;
}
bool DmaController::start_normal(size_t id,uint32_t src,uint32_t dst,
                                 uint32_t qwc,MemoryBus& bus,std::string& error) {
    if (id>=kChannels) { error="invalid DMA channel"; return false; }
    auto& c=channels_[id];
    if (c.busy) { error="DMA channel already busy"; return false; }
    if ((src&15u)||(dst&15u)) { error="DMA source and destination must be QWC aligned"; return false; }
    DmaChannel next{};
    next.busy=true; next.madr=src; next.qwc=qwc;
    uint32_t output=dst;
    if (!copy_qwc(bus,src,output,qwc,next,error)) { c.busy=false; return false; }
    next.madr=src+qwc*16u;
    next.busy=false; next.complete=true;
    c=next;
    return true;
}

bool DmaController::start_chain(size_t id,uint32_t tag_address,uint32_t dst,
                                MemoryBus& bus,std::string& error,
                                const std::function<bool(const std::vector<uint8_t>&,std::string&)>& device_sink) {
    if (id>=kChannels) { error="invalid DMA channel"; return false; }
    auto& channel=channels_[id];
    if (channel.busy) { error="DMA channel already busy"; return false; }
    if ((tag_address&15u)||(dst&15u)) {
        error="DMA chain tag and destination must be QWC aligned"; return false;
    }

    DmaChannel state{};
    state.busy=true;
    state.tadr=tag_address;
    uint32_t cursor=tag_address, output=dst;
    std::array<uint32_t,2> return_stack{};
    size_t stack_depth=0;
    std::vector<uint8_t> device_payload;
    constexpr size_t kMaxDevicePayload=64u*1024u*1024u;

    for (size_t count=0;count<kMaxChainTags;count++) {
        uint8_t raw[16]{};
        if (!bus.copy_from(cursor,raw,sizeof(raw))) {
            error="DMA tag address is unmapped"; state.busy=false; channel=state; return false;
        }
        const uint32_t control=load32(raw);
        const uint32_t address_word=load32(raw+4);
        const uint32_t qwc=control&0xffffu;
        const uint32_t tag_id=(control>>28)&7u;
        const bool irq=(control&0x80000000u)!=0;
        const bool spr=(address_word&0x80000000u)!=0;
        const uint32_t tag_address_data=address_word&0x7ffffff0u;
        const uint32_t inline_data=cursor+16u;
        if (spr) {
            error="DMA scratchpad (SPR) tags are not supported by the current bus";
            state.busy=false; channel=state; return false;
        }
        if (uint64_t(cursor)+16u>0x100000000ULL) {
            error="DMA tag cursor overflow"; state.busy=false; channel=state; return false;
        }

        uint32_t payload=inline_data;
        switch (tag_id) {
            case 0: // REFE: external reference, then terminate.
            case 3: // REF: external reference, then continue at the next tag.
            case 4: // REFS: stall-controlled reference; timing stall is not modelled.
                payload=tag_address_data;
                break;
            case 1: // CNT: payload follows the tag inline.
            case 2: // NEXT: inline payload, then jump to ADDR.
            case 5: // CALL: inline payload, then push return address and jump.
            case 6: // RET: inline payload, then return.
            case 7: // END: inline payload, then terminate.
                break;
            default:
                error="invalid DMA tag ID"; state.busy=false; channel=state; return false;
        }

        if (qwc && (payload&15u)) {
            error="DMA payload is not QWC aligned";
            state.busy=false; channel=state; return false;
        }
        if (device_sink) {
            const uint64_t payload_bytes=uint64_t(qwc)*16u;
            if (payload_bytes>kMaxDevicePayload-device_payload.size() ||
                uint64_t(payload)+payload_bytes>0x100000000ULL) {
                error="DMA device-chain payload exceeds safety limit";
                state.busy=false; channel=state; return false;
            }
            const size_t old_size=device_payload.size();
            device_payload.resize(old_size+static_cast<size_t>(payload_bytes));
            if (payload_bytes && !bus.copy_from(payload,device_payload.data()+old_size,
                                                static_cast<size_t>(payload_bytes))) {
                error="DMA device-chain payload source is unmapped";
                state.busy=false; channel=state; return false;
            }
            state.transferred_qwc+=qwc;
        } else if (!copy_qwc(bus,payload,output,qwc,state,error)) {
            state.busy=false; channel=state; return false;
        }
        cursor=inline_data;
        state.tadr=cursor;
        state.irq=state.irq||irq;

        if (tag_id==0 || tag_id==7) {
            if (device_sink && !device_sink(device_payload,error)) {
                state.busy=false; channel=state; return false;
            }
            state.madr=device_sink ? cursor : output;
            state.qwc=0; state.busy=false;
            state.complete=true; channel=state; return true;
        }
        if (tag_id==2) cursor=tag_address_data;
        else if (tag_id==5) {
            if (stack_depth>=return_stack.size()) {
                error="DMA CALL stack overflow"; state.busy=false; channel=state; return false;
            }
            return_stack[stack_depth++]=cursor;
            cursor=tag_address_data;
        } else if (tag_id==6) {
            if (stack_depth==0) {
                error="DMA RET without matching CALL"; state.busy=false; channel=state; return false;
            }
            cursor=return_stack[--stack_depth];
        }
        // CNT, REF and REFS naturally continue at the next tag.
    }
    error="DMA chain exceeded tag safety limit";
    state.busy=false; channel=state;
    return false;
}

bool SifBridge::send(const SifPacket& packet) {
    if (fifo_.size()>=kQueueCapacity || packet.size>kMaxTransferBytes) return false;
    fifo_.push_back(packet);
    return true;
}

bool SifBridge::receive(SifPacket& packet) {
    if (fifo_.empty()) return false;
    packet=fifo_.front(); fifo_.pop_front(); return true;
}

bool SifBridge::transfer(const SifPacket& packet,MemoryBus& memory,std::string& error) {
    if (packet.size>kMaxTransferBytes) {
        error="SIF packet exceeds transfer limit"; return false;
    }
    if (packet.size==0) return true;
    std::vector<uint8_t> bytes(packet.size);
    if (!memory.copy_from(packet.source,bytes.data(),bytes.size())) {
        error="SIF source is unmapped"; return false;
    }
    if (!memory.copy_to(packet.destination,bytes.data(),bytes.size())) {
        error="SIF destination is unmapped"; return false;
    }
    return true;
}

bool SifBridge::process_one(MemoryBus& memory,SifPacket& processed,std::string& error) {
    if (!receive(processed)) { error="SIF queue is empty"; return false; }
    return transfer(processed,memory,error);
}

bool SifBridge::process_chain_payload(const std::vector<uint8_t>& payload,MemoryBus& memory,
                                      bool ee_to_iop,uint64_t& transferred_qwc,
                                      std::string& error) {
    if(payload.empty() || (payload.size()%16u)!=0u) {
        error="SIF chain must contain one or more 16-byte descriptors";
        return false;
    }
    if(payload.size()>kQueueCapacity*16u) {
        error="SIF chain descriptor count exceeds queue capacity";
        return false;
    }
    uint64_t total_qwc=0;
    for(size_t offset=0;offset<payload.size();offset+=16u) {
        const uint32_t command=load32(payload.data()+offset);
        const uint32_t size=load32(payload.data()+offset+4u);
        const uint32_t source=load32(payload.data()+offset+8u);
        const uint32_t destination=load32(payload.data()+offset+12u);
        if(size>kMaxTransferBytes) {
            error="SIF chain descriptor exceeds transfer limit";
            return false;
        }
        const auto ee_address=[](uint32_t a){return a<MemoryBus::kEeRamSize ||
            (a>=0x80000000u && a<0x82000000u) || (a>=0xa0000000u && a<0xa2000000u);};
        const auto iop_address=[](uint32_t a){return (a>=0x1c000000u &&
            uint64_t(a)+1u<=0x1c000000ULL+MemoryBus::kIopRamSize) || a<MemoryBus::kIopRamSize;};
        if(ee_to_iop ? (!ee_address(source)||!iop_address(destination))
                     : (!iop_address(source)||!ee_address(destination))) {
            error="SIF chain descriptor addresses do not match channel direction";
            return false;
        }
        SifPacket packet{command,size,source,destination};
        if(!transfer(packet,memory,error)) return false;
        total_qwc+=(uint64_t(size)+15u)/16u;
    }
    transferred_qwc+=total_qwc;
    return true;
}
}
