// play.hpp - boots the board with a calibrated CMOS file, starts a game and plays by itself. Shared by the tools in dev/.
#pragma once
#include "xunit.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
struct Player {
	std::unique_ptr<XUnit> m; int n=0; int players=1; bool shoot=true;
	Player(const char* roms,const char* nv){ std::string e;auto rs=load_romset(roms,e);if(!e.empty()){puts(e.c_str());exit(1);} m=std::make_unique<XUnit>(rs); if(FILE*f=fopen(nv,"rb")){fread(m->cmos.data(),1,m->cmos.size(),f);fclose(f);} m->reset(); }
	void idle(){ m->in.in0=m->in.in1=m->in.in2=0xffff; }
	void raw(){ m->run_frame(); m->snd.out.clear(); ++n; }
	void press(uint16_t Inputs::*r,int bit,int gap=40){ idle(); m->in.*r&=uint16_t(~bit); for(int i=0;i<6;i++)raw(); idle(); for(int i=0;i<gap;i++)raw(); }
	void start(){ idle(); for(int i=0;i<500;i++)raw(); press(&Inputs::in2,4,400); for(int i=0;i<2+players;i++)press(&Inputs::in2,1); press(&Inputs::in2,4); if(players>1)press(&Inputs::in2,0x20); if(players>2)press(&Inputs::in2,0x200); }
	void aim(int p,float x,float y){ m->in.gun_x[p]=uint8_t(255-std::clamp(int(x*255+.5f),0,255)); m->in.gun_y[p]=uint8_t(std::clamp(int(y*255+.5f),0,255)); }
	// Unlimited energy, CDs and credits for all players, like the cheats in the F1 menu.
	void god(){ for(uint32_t q=0;q<uint32_t(players);q++){ const uint32_t b=0x203f2c00+q*0x660; if(m->peek16(b+0x270)){m->poke16(b+0x270,187);m->poke16(b+0x4f0,60);m->poke16(b+0x290,25);} } m->cmos[0x9c2]=9;m->cmos[0x9c9]=0xf6; }
	bool bombs=false;
	void step(){ idle(); if(bombs&&n%50<3)m->in.in0&=uint16_t(~0x20); for(int p=0;p<players;p++){ const int w=(n+p*37)%90; aim(p,(w<45?w:90-w)/45.f*0.94f+0.03f,0.35f+0.3f*float(((n+p*50)/90)%3)/2.f*1.3f); if(shoot&&n%6<3){ if(p==0)m->in.in0&=uint16_t(~0x10); else if(p==1)m->in.in0&=uint16_t(~0x1000); else m->in.in1&=uint16_t(~0x10); } } raw(); }
};