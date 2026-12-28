// diverge <roms> <cmos> <frames>: runs a recompiled and an interpreted machine side by side, time slice by time slice, and stops at the first difference.
#include <functional>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#define private public
#include "play.hpp"
#undef private
struct S{uint32_t pc,op,st;int ic;}; static std::vector<S> path[2]; static uint32_t lastpc[2];
int main(int c,char**v){ Player a(v[1],v[2]),b(v[1],v[2]); auto&A=*a.m;auto&B=*b.m; B.recompiled=false; const int N=atoi(v[3]); uint64_t sl=0;
	for(int f=0;f<N;f++){ A.frame_done=B.frame_done=false; a.idle();b.idle(); auto on=[&](uint16_t Inputs::*r,int bit){A.in.*r&=uint16_t(~bit);B.in.*r&=uint16_t(~bit);};
		if(f>=500&&f<506)on(&Inputs::in2,4); for(int k=0;k<3;k++)if(f>=906+k*46&&f<912+k*46)on(&Inputs::in2,1); if(f>=1044&&f<1050)on(&Inputs::in2,4);
		if(f>1080){ const int w=f%90; for(auto*q:{&a,&b})q->aim(0,(w<45?w:90-w)/45.f*.94f+.03f,.35f+.13f*float(f/90%3)); if(f%6<3)on(&Inputs::in0,0x10); if(f%50<3)on(&Inputs::in0,0x20); }
		while(!A.frame_done||!B.frame_done){ const uint32_t pc0=A.cpu.m_pc,q0=B.cpu.m_pc; const uint64_t t0=A.now; Tms34010::Reg r0[31]; memcpy(r0,A.cpu.m_regs,sizeof r0); A.run_slice(); B.run_slice(); ++sl;
			if(A.cpu.m_pc!=B.cpu.m_pc||A.now!=B.now||A.cpu.m_st!=B.cpu.m_st||memcmp(A.cpu.m_regs,B.cpu.m_regs,sizeof r0)){
				printf("frame %d slice %llu: start pc %08x (%08x) t %llu; recomp pc %08x st %08x t %llu ppc %08x; interp pc %08x st %08x t %llu ppc %08x\n",f,(unsigned long long)sl,pc0,q0,(unsigned long long)t0,A.cpu.m_pc,A.cpu.m_st,(unsigned long long)A.now,A.cpu.m_ppc,B.cpu.m_pc,B.cpu.m_st,(unsigned long long)B.now,B.cpu.m_ppc);
				for(int i=0;i<31;i++)if(memcmp(&A.cpu.m_regs[i],&B.cpu.m_regs[i],4))printf("  %c%d %08x %08x (was %08x)\n",i<16?'A':'B',i<16?i:30-i,A.cpu.m_regs[i].reg,B.cpu.m_regs[i].reg,r0[i].reg); return 0; } } }
	puts("equal"); }