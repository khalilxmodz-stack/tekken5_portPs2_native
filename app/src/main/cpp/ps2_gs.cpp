#include "ps2_gs.h"
#include <algorithm>
#include <cmath>

namespace ps2 {
namespace {
uint64_t get64(const uint8_t* p) {
    uint64_t value=0;
    for (int i=0;i<8;i++) value|=uint64_t(p[i])<<(8*i);
    return value;
}
}

GraphicsSynthesizer::GraphicsSynthesizer() : vram_(kVramSize) {}

void GraphicsSynthesizer::rasterize_last_triangle() {
    if ((regs_[0x00]&7u)!=3u || vertices_.size()<3) return;
    const GsVertex& a=vertices_[vertices_.size()-3];
    const GsVertex& b=vertices_[vertices_.size()-2];
    const GsVertex& c=vertices_[vertices_.size()-1];
    const uint64_t frame=regs_[0x4c];
    if (((frame>>24)&0x3fu)!=0u) return; // PSMCT32 only.
    const uint32_t width=uint32_t((frame>>16)&0x3fu)*64u;
    if (!width) return;
    const uint64_t base=uint64_t(frame&0x1ffu)*8192u;
    const uint64_t zbuf=regs_[0x4e];
    const bool textured=((regs_[0x00]>>4)&1u)!=0;
    const uint64_t tex0=regs_[0x06];
    const uint32_t tex_format=uint32_t((tex0>>20)&0x3fu);
    const uint32_t tex_width=1u<<uint32_t((tex0>>26)&15u);
    const uint32_t tex_height=1u<<uint32_t((tex0>>30)&15u);
    const uint32_t tex_buffer_width=std::max(tex_width,uint32_t((tex0>>14)&0x3fu)*64u);
    const uint64_t tex_base=uint64_t(tex0&0x3fffu)*256u;
    const uint32_t texture_function=uint32_t((tex0>>35)&3u);
    const bool texture_alpha=((tex0>>34)&1u)!=0;
    if(textured && (tex_format!=0u || tex_width>1024u || tex_height>1024u)) return;
    const bool z_enabled=((regs_[0x47]>>16)&1u)!=0;
    const uint32_t z_format=uint32_t((zbuf>>24)&0x3fu);
    const uint64_t zbase=uint64_t(zbuf&0x1ffu)*8192u;
    const bool z_mask=((zbuf>>32)&1u)!=0;
    const uint32_t z_test=uint32_t((regs_[0x47]>>17)&3u);
    const uint64_t offset=regs_[0x18];
    const int32_t ofx=int32_t(offset&0xffffu)/16;
    const int32_t ofy=int32_t((offset>>32)&0xffffu)/16;
    const uint64_t scissor=regs_[0x40];
    const int32_t sx0=int32_t(scissor&0x7ffu),sx1=int32_t((scissor>>16)&0x7ffu);
    const int32_t sy0=int32_t((scissor>>32)&0x7ffu),sy1=int32_t((scissor>>48)&0x7ffu);
    const int32_t ax=int32_t(a.x)/16-ofx, ay=int32_t(a.y)/16-ofy;
    const int32_t bx=int32_t(b.x)/16-ofx, by=int32_t(b.y)/16-ofy;
    const int32_t cx=int32_t(c.x)/16-ofx, cy=int32_t(c.y)/16-ofy;
    const int64_t area=int64_t(bx-ax)*(cy-ay)-int64_t(by-ay)*(cx-ax);
    if (!area) return;
    const int32_t minx=std::max({0,sx0,std::min({ax,bx,cx})});
    const int32_t maxx=std::min({int32_t(width)-1,sx1,std::max({ax,bx,cx})});
    const int32_t miny=std::max({0,sy0,std::min({ay,by,cy})});
    const int32_t maxy=std::min({2047,sy1,std::max({ay,by,cy})});
    if (minx>maxx || miny>maxy) return;
    for(int32_t y=miny;y<=maxy;y++) for(int32_t x=minx;x<=maxx;x++) {
        const double px=double(x)+0.5,py=double(y)+0.5;
        const double e0=double(bx-ax)*(py-ay)-double(by-ay)*(px-ax);
        const double e1=double(cx-bx)*(py-by)-double(cy-by)*(px-bx);
        const double e2=double(ax-cx)*(py-cy)-double(ay-cy)*(px-cx);
        if ((area>0 && e0>=0 && e1>=0 && e2>=0) ||
            (area<0 && e0<=0 && e1<=0 && e2<=0)) {
            const uint64_t pixel_index=uint64_t(y)*width+uint32_t(x);
            const uint64_t at=base+pixel_index*4u;
            if(at+4u>vram_.size()) continue;
            const double wa=e1/area,wb=e2/area,wc=e0/area;
            const uint32_t depth=uint32_t(std::max(0.0,std::min(4294967295.0,
                double(a.z)*wa+double(b.z)*wb+double(c.z)*wc)));
            if(z_enabled && z_format==0x30u) {
                const uint64_t zat=zbase+pixel_index*4u;
                if(zat+4u>vram_.size()) continue;
                const uint32_t old_depth=uint32_t(vram_[size_t(zat)])|
                    (uint32_t(vram_[size_t(zat+1u)])<<8)|
                    (uint32_t(vram_[size_t(zat+2u)])<<16)|
                    (uint32_t(vram_[size_t(zat+3u)])<<24);
                const bool pass=z_test==1u || (z_test==2u && depth>=old_depth) ||
                    (z_test==3u && depth>old_depth);
                if(!pass) continue;
                if(!z_mask) for(unsigned n=0;n<4;n++)
                    vram_[size_t(zat)+n]=uint8_t(depth>>(8*n));
            }
            uint32_t rgba=uint32_t(a.r)|(uint32_t(a.g)<<8)|(uint32_t(a.b)<<16)|(uint32_t(a.a)<<24);
            if(textured) {
                const uint32_t u=uint32_t(std::max(0.0,(double(a.u)*wa+double(b.u)*wb+double(c.u)*wc)/16.0))%tex_width;
                const uint32_t v=uint32_t(std::max(0.0,(double(a.v)*wa+double(b.v)*wb+double(c.v)*wc)/16.0))%tex_height;
                const uint64_t tex_at=tex_base+(uint64_t(v)*tex_buffer_width+u)*4u;
                if(tex_at+4u>vram_.size()) continue;
                const uint32_t texel=uint32_t(vram_[size_t(tex_at)])|
                    (uint32_t(vram_[size_t(tex_at+1u)])<<8)|
                    (uint32_t(vram_[size_t(tex_at+2u)])<<16)|
                    (uint32_t(vram_[size_t(tex_at+3u)])<<24);
                if(texture_function==1u) {
                    rgba=(texel&0x00ffffffu)|
                        (uint32_t(texture_alpha?uint8_t(texel>>24):a.a)<<24);
                } else {
                    uint32_t out=0;
                    for(unsigned channel=0;channel<3;channel++) {
                        const uint32_t tv=(texel>>(channel*8u))&0xffu;
                        const uint32_t vc=(rgba>>(channel*8u))&0xffu;
                        out|=std::min(255u,(tv*vc)/128u)<<(channel*8u);
                    }
                    const uint32_t ta=texture_alpha?uint32_t(uint8_t(texel>>24)):uint32_t(a.a);
                    const uint32_t va=(rgba>>24)&0xffu;
                    out|=std::min(255u,(ta*va)/128u)<<24;
                    rgba=out;
                }
            }
            for(unsigned n=0;n<4;n++)vram_[size_t(at)+n]=uint8_t(rgba>>(8*n));
            ++rasterized_pixels_;
        }
    }
}
void GraphicsSynthesizer::write_register(uint8_t address,uint64_t value) {
    regs_[address&0x7f]=value;
    if (address==0x01) {
        color_[0]=uint8_t(value); color_[1]=uint8_t(value>>8);
        color_[2]=uint8_t(value>>16); color_[3]=uint8_t(value>>24);
    }
    if (address==0x03) {
        current_u_=uint16_t(value&0x3fffu);
        current_v_=uint16_t((value>>16)&0x3fffu);
    }
    if (address==0x05 || address==0x0d) {
        GsVertex vertex;
        vertex.x=uint16_t(value&0xffff);
        vertex.y=uint16_t((value>>16)&0xffff);
        vertex.z=uint32_t((value>>32)&0xffffff);
        vertex.u=current_u_; vertex.v=current_v_;
        vertex.r=color_[0]; vertex.g=color_[1];
        vertex.b=color_[2]; vertex.a=color_[3];
        vertices_.push_back(vertex);
        if (vertices_.size()%3u==0u) rasterize_last_triangle();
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

        if (format==2) {
            const size_t image_bytes=size_t(loops)*16u;
            if (image_bytes>bytes-position) { error="GIF image payload truncated"; return false; }
            if (image_bytes>vram_.size()) { error="GIF image payload too large"; return false; }
            const uint64_t blt=regs_[0x50],trxpos=regs_[0x51],trxreg=regs_[0x52];
            const uint32_t dbp=uint32_t((blt>>32)&0x3fffu);
            const uint32_t dbw=uint32_t((blt>>48)&0x3fu);
            const uint32_t dpsm=uint32_t((blt>>56)&0x3fu);
            const uint32_t dsax=uint32_t((trxpos>>32)&0x7ffu);
            const uint32_t dsay=uint32_t((trxpos>>48)&0x7ffu);
            const uint32_t rrw=uint32_t(trxreg&0xfffu);
            const uint32_t rrh=uint32_t((trxreg>>32)&0xfffu);
            const bool host_to_local=(regs_[0x53]&3u)==0u;
            const bool transfer_configured=dbw && rrw && rrh;
            if(host_to_local && transfer_configured) {
                if(dpsm!=0u){error="GS host-to-local IMAGE currently supports PSMCT32 only";return false;}
                const uint32_t stride=dbw*64u;
                const uint64_t base=uint64_t(dbp)*8192u;
                const size_t pixels=image_bytes/4u;
                const uint64_t region_pixels=uint64_t(rrw)*rrh;
                const size_t count=static_cast<size_t>(std::min<uint64_t>(pixels,region_pixels));
                for(size_t pixel=0;pixel<count;pixel++) {
                    const uint32_t x=dsax+uint32_t(pixel%rrw);
                    const uint32_t y=dsay+uint32_t(pixel/rrw);
                    if(x>=stride) { error="GS transfer destination exceeds DBW"; return false; }
                    const uint64_t dst=base+(uint64_t(y)*stride+x)*4u;
                    if(dst+4u>vram_.size()) { error="GS transfer destination exceeds local memory"; return false; }
                    for(unsigned byte=0;byte<4;byte++)
                        vram_[size_t(dst)+byte]=data[position+pixel*4u+byte];
                }
            } else {
                // Compatibility fallback for legacy raw IMAGE fixtures without transfer registers.
                for (size_t i=0;i<image_bytes;i++) vram_[i]=data[position+i];
            }
            position+=image_bytes;
        } else {
            for (uint32_t loop=0;loop<loops;loop++) {
                const size_t qwords=format==0 ? register_count : (register_count+1u)/2u;
                const size_t payload_bytes=qwords*16u;
                if (payload_bytes>bytes-position) {
                    error="GIF payload truncated"; return false;
                }
                if (format==0) { // PACKED: one 128-bit value per register.
                    for (uint8_t r=0;r<register_count;r++) {
                        const uint8_t reg=uint8_t((tag_hi>>(4u*(r&15u)))&15u);
                        const uint8_t* q=data+position+size_t(r)*16u;
                        const uint64_t value=get64(q);
                        const uint8_t address=reg==0x0e ? uint8_t(get64(q+8)&0x7fu) : reg;
                        write_register(address,value);
                    }
                } else { // REGLIST: two 64-bit values per qword.
                    for (uint8_t r=0;r<register_count;r++) {
                        const uint8_t reg=uint8_t((tag_hi>>(4u*(r&15u)))&15u);
                        const uint64_t value=get64(data+position+size_t(r/2u)*16u+(r%2u)*8u);
                        write_register(reg,value);
                    }
                }
                position+=payload_bytes;
            }
        }
        if (eop) break;
    }
    gif_qwords_+=bytes/16u;
    return true;
}
}
