#include "xunit.hpp"
#include <cstdio>
#include <memory>
#include <cstdlib>
int main(int c,char**v){ std::string e;auto rs=load_romset(v[1],e);auto m=std::make_unique<XUnit>(rs); int n=0; size_t seen=0; bool rd=false; m->trace=[&](uint32_t a,uint16_t d,bool w){ if((a&~31u)==0x80c00060&&!(a&16)&&n>505&&seen<40){printf("frame %d main %s data %02x pc %08x\n",n,w?"W":"R",d,m->cpu.m_ppc);seen++; if(w&&!rd){rd=true;m->snd.trace_left=atoi(v[2]);}} };
	for(n=1;n<=760;n++){ m->in.in2=n>=500&&n<506?0xfffb:0xffff; m->run_frame(); m->snd.out.clear(); if(n==490){ for(int a:{0,4,0x10,0x14,0x18}){for(int i=0;i<4;i++)printf("%04x:%06x ",a+i,m->snd.peek(uint16_t(a+i)));puts("");} } }
	for(int a=0x130;a<0x2c0;a++)printf("%s%04x:%06x",a%8?" ":"\n",a,m->snd.peek(uint16_t(a)));puts("");printf("cmds:");for(auto b:m->snd.cmdlog)printf(" %02x",b);puts(""); }