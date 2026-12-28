// lockstep <roms> <cmos> <frames>: runs every translated instruction next to the interpreter from the same registers and reports differences.
// Replaces recomp_runtime.cpp. Memory is written twice, so read-modify-write instructions can give false alarms; cycles and jumps can not.
#include "recomp_ops.hpp"
#include "play.hpp"
#include <map>
extern const RecompEntry recomp_entries[]; extern const unsigned recomp_entry_count; extern const bool recomp_available=true;
struct D{int n=0;uint32_t pc=0;uint16_t op=0;std::string what;}; static std::map<int,D> diff; static uint64_t steps=0;
#include "optable.inc"
void recomp_run(Tms34010& c){
	static std::map<uint32_t,RecompFn> tab=[]{std::map<uint32_t,RecompFn> t;for(unsigned i=0;i<recomp_entry_count;i++)t[recomp_entries[i].pc]=recomp_entries[i].fn;return t;}();
	RC& r=static_cast<RC&>(c); r.m_executing=1; r.check_interrupt();
	do{ auto i=r.m_pc>=0x20800000u&&r.m_pc<0x20fdf000u?tab.find(r.m_pc):tab.end(); const uint32_t pc=r.m_pc; const uint16_t op=r.fetch(pc);
		if(i!=tab.end()&&(op>>4)!=0x1c&&(op>>4)!=0x1a&&(op>>4)!=0x1b&&op!=0x0d60&&op!=0x0940&&(op>>4)!=0xf){ const int keep=r.m_icount; Tms34010::Reg g[31],h[31]; memcpy(g,r.m_regs,sizeof g); const uint32_t st=r.m_st; r.m_icount=1; i->second(r); const int cyc=1-r.m_icount; const uint32_t npc=r.m_pc,nst=r.m_st; memcpy(h,r.m_regs,sizeof h);
			memcpy(r.m_regs,g,sizeof g); r.m_st=st; r.m_pc=pc; r.m_icount=1; r.m_ppc=pc; const uint16_t q=r.ROPCODE(); r.execute_op(q); const int c2=1-r.m_icount; ++steps;
			std::string w; if(c2!=cyc)w+=" cycles "+std::to_string(cyc)+" instead of "+std::to_string(c2); if(npc!=r.m_pc)w+=" pc"; if(nst!=r.m_st)w+=" st"; if(memcmp(h,r.m_regs,sizeof h))w+=" regs"; if(!w.empty()){auto&d=diff[op>>4];d.n++;d.pc=pc;d.op=op;d.what=w;} r.m_icount=keep-c2; }
		else { r.m_ppc=r.m_pc; uint16_t q=r.Tms34010::ROPCODE(); r.execute_op(q); }
	}while(r.m_icount>0); r.m_executing=0; }
int main(int c,char**v){ Player p(v[1],v[2]); p.start(); for(int i=0;i<atoi(v[3]);i++)p.step(); printf("%llu steps\n",(unsigned long long)steps); for(auto&[k,d]:diff)printf("%-14s %04x x%d last at %08x:%s\n",kOps[kOpIndex[k]].name,d.op,d.n,d.pc,d.what.c_str()); }