#include "r5900_decode.h"
#include <sstream>
// Initial mnemonic identification only; not a complete EE/MIPS decoder.
std::string decode_r5900_subset(uint32_t w) {
 const uint32_t op=w>>26, fn=w&0x3f;
 if(op==0){switch(fn){case 0x00:return "SLL";case 0x02:return "SRL";case 0x08:return "JR";case 0x21:return "ADDU";case 0x24:return "AND";case 0x25:return "OR";case 0x2a:return "SLT";default:break;}}
 switch(op){case 0x02:return "J";case 0x03:return "JAL";case 0x04:return "BEQ";case 0x05:return "BNE";case 0x09:return "ADDIU";case 0x0c:return "ANDI";case 0x0d:return "ORI";case 0x0f:return "LUI";case 0x23:return "LW";case 0x2b:return "SW";default:break;}
 std::ostringstream s;s<<"UNKNOWN(0x"<<std::hex<<w<<")";return s.str();
}