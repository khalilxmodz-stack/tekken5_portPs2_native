#include "ps2_system.h"
namespace ps2 {
bool Ps2System::load_elf(const std::vector<uint8_t>&image,ImageInfo&info,std::string&e){if(!load_elf_irx(image,memory,info,e))return false;ee_cpu.pc=info.entry;ee_cpu.halted=false;return true;}
bool Ps2System::step_ee(std::string&e){
 uint32_t instruction=0;if(!memory.read32(ee_cpu.pc,instruction)){e=memory.last_error();return false;}
 // EE data operations in this first system bridge address the EE RAM window.
 return ee::step(ee_cpu,instruction,memory.ee_ram_data(),memory.ee_ram_size(),e);
}
bool Ps2System::step_iop(std::string&e){
 if(iop_cpu.halted){e="IOP is halted";return false;}uint32_t w=0;if(!memory.read32(0x1c000000u+iop_cpu.pc,w)){e=memory.last_error();return false;}
 uint32_t op=w>>26,rs=(w>>21)&31,rt=(w>>16)&31,rd=(w>>11)&31,fn=w&63;int32_t imm=int16_t(w);uint32_t next=iop_cpu.pc+4;
 switch(op){
 case 0: if(w==0)break;switch(fn){case 0x21:iop_cpu.gpr[rd]=iop_cpu.gpr[rs]+iop_cpu.gpr[rt];break;case 0x23:iop_cpu.gpr[rd]=iop_cpu.gpr[rs]-iop_cpu.gpr[rt];break;case 0x24:iop_cpu.gpr[rd]=iop_cpu.gpr[rs]&iop_cpu.gpr[rt];break;case 0x25:iop_cpu.gpr[rd]=iop_cpu.gpr[rs]|iop_cpu.gpr[rt];break;case 0x08:next=iop_cpu.gpr[rs];break;default:e="unsupported IOP R3000 instruction";return false;}break;
 case 0x09:iop_cpu.gpr[rt]=iop_cpu.gpr[rs]+imm;break;
 case 0x0c:iop_cpu.gpr[rt]=iop_cpu.gpr[rs]&(w&0xffff);break;
 case 0x0d:iop_cpu.gpr[rt]=iop_cpu.gpr[rs]|(w&0xffff);break;
 case 0x0f:iop_cpu.gpr[rt]=(w&0xffff)<<16;break;
 case 0x23:{uint32_t v;if(!memory.read32(0x1c000000u+iop_cpu.gpr[rs]+imm,v)){e=memory.last_error();return false;}iop_cpu.gpr[rt]=v;break;}
 case 0x2b:if(!memory.write32(0x1c000000u+iop_cpu.gpr[rs]+imm,iop_cpu.gpr[rt])){e=memory.last_error();return false;}break;
 case 0x04:if(iop_cpu.gpr[rs]==iop_cpu.gpr[rt])next+=imm*4;break;
 case 0x05:if(iop_cpu.gpr[rs]!=iop_cpu.gpr[rt])next+=imm*4;break;
 case 0x02:next=((iop_cpu.pc+4)&0xf0000000u)|((w&0x03ffffffu)<<2);break;
 case 0x03:iop_cpu.gpr[31]=iop_cpu.pc+8;next=((iop_cpu.pc+4)&0xf0000000u)|((w&0x03ffffffu)<<2);break;
 default:e="unsupported IOP R3000 opcode";return false;
 }
 iop_cpu.gpr[0]=0;iop_cpu.pc=next;iop_cpu.instructions++;return true;
}
}
