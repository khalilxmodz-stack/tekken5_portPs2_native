#include "ps2_system.h"
#include <cstdint>
#include <cctype>
#include <string>
#include <limits>
#include <vector>
namespace ps2 {
bool Ps2System::load_elf(const std::vector<uint8_t>&image,ImageInfo&info,std::string&e){
 if(!load_elf_irx(image,memory,info,e))return false;
 ee_cpu.pc=info.entry;ee_cpu.halted=false;return true;
}
bool Ps2System::boot_iso(const std::vector<uint8_t>& image,ImageInfo& info,std::string& e){
 Iso9660 disc(image);
 if(!disc.mount(e))return false;
 std::vector<uint8_t> cnf;
 if(!disc.read_file("SYSTEM.CNF",cnf,e))return false;
 std::string text(cnf.begin(),cnf.end()),boot_path;
 size_t pos=0;
 while(pos<text.size()){
  size_t end=text.find_first_of("\\r\\n",pos);if(end==std::string::npos)end=text.size();
  std::string line=text.substr(pos,end-pos);pos=end+1;
  size_t eq=line.find('=');if(eq==std::string::npos)continue;
  std::string key=line.substr(0,eq);for(char&ch:key)ch=char(std::toupper(static_cast<unsigned char>(ch)));
  if(key.find("BOOT2")==std::string::npos)continue;
  boot_path=line.substr(eq+1);while(!boot_path.empty()&&(boot_path.front()==' '||boot_path.front()=='\\t'))boot_path.erase(boot_path.begin());
  while(!boot_path.empty()&&(boot_path.back()==' '||boot_path.back()=='\\t'||boot_path.back()=='\\r'))boot_path.pop_back();
  if(!boot_path.empty()&&(boot_path.front()=='"'||boot_path.front()=='\\''))boot_path.erase(boot_path.begin());
  if(!boot_path.empty()&&(boot_path.back()=='"'||boot_path.back()=='\\''))boot_path.pop_back();
  break;
 }
 if(boot_path.empty()){e="SYSTEM.CNF has no BOOT2 entry";return false;}
 size_t colon=boot_path.find(':');if(colon!=std::string::npos)boot_path.erase(0,colon+1);
 while(!boot_path.empty()&&(boot_path.front()=='\\'||boot_path.front()=='/'))boot_path.erase(boot_path.begin());
 std::vector<uint8_t> executable;
 if(!disc.read_file(boot_path,executable,e))return false;
 if(!load_elf(executable,info,e))return false;
 iop_cpu=IopState{};return true;
}
bool Ps2System::load_irx(const std::vector<uint8_t>&image,ImageInfo&info,std::string&e,const ImportResolver&resolver){
 if(!load_elf_irx(image,memory,info,e,resolver))return false;
 if(!info.is_irx){e="requested IRX load for an executable ELF image";return false;}
 if(info.entry<0x1c000000u||uint64_t(info.entry)>=0x1c000000ULL+MemoryBus::kIopRamSize){e="IRX module has no valid module_start/_start entry";return false;}
 iop_cpu=IopState{};iop_cpu.pc=info.entry-0x1c000000u;return true;
}
bool Ps2System::step_ee(std::string&e){
 uint32_t instruction=0;
 if(!memory.read32(ee_cpu.pc,instruction)){e=memory.last_error();return false;}
 return ee::step(ee_cpu,instruction,memory.ee_ram_data(),memory.ee_ram_size(),e);
}
bool Ps2System::step_iop(std::string&e){
 if(iop_cpu.halted){e="IOP is halted";return false;}
 uint32_t w=0;
 if(!memory.read32(0x1c000000u+(iop_cpu.pc&0x1fffffffu),w)){e=memory.last_error();return false;}
 const uint32_t op=w>>26,rs=(w>>21)&31,rt=(w>>16)&31,rd=(w>>11)&31,sa=(w>>6)&31,fn=w&63;
 const int32_t simm=static_cast<int16_t>(w);
 const uint32_t uimm=w&0xffffu,old_pc=iop_cpu.pc;
 const bool completing_delay=iop_cpu.delay_pending;
 const uint32_t delayed_target=iop_cpu.delayed_target;
 uint32_t next=old_pc+4,branch_target=0;
 bool schedule=false;
 const uint32_t a=iop_cpu.gpr[rs],b=iop_cpu.gpr[rt];
 auto raise_exception=[&](uint32_t code){
  uint32_t epc=old_pc;if(completing_delay)epc=old_pc-4;
  iop_cpu.cop0[14]=epc;
  iop_cpu.cop0[13]=(iop_cpu.cop0[13]&0x7fffff00u)|(completing_delay?0x80000000u:0u)|((code&31u)<<2);
  iop_cpu.cop0[12]=(iop_cpu.cop0[12]&~0x3fu)|((iop_cpu.cop0[12]<<2)&0x3cu);
  iop_cpu.delay_pending=false;iop_cpu.pc=0x80000080u;++iop_cpu.exception_count;++iop_cpu.instructions;
 };
 auto load=[&](uint32_t address,size_t width,uint32_t& value)->bool{
  uint8_t bytes[4]{};
  if(!memory.copy_from(0x1c000000u+(address&0x1fffffffu),bytes,width)){e=memory.last_error();return false;}
  value=0;for(size_t n=0;n<width;n++)value|=uint32_t(bytes[n])<<(8*n);return true;
 };
 auto store=[&](uint32_t address,size_t width,uint32_t value)->bool{
  uint8_t bytes[4]{};for(size_t n=0;n<width;n++)bytes[n]=uint8_t(value>>(8*n));
  if(!memory.copy_to(0x1c000000u+(address&0x1fffffffu),bytes,width)){e=memory.last_error();return false;}return true;
 };
 switch(op){
 case 0:
  switch(fn){
   case 0x00:iop_cpu.gpr[rd]=b<<sa;break;
   case 0x02:iop_cpu.gpr[rd]=b>>sa;break;
   case 0x03:iop_cpu.gpr[rd]=uint32_t(int32_t(b)>>sa);break;
   case 0x04:iop_cpu.gpr[rd]=b<<(a&31);break;
   case 0x06:iop_cpu.gpr[rd]=b>>(a&31);break;
   case 0x07:iop_cpu.gpr[rd]=uint32_t(int32_t(b)>>(a&31));break;
   case 0x08:schedule=true;branch_target=a;break;
   case 0x09:iop_cpu.gpr[rd]=old_pc+8;schedule=true;branch_target=a;break;
   case 0x0c:raise_exception(8);return true;
   case 0x0d:raise_exception(9);return true;
   case 0x10:iop_cpu.gpr[rd]=iop_cpu.hi;break;
   case 0x11:iop_cpu.hi=a;break;
   case 0x12:iop_cpu.gpr[rd]=iop_cpu.lo;break;
   case 0x13:iop_cpu.lo=a;break;
   case 0x18:{uint64_t product=uint64_t(int64_t(int32_t(a))*int64_t(int32_t(b)));iop_cpu.lo=uint32_t(product);iop_cpu.hi=uint32_t(product>>32);break;}
   case 0x19:{uint64_t product=uint64_t(a)*uint64_t(b);iop_cpu.lo=uint32_t(product);iop_cpu.hi=uint32_t(product>>32);break;}
   case 0x1a:{int32_t x=int32_t(a),y=int32_t(b);if(y==0){iop_cpu.lo=x>=0?0xffffffffu:1u;iop_cpu.hi=uint32_t(x);}else if(x==std::numeric_limits<int32_t>::min()&&y==-1){iop_cpu.lo=uint32_t(x);iop_cpu.hi=0;}else{iop_cpu.lo=uint32_t(x/y);iop_cpu.hi=uint32_t(x%y);}break;}
   case 0x1b:if(b==0){iop_cpu.lo=0xffffffffu;iop_cpu.hi=a;}else{iop_cpu.lo=a/b;iop_cpu.hi=a%b;}break;
   case 0x20:{const int64_t sum=int64_t(int32_t(a))+int64_t(int32_t(b));if(sum>INT32_MAX||sum<INT32_MIN){raise_exception(12);return true;}iop_cpu.gpr[rd]=uint32_t(int32_t(sum));break;}
   case 0x22:{const int64_t difference=int64_t(int32_t(a))-int64_t(int32_t(b));if(difference>INT32_MAX||difference<INT32_MIN){raise_exception(12);return true;}iop_cpu.gpr[rd]=uint32_t(int32_t(difference));break;}
   case 0x21:iop_cpu.gpr[rd]=a+b;break;
   case 0x23:iop_cpu.gpr[rd]=a-b;break;
   case 0x24:iop_cpu.gpr[rd]=a&b;break;
   case 0x25:iop_cpu.gpr[rd]=a|b;break;
   case 0x26:iop_cpu.gpr[rd]=a^b;break;
   case 0x27:iop_cpu.gpr[rd]=~(a|b);break;
   case 0x2a:iop_cpu.gpr[rd]=int32_t(a)<int32_t(b);break;
   case 0x2b:iop_cpu.gpr[rd]=a<b;break;
   default:raise_exception(10);return true;
  }break;
 case 0x01:{
  const bool negative=int32_t(a)<0;
  const bool link=rt==0x10||rt==0x11;
  const bool valid=rt==0x00||rt==0x01||rt==0x10||rt==0x11;
  const bool take=(rt==0x00||rt==0x10)?negative:!negative;
  if(!valid){raise_exception(10);return true;}
  if(take){if(link)iop_cpu.gpr[31]=old_pc+8;schedule=true;branch_target=old_pc+4+uint32_t(simm*4);}
  break;
 }
 case 0x02:case 0x03:
  if(op==0x03)iop_cpu.gpr[31]=old_pc+8;
  schedule=true;branch_target=((old_pc+4)&0xf0000000u)|((w&0x03ffffffu)<<2);break;
 case 0x04:case 0x05:case 0x06:case 0x07:{
  bool take=op==0x04?a==b:op==0x05?a!=b:op==0x06?int32_t(a)<=0:int32_t(a)>0;
  if(take){schedule=true;branch_target=old_pc+4+uint32_t(simm*4);}break;
 }
 case 0x08:{const int64_t sum=int64_t(int32_t(a))+int64_t(simm);if(sum>INT32_MAX||sum<INT32_MIN){raise_exception(12);return true;}iop_cpu.gpr[rt]=uint32_t(int32_t(sum));break;}
 case 0x09:iop_cpu.gpr[rt]=a+uint32_t(simm);break;
 case 0x0a:iop_cpu.gpr[rt]=int32_t(a)<simm;break;
 case 0x0b:iop_cpu.gpr[rt]=a<uint32_t(simm);break;
 case 0x0c:iop_cpu.gpr[rt]=a&uimm;break;
 case 0x0d:iop_cpu.gpr[rt]=a|uimm;break;
 case 0x0e:iop_cpu.gpr[rt]=a^uimm;break;
 case 0x0f:iop_cpu.gpr[rt]=uimm<<16;break;
 case 0x10:
  if(rs==0)iop_cpu.gpr[rt]=iop_cpu.cop0[rd];
  else if(rs==4)iop_cpu.cop0[rd]=a;
  else if(rs==16&&fn==0x10)iop_cpu.cop0[12]=(iop_cpu.cop0[12]&~0x0fu)|((iop_cpu.cop0[12]>>2)&0x0fu);
  else {raise_exception(10);return true;}
  break;
 case 0x20:case 0x24:case 0x21:case 0x25:case 0x23:{
  const size_t width=(op==0x20||op==0x24)?1:(op==0x21||op==0x25)?2:4;
  if((width==2&&(a+uint32_t(simm))&1)||(width==4&&(a+uint32_t(simm))&3)){e="unaligned IOP load";return false;}
  uint32_t value=0;if(!load(a+uint32_t(simm),width,value))return false;
  if(op==0x20)value=uint32_t(int32_t(int8_t(value)));
  if(op==0x21)value=uint32_t(int32_t(int16_t(value)));
  iop_cpu.gpr[rt]=value;break;
 }
 case 0x22:case 0x26:{
  const uint32_t address=a+uint32_t(simm),offset=address&3u;
  uint32_t word=0;if(!load(address&~3u,4,word))return false;
  const uint32_t old=iop_cpu.gpr[rt];
  if(op==0x22){
   const uint32_t shift=(3u-offset)*8u;
   const uint32_t preserve=shift?((1u<<shift)-1u):0u;
   iop_cpu.gpr[rt]=(old&preserve)|(word<<shift);
  }else{
   const uint32_t shift=offset*8u;
   const uint32_t preserve=shift?(0xffffffffu<<(32u-shift)):0u;
   iop_cpu.gpr[rt]=(old&preserve)|(word>>shift);
  }
  break;
 }
 case 0x2a:case 0x2e:{
  const uint32_t address=a+uint32_t(simm),offset=address&3u;
  uint32_t word=0;if(!load(address&~3u,4,word))return false;
  uint32_t mask=0,merged=0;
  if(op==0x2a){
   const uint32_t shift=(3u-offset)*8u;
   mask=offset==3u?0xffffffffu:((1u<<((offset+1u)*8u))-1u);
   merged=(word&~mask)|((b>>shift)&mask);
  }else{
   mask=offset==0u?0xffffffffu:(0xffffffffu<<(offset*8u));
   merged=(word&~mask)|((b<<(offset*8u))&mask);
  }
  if(!store(address&~3u,4,merged))return false;
  break;
 }
 case 0x28:case 0x29:case 0x2b:{
  const size_t width=op==0x28?1:op==0x29?2:4;
  const uint32_t address=a+uint32_t(simm);
  if((width==2&&(address&1))||(width==4&&(address&3))){e="unaligned IOP store";return false;}
  if(!store(address,width,b)) return false;
  break;
 }
 default:raise_exception(10);return true;
 }
 iop_cpu.gpr[0]=0;
 iop_cpu.delay_pending=false;
 if(completing_delay){
  if(schedule){e="control transfer in IOP branch delay slot is unsupported";return false;}
  iop_cpu.pc=delayed_target;
 }else if(schedule){
  iop_cpu.delay_pending=true;iop_cpu.delayed_target=branch_target;iop_cpu.pc=next;
 }else iop_cpu.pc=next;
 ++iop_cpu.instructions;
 return true;
}

bool Ps2System::write_dma_register(size_t id,DmaRegister reg,uint32_t value,std::string& error) {
 if(!dma.write_register(id,reg,value,error))return false;
 if(reg!=DmaRegister::CHCR || (value&0x100u)==0)return true;
 auto& channel=dma.channel(id);
 if(channel.busy){error="DMA channel already busy";return false;}
 channel.busy=true;channel.complete=false;channel.irq=false;
 const bool irq=(value&0x80000000u)!=0;
 const uint32_t mode=(value>>2)&3u;
 bool ok=false;
 if(mode!=0){
  if(mode!=1){error="unsupported DMA transfer mode";}
  else if(id==2){
   if((value&1u)==0){error="GIF chain DMA requires EE-to-GS direction";}
   else {
    channel.busy=false;
    ok=dma.start_chain(id,channel.tadr,0,memory,error,
      [this](const std::vector<uint8_t>& payload,std::string& sink_error){
       if(payload.size()>GraphicsSynthesizer::kVramSize*4u){sink_error="GIF DMA chain exceeds GS stream limit";return false;}
       return gs.consume_gif(payload.data(),payload.size(),sink_error);
      });
   }
  }else if(id==5 || id==6){
   const bool expected_dir=id==5;
   if(((value&1u)!=0)!=expected_dir){error="SIF chain DMA direction does not match SIF0/SIF1 endpoint";dma.finish_device_transfer(id,false,irq);return false;}
   channel.busy=false;
   uint64_t sif_transferred_qwc=0;
   ok=dma.start_chain(id,channel.tadr,0,memory,error,
    [this,id,&sif_transferred_qwc](const std::vector<uint8_t>& payload,std::string& sink_error){
     return sif.process_chain_payload(payload,memory,id==5,sif_transferred_qwc,sink_error);
    });
   if(ok)channel.transferred_qwc+=sif_transferred_qwc;
  }else{
   error="DMA chain device endpoint is not implemented for this channel";
  }
 }else if(id==2){
  if((value&1u)==0){error="GIF DMA requires EE-to-GS direction";} 
  else if(channel.qwc>GraphicsSynthesizer::kVramSize/16u){error="GIF DMA QWC exceeds GS transfer limit";}
  else {
   const size_t bytes=size_t(channel.qwc)*16u;
   std::vector<uint8_t> stream(bytes);
   if(bytes&&!memory.copy_from(channel.madr,stream.data(),bytes))error=memory.last_error();
   else ok=gs.consume_gif(stream.data(),stream.size(),error);
   if(ok){channel.transferred_qwc+=channel.qwc;channel.madr+=static_cast<uint32_t>(bytes);}
  }
 }else if(id==5 || id==6){
  SifPacket packet;
  if(sif.process_one(memory,packet,error)){
   channel.transferred_qwc+=(packet.size+15u)/16u;
   channel.madr=packet.source+packet.size;
   ok=true;
  }
 }else{
  error="device DMA execution is currently implemented for GIF channel 2 and SIF channels 5/6";
 }
 dma.finish_device_transfer(id,ok,irq);
 return ok;
}
bool Ps2System::process_sif_packet(std::string& error) {
 SifPacket packet;
 return sif.process_one(memory,packet,error);
}
bool Ps2System::submit_gif_from_memory(uint32_t address,size_t bytes,std::string& error) {
 if(bytes>GraphicsSynthesizer::kVramSize*4u){error="GIF submission exceeds system transfer limit";return false;}
 std::vector<uint8_t> stream(bytes);
 if(bytes&&!memory.copy_from(address,stream.data(),bytes)){error=memory.last_error();return false;}
 return gs.consume_gif(stream.data(),stream.size(),error);
}
}