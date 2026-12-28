// find <roms> <cmos> cd|energy|credits: looks for game variables by making them change.
#include "play.hpp"
#include <string>
using Snap=std::vector<uint16_t>;
int main(int c,char**v){ Player p(v[1],v[2]); auto&m=*p.m; const std::string w=v[3]; const uint32_t End=0x80000; // words: variables end where the program copy starts
	auto run=[&](int n){p.idle();for(int i=0;i<n;i++)p.raw();};
	if(w=="credits"){ run(500);p.press(&Inputs::in2,4,400); Snap a=m.ram; std::vector<uint8_t> ca=m.cmos; std::vector<char> ok(End,1),co(ca.size(),1); int prev=-1; for(int k=1;k<=4;k++){ p.press(&Inputs::in2,1,60); for(uint32_t i=0;i<End;i++)if(m.ram[i]!=uint16_t(a[i]+k))ok[i]=0; for(size_t i=0;i<ca.size();i++)if(m.cmos[i]!=uint8_t(ca[i]+k))co[i]=0; }
		for(uint32_t i=0;i<End;i++)if(ok[i])printf("ram %08x = %u\n",0x20000000+(i<<4),m.ram[i]); for(size_t i=0;i<co.size();i++)if(co[i])printf("cmos %zx = %u\n",i,m.cmos[i]); return 0; }
	p.players=3; p.start(); run(300);
	if(w=="cd"){ for(int pl=0;pl<3;pl++){ std::vector<char> ok(End,1); Snap a=m.ram; for(uint32_t i=0;i<End;i++)ok[i]=a[i]>0&&a[i]<200; for(int k=1;k<=3;k++){ if(pl==0)p.press(&Inputs::in0,0x20,50);else if(pl==1)p.press(&Inputs::in0,0x2000,50);else p.press(&Inputs::in1,0x20,50); for(uint32_t i=0;i<End;i++)if(m.ram[i]!=uint16_t(a[i]-k))ok[i]=0; } printf("player %d:",pl+1); for(uint32_t i=0;i<End;i++)if(ok[i])printf(" %08x=%u",0x20000000+(i<<4),m.ram[i]); puts(""); } return 0; }
	// energy: only ever goes down while nobody shoots
	Snap a=m.ram,first=a; std::vector<char> ok(End,1); std::vector<uint8_t> ch(End); const int N=c>4?atoi(v[4]):1500; for(int i=0;i<N;i++){ p.idle(); p.raw(); for(uint32_t q=0;q<End;q++){ const uint16_t n=m.ram[q]; if(n!=a[q]){ if(int16_t(n)>int16_t(a[q])||int16_t(n)<0)ok[q]=0; else if(ch[q]<255)ch[q]++; a[q]=n; } } }
	for(uint32_t q=0;q<End;q++)if(ok[q]&&ch[q]>=4&&ch[q]<200)printf("%08x: %d -> %d in %d steps\n",0x20000000+(q<<4),int16_t(first[q]),int16_t(a[q]),ch[q]); }