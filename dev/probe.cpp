// probe <roms> <cmos> <frames>: how the program builds its picture.
#include "play.hpp"
#include <map>
int main(int c,char**v){ Player p(v[1],v[2]); p.start(); auto&m=*p.m; const int N=atoi(v[3]);
	std::map<int,int> rows,wins,gaps; std::map<std::pair<int,int>,int> ypages; int last=-1,since=0; int hx[16]{}; int shown=0; uint64_t over=0,blits=0; std::map<std::string,int> clips;
	for(int i=0;i<N;i++){ p.step(); const auto&f=m.frame; rows[f.row0*1000+f.col0]++; ++since; if(f.row0!=last){gaps[since]++;since=0;last=f.row0;}
		for(auto&b:f.blits){ blits++; hx[(b.x&1023)>>6]++; ypages[{f.row0,b.clipT}]++; char s[64];snprintf(s,64,"%d..%d x %d..%d",b.clipT,b.clipB,b.clipL,b.clipR);clips[s]++; }
		if(i>=N-3){ printf("frame %d row0 %d blits %zu\n",i,f.row0,f.blits.size()); if(i==N-1)for(size_t k=0;k<f.blits.size()&&k<60;k++){auto&b=f.blits[k];printf(" g%07x x%d y%d w%d h%d pal%04x cmd%04x xs%x ys%x clip %d-%d %d-%d skip %d %d c%02x\n",b.gfx,b.x,b.y,b.w,b.h,b.pal,b.cmd,b.xstep,b.ystep,b.clipL,b.clipR,b.clipT,b.clipB,b.skipL,b.skipR,b.color);} } }
	for(auto&[k,n]:rows)printf("row0/col0 %d x%d\n",k,n); for(auto&[k,n]:gaps)printf("flip after %d: %d\n",k,n); for(auto&[k,n]:ypages)printf("shown %d clipT %d: %d\n",k.first,k.second,n); for(auto&[k,n]:clips)printf("clip %s: %d\n",k.c_str(),n);
	printf("x histogram:");for(int i=0;i<16;i++)printf(" %d:%d",i*64,hx[i]);puts("");
	// screen window candidates in work RAM
	for(uint32_t a=0x20000000;a<0x21000000-64;a+=16){ const int w0=int16_t(m.peek16(a)),w1=int16_t(m.peek16(a+16)),w2=int16_t(m.peek16(a+32)),w3=int16_t(m.peek16(a+48)); if((w2>=398&&w2<=401&&w3>=252&&w3<=256)||(w0==0&&w1>=398&&w1<=401))printf("win %08x: %d %d %d %d\n",a,w0,w1,w2,w3); }
}