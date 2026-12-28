// eq <roms> <cmos> <frames> <out.txt> <interp 0|1> <players> [first miss list]: plays by itself, writes a hash of the machine per 10 frames.
// The recompiled and the interpreted run must give identical files.
#include "play.hpp"
#include <map>
extern uint64_t recomp_fallback_ops; extern void (*recomp_miss)(uint32_t);
static std::map<uint32_t,int> miss; static uint32_t prev=0; static bool wasMiss=false; static XUnit* X;
static uint64_t Hash(const void* p,size_t n,uint64_t h){ auto* q=static_cast<const uint64_t*>(p); for(size_t i=0;i<n/8;i++){h=(h^q[i])*0x9E3779B97F4A7C15ull;h^=h>>29;} return h; }
int main(int c,char**v){ Player p(v[1],v[2]); X=p.m.get(); auto&m=*p.m; const bool in=atoi(v[5]); m.recompiled=!in; p.players=atoi(v[6]); p.bombs=true;
	if(!in&&c>7) recomp_miss=[](uint32_t pc){ if(!X->program_ok||pc<0x20800000u)return; if(pc-prev-16>=64)miss[pc]++; prev=pc; };
	FILE* o=fopen(v[4],"w"); auto put=[&]{ uint64_t h=Hash(m.ram.data(),m.ram.size()*2,1); h=Hash(m.vram.data(),0x100000,h); h=Hash(m.frame.pal.data(),0x10000,h); h=Hash(m.cmos.data(),0x2000,h); fprintf(o,"%d %016llx %08x\n",p.n,(unsigned long long)h,m.cpu.m_pc); };
	p.start(); put(); const uint64_t f0=recomp_fallback_ops; for(int i=1;i<=atoi(v[3]);i++){ p.god(); p.step(); if(i%10==0)put(); }
	fclose(o); printf("%s fallback ops: boot %llu, play %llu; %zu addresses\n",in?"interp":"recomp",(unsigned long long)f0,(unsigned long long)(recomp_fallback_ops-f0),miss.size()); if(c>7)if(FILE*f=fopen(v[7],"w")){for(auto&[a,n]:miss)fprintf(f,"%08x\n",a);fclose(f);} }