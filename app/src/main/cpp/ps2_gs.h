#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace ps2 {
struct GsVertex {uint16_t x=0,y=0,u=0,v=0;uint32_t z=0;uint8_t r=0,g=0,b=0,a=0;};
class GraphicsSynthesizer {
public:
 static constexpr size_t kVramSize=4u*1024u*1024u;
 GraphicsSynthesizer();
 bool consume_gif(const uint8_t* data,size_t bytes,std::string& error);
 uint64_t register_value(uint8_t address)const{return regs_[address&0x7f];}
 const std::vector<GsVertex>& vertices()const{return vertices_;}
 const std::vector<uint8_t>& vram()const{return vram_;}
 uint64_t gif_qwords()const{return gif_qwords_;}
 uint64_t rasterized_pixels()const{return rasterized_pixels_;}
private:
 void write_register(uint8_t address,uint64_t value);
 void rasterize_last_triangle();
 std::array<uint64_t,128> regs_{};
 std::vector<uint8_t> vram_;
 std::vector<GsVertex> vertices_;
 uint8_t color_[4]{255,255,255,255};
 uint16_t current_u_=0,current_v_=0;
 uint64_t gif_qwords_=0;
 uint64_t rasterized_pixels_=0;
};
}
