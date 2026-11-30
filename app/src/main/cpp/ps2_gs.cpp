#include "ps2_gs.h"
namespace ps2 { namespace {
uint64_t get64(const uint8_t*p){uint64_t v=0;for(int i=0;i<8;i++)v|=uint64_t(p[i])<<(8*i);return v;}
}
GraphicsSynthesizer::GraphicsSynthesizer():vram_(kVramSize){}
void GraphicsSynthesizer::write_register(uint8_t a,uint64_t v){
 regs_[a&0x7f]=v;
 if(a==0x01){color_[0]=uint8_t(v);color_[1]=uint8_t(v>>8);color_[2]=uint8_t(v>>16);color_[3]=uint8_t(v>>24);}
 if(a==0x05||a==0x0d){GsVertex x;x.x=uint16_t(v&0xffff);x.y=uint16_t((v>>16)&0xffff);x.z=uint32_t((v>>32)&0xffffff);x.r=color_[0];x.g=color_[1];x.b=color_[2];x.a=color_[3];vertices_.push_back(x);}
}
bool GraphicsSynthesizer::consume_gif(const uint8_t*p,size_t n,std::string&e){
 if(!p&&n){e="null GIF input";return false;}if(n%16){e="GIF stream is not qword aligned";return false;}
 size_t pos=0;while(pos<n){if(n-pos<16){e="truncated GIF tag";return false;}uint64_t lo=get64(p+pos),hi=get64(p+pos+8);pos+=16;uint16_t loops=uint16_t(lo&0x7fff);bool eop=(lo>>15)&1;uint8_t flg=uint8_t((lo>>58)&3);uint8_t nreg=uint8_t((lo>>60)&15);if(!nreg)nreg=16;if(flg==3){e="reserved GIF format";return false;}
 uint64_t regs=hi;for(uint32_t i=0;i<loops;i++){uint32_t qwords=flg==0?nreg:flg==1?(nreg+1)/2:1;if(pos+size_t(qwords)*16>n){e="GIF payload truncated";return false;}
 if(flg==0){for(uint8_t r=0;r<nreg;r++){uint8_t reg=uint8_t((regs>>(4*(r&15)))&15);const uint8_t*q=p+pos+size_t(r)*16;uint64_t value=get64(q);uint8_t addr=reg==0xe?uint8_t(value&0x7f):reg;write_register(addr,value);}}
 else if(flg==1){for(uint8_t r=0;r<nreg;r++){uint8_t reg=uint8_t((regs>>(4*(r&15)))&15);uint64_t value=get64(p+pos+size_t(r/2)*16+(r%2)*8);write_register(reg,value);}}
 else {size_t bytes=size_t(loops)*16;if(bytes>vram_.size()){e="GIF image payload too large";return false;}for(size_t j=0;j<bytes;j++)vram_[j]=p[pos+j];}
 pos+=size_t(qwords)*16;
 }
 if(eop)break;
 }
 gif_qwords_+=n/16;return true;
}
}
