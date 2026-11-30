#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace ps2 { class Iso9660 { public: static constexpr uint32_t kSectorSize=2048; explicit Iso9660(const std::vector<uint8_t>& image):image_(image){} bool mount(std::string& error); bool read_file(const std::string& path,std::vector<uint8_t>& out,std::string& error) const; bool mounted()const{return mounted_;} uint32_t volume_sectors()const{return volume_sectors_;} private: struct Entry{uint32_t extent=0,size=0;bool directory=false;}; bool find(const std::string&,Entry&,std::string&)const; bool read_extent(uint32_t,uint32_t,std::vector<uint8_t>&,std::string&)const; const std::vector<uint8_t>&image_;bool mounted_=false;uint32_t volume_sectors_=0;Entry root_{};}; }
