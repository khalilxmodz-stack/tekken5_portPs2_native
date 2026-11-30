#include "ps2_gs.h"

namespace ps2 {
namespace {
uint64_t get64(const uint8_t* p) {
    uint64_t value=0;
    for (int i=0;i<8;i++) value|=uint64_t(p[i])<<(8*i);
    return value;
}
}

GraphicsSynthesizer::GraphicsSynthesizer() : vram_(kVramSize) {}

void GraphicsSynthesizer::write_register(uint8_t address,uint64_t value) {
    regs_[address&0x7f]=value;
    if (address==0x01) {
        color_[0]=uint8_t(value); color_[1]=uint8_t(value>>8);
        color_[2]=uint8_t(value>>16); color_[3]=uint8_t(value>>24);
    }
    if (address==0x05 || address==0x0d) {
        GsVertex vertex;
        vertex.x=uint16_t(value&0xffff);
        vertex.y=uint16_t((value>>16)&0xffff);
        vertex.z=uint32_t((value>>32)&0xffffff);
        vertex.r=color_[0]; vertex.g=color_[1];
        vertex.b=color_[2]; vertex.a=color_[3];
        vertices_.push_back(vertex);
    }
}

bool GraphicsSynthesizer::consume_gif(const uint8_t* data,size_t bytes,
                                      std::string& error) {
    if (!data && bytes) { error="null GIF input"; return false; }
    if (bytes%16) { error="GIF stream is not qword aligned"; return false; }

    size_t position=0;
    while (position<bytes) {
        if (bytes-position<16) { error="truncated GIF tag"; return false; }
        const uint64_t tag_lo=get64(data+position);
        const uint64_t tag_hi=get64(data+position+8);
        position+=16;
        const uint16_t loops=uint16_t(tag_lo&0x7fffu);
        const bool eop=((tag_lo>>15)&1u)!=0;
        const uint8_t format=uint8_t((tag_lo>>58)&3u);
        uint8_t register_count=uint8_t((tag_lo>>60)&15u);
        if (!register_count) register_count=16;
        if (format==3) { error="reserved GIF format"; return false; }

        for (uint32_t loop=0;loop<loops;loop++) {
            const size_t qwords=format==0 ? register_count :
                format==1 ? (register_count+1u)/2u : 1u;
            const size_t payload_bytes=qwords*16u;
            if (payload_bytes>bytes-position) {
                error="GIF payload truncated"; return false;
            }

            if (format==0) { // PACKED: one 128-bit value per register.
                for (uint8_t r=0;r<register_count;r++) {
                    const uint8_t reg=uint8_t((tag_hi>>(4u*(r&15u)))&15u);
                    const uint8_t* q=data+position+size_t(r)*16u;
                    const uint64_t value=get64(q);
                    // A+D carries GS data in the low qword and the GS
                    // register address in bits 0..7 of the high qword.
                    const uint8_t address=reg==0x0e ? uint8_t(get64(q+8)&0x7fu) : reg;
                    write_register(address,value);
                }
            } else if (format==1) { // REGLIST: two 64-bit values per qword.
                for (uint8_t r=0;r<register_count;r++) {
                    const uint8_t reg=uint8_t((tag_hi>>(4u*(r&15u)))&15u);
                    const uint64_t value=get64(data+position+size_t(r/2u)*16u+(r%2u)*8u);
                    write_register(reg,value);
                }
            } else { // IMAGE / IMAGE2: opaque image data enters local VRAM.
                const size_t image_bytes=size_t(loops)*16u;
                if (image_bytes>vram_.size()) {
                    error="GIF image payload too large"; return false;
                }
                for (size_t i=0;i<image_bytes;i++) vram_[i]=data[position+i];
            }
            position+=payload_bytes;
        }
        if (eop) break;
    }
    gif_qwords_+=bytes/16u;
    return true;
}
}
