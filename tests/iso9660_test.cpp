#include "iso9660.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
static void w32(std::vector<uint8_t>&v,size_t p,uint32_t x){for(int i=0;i<4;i++)v[p+i]=uint8_t(x>>(8*i));}
static void rec(std::vector<uint8_t>&v,size_t p,uint32_t ext,uint32_t size,uint8_t flags,const uint8_t*name,uint8_t n){uint8_t len=uint8_t(33+n+(n%2==0));v[p]=len;w32(v,p+2,ext);w32(v,p+10,size);v[p+25]=flags;v[p+28]=1;v[p+32]=n;for(int i=0;i<n;i++)v[p+33+i]=name[i];}
int main(){std::vector<uint8_t>v(24*2048);size_t p=16*2048;v[p]=1;for(int i=0;i<5;i++)v[p+1+i]="CD001"[i];v[p+6]=1;w32(v,p+80,24);uint8_t zero=0;rec(v,p+156,20,2048,2,&zero,1);uint8_t dot=0,dotdot=1;rec(v,20*2048,20,2048,2,&dot,1);rec(v,20*2048+34,20,2048,2,&dotdot,1);const uint8_t nm[]={'T','E','S','T','.','T','X','T',';','1'};rec(v,20*2048+68,21,5,0,nm,10);for(int i=0;i<5;i++)v[21*2048+i]="hello"[i];ps2::Iso9660 fs(v);std::string e;assert(fs.mount(e));std::vector<uint8_t>out;assert(fs.read_file("/TEST.TXT",out,e));assert(std::string(out.begin(),out.end())=="hello");std::vector<uint8_t>b(128);ps2::Iso9660 bad(b);assert(!bad.mount(e));std::cout<<"ISO9660 tests passed\\n";}