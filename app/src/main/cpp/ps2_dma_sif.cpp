#include "ps2_dma_sif.h"
namespace ps2 {
bool DmaController::start_normal(size_t id,uint32_t src,uint32_t dst,uint32_t qwc,MemoryBus& bus,std::string& e){
 if(id>=kChannels){e="invalid DMA channel";return false;}auto& c=channels_[id];if(c.busy){e="DMA channel already busy";return false;}
 if(qwc>0x100000u){e="DMA transfer exceeds safety limit";return false;}
 const uint64_t bytes=uint64_t(qwc)*16;if(bytes>SIZE_MAX){e="DMA size overflow";return false;}
 std::vector<uint8_t> buffer(static_cast<size_t>(bytes));if(bytes&&!bus.copy_from(src,buffer.data(),buffer.size())){e="DMA source is unmapped";return false;}
 c={src+static_cast<uint32_t>(bytes),0,0,true,false,0};
 if(bytes&&!bus.copy_to(dst,buffer.data(),buffer.size())){c.busy=false;e="DMA destination is unmapped";return false;}
 c.qwc=qwc;c.busy=false;c.complete=true;c.transferred_qwc=qwc;return true;
}
bool DmaController::start_chain(size_t id,uint32_t tag,uint32_t dst,MemoryBus& bus,std::string& e){
 if(id>=kChannels){e="invalid DMA channel";return false;}auto& c=channels_[id];if(c.busy){e="DMA channel already busy";return false;}
 c.busy=true;c.complete=false;c.tadr=tag;uint32_t cursor=tag,output=dst;size_t guard=0;
 while(++guard<=65536){uint8_t raw[16];if(!bus.copy_from(cursor,raw,16)){e="DMA tag address unmapped";c.busy=false;return false;}
 uint32_t lo=uint32_t(raw[0])|(uint32_t(raw[1])<<8)|(uint32_t(raw[2])<<16)|(uint32_t(raw[3])<<24);
 uint32_t hi=uint32_t(raw[4])|(uint32_t(raw[5])<<8)|(uint32_t(raw[6])<<16)|(uint32_t(raw[7])<<24);
 uint16_t qwc=uint16_t(lo);uint8_t idtag=uint8_t((lo>>28)&7);uint32_t addr=hi&0x7ffffff0u;
 cursor+=16;
 if(qwc){std::vector<uint8_t> data(size_t(qwc)*16);if(!bus.copy_from(addr?addr:cursor,data.data(),data.size())||!bus.copy_to(output,data.data(),data.size())){e="DMA chain payload is unmapped";c.busy=false;return false;}output+=uint32_t(data.size());c.transferred_qwc+=qwc;}
 c.tadr=cursor;
 if(idtag==0||idtag==3){c.busy=false;c.complete=true;c.madr=output;return true;} // REFE / END
 if(idtag==1||idtag==2)cursor=addr; // CNT / NEXT
 }
 c.busy=false;e="DMA chain exceeded tag safety limit";return false;
}
bool SifBridge::send(const SifPacket&p){if(fifo_.size()>=256)return false;fifo_.push_back(p);return true;}
bool SifBridge::receive(SifPacket&p){if(fifo_.empty())return false;p=fifo_.front();fifo_.pop_front();return true;}
bool SifBridge::transfer(const SifPacket&p,MemoryBus&m,std::string&e){if(p.size>16u*1024u*1024u){e="SIF packet exceeds transfer limit";return false;}std::vector<uint8_t>b(p.size);if(p.size&&!m.copy_from(p.source,b.data(),b.size())){e="SIF source unmapped";return false;}if(p.size&&!m.copy_to(p.destination,b.data(),b.size())){e="SIF destination unmapped";return false;}return true;}
}
