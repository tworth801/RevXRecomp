// cull <roms> <cmos> <frames> <window addr hex> <margin>: does widening this RAM window make the game draw more?
#include "play.hpp"
#include <map>
int main(int c,char**v){ Player p(v[1],v[2]); p.start(); auto&m=*p.m; const int N=atoi(v[3]),mg=atoi(v[5]); const uint32_t a=uint32_t(strtoul(v[4],nullptr,16));
	uint64_t in=0,left=0,right=0,n=0,wr=0; int lo=9999,hi=-9999; std::map<int,int> l0; std::map<uint32_t,int> pcs; int slow=0,last=-1;
	if(a)m.on_vblank=[&](XUnit&x){ const int w0=int16_t(x.peek16(a)),w2=int16_t(x.peek16(a+32)); l0[w0*10000+w2]++; if(w0==0&&(w2==400||w2==399)){x.poke16(a,uint16_t(-mg));x.poke16(a+32,uint16_t(w2+mg));wr++;} };
	for(int i=0;i<N;i++){ p.step(); const auto&f=m.frame; if(f.row0==last)slow++; last=f.row0;
		for(auto&b:f.blits){ int x=b.x-56; if(x>700)x-=1024; int w=int(b.w*256/b.xstep); int x0=(b.cmd&16)?x-w+1:x,x1=x0+w; n++; if(x1<=0)left++; else if(x0>=400)right++; else in++; lo=std::min(lo,x0);hi=std::max(hi,x1);} }
	printf("%08x: blits %llu inside %llu left %llu right %llu range %d..%d  written %llu  no flip %d |",a,(unsigned long long)n,(unsigned long long)in,(unsigned long long)left,(unsigned long long)right,lo,hi,(unsigned long long)wr,slow); int k=0; for(auto&[q,z]:l0)if(k++<5)printf(" %d:%d",q,z); puts(""); }