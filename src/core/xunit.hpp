// Midway X-Unit main board: Revolution X (1994, program revision 2.0).
// Hardware behaviour follows MAME's midxunit and midtunit_v (BSD-3-Clause, Alex Pasadyn, Zsolt Vasvari, Ernesto Corvi, Aaron Giles).
#pragma once
#include "tms34010.hpp"
#include "pic16c57.hpp"
#include "dcs.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <vector>
struct RomSet { std::vector<uint8_t> main,gfx,sound,pic; };
// One blitter command. gfx is a bit offset. In Frame::blits x,y (and the vertical clip) are relative to the visible picture;
// x may lie far outside it. x,y is where the first pixel goes: with cmd 0x10 the row runs to the left, with 0x20 the rows run up.
struct Blit {
	uint32_t gfx; int16_t x,y; uint16_t w,h,pal,cmd,xstep,ystep; int16_t clipL,clipT,clipR,clipB; uint16_t skipL,skipR; uint8_t color;
	[[nodiscard]] int bpp()const{const int b=(cmd>>12)&7;return b?b:8;}
	[[nodiscard]] int srcW()const{return std::max(0,int(w)-int(skipR)-int(skipL));}
	[[nodiscard]] int outW()const{return ((srcW()<<8)+xstep-1)/xstep;} [[nodiscard]] int outH()const{return ((int(h)<<8)+ystep-1)/ystep;}   // size on screen
	[[nodiscard]] int left()const{return cmd&0x10?x-outW()+1:x;} [[nodiscard]] int top()const{return cmd&0x20?y-outH()+1:y;} };
struct Frame {
	static constexpr int MaxW=512, MaxH=256;
	int width=0,height=0; std::vector<uint16_t> pix; std::vector<uint16_t> pal=std::vector<uint16_t>(0x8000);   // pens; xRGB1555
	std::vector<Blit> blits;            // display list of the visible page
	// What the list does not explain: status bar, text and erased background. Pen plus one of these bits.
	static constexpr uint32_t LayerBelow=0x10000, LayerAbove=0x20000; std::vector<uint32_t> layer;
	int row0=0,col0=0; uint64_t number=0;
};
struct Inputs { uint16_t in0=0xffff,in1=0xffff,in2=0xffff,dsw=Dip; uint8_t gun_x[3]={0x80,0x80,0x80},gun_y[3]={0x80,0x80,0x80};
	static constexpr uint16_t Dip=0xffbe&~0x0800&~0x0040, FreePlay=Dip&~0x001c; };          // not mirrored, coinage by DIP, 1 credit to start, 3 players, Revolution X cabinet
struct XUnit {
	Tms34010 cpu; Dcs snd; Pic16c57 pic; Inputs in; Frame frame;
	std::vector<uint16_t> ram,rom,vram; std::vector<uint8_t> cmos,gfx;
	uint64_t now=0,frames=0; bool recompiled=true,program_ok=false;                 // program_ok: the RAM copy of the program is complete
	std::function<void(XUnit&)> on_vblank; bool recoil[3]{};
	bool aim_on[3]{}; int aim_x[3]{},aim_y[3]{};                         // exact aim in picture pixels; replaces the 8 bit gun reading
	int wide_margin=0;                                                 // extra columns per side the host asked for; they cost the game no blitter time
	explicit XUnit(const RomSet& r);
	void reset(); void run_frame();
	uint16_t read(uint32_t a); void write(uint32_t a,uint16_t v);
	uint16_t peek16(uint32_t a)const{return ram[(a>>4)&0xfffff];} void poke16(uint32_t a,uint16_t v){ram[(a>>4)&0xfffff]=v;}
	uint32_t peek32(uint32_t a)const{return peek16(a)|uint32_t(peek16(a+16))<<16;} void poke32(uint32_t a,uint32_t v){poke16(a,uint16_t(v));poke16(a+16,uint16_t(v>>16));}
	static constexpr uint64_t NsPerCycle=100;                          // 40 MHz, four clocks per machine cycle
	static constexpr uint32_t PlayerBase=0x203f2d70,PlayerStride=0x660;     // object that owns gun position, energy and CDs
	static constexpr double RefreshHz=8000000.0/(506*289);
	uint64_t cpu_now()const{return now-(cpu.m_icount>0?uint64_t(cpu.m_icount)*NsPerCycle:0);}
	std::function<void(int)> dma_trace; std::function<void(uint32_t,uint16_t,bool)> trace;                 // tests: accesses outside RAM and ROM
private:
	uint16_t dma[18]{}; uint8_t uart[8]{}; uint8_t pic_cmd=0,pic_data=0,pic_clk=0,pic_status=0; uint8_t adc=0; uint64_t adc_ready=~0ull; bool adc_int=false;
	uint64_t next_line=0,dma_done=~0ull; int vcount=0; bool frame_done=false;
	// Pixel provenance. blit: its number; CPU write: number of the latest blit | CpuBit; 0 = erased.
	static constexpr uint32_t CpuBit=0x80000000u; std::vector<uint32_t> own; std::vector<Blit> log; uint32_t log_base=1,mark[2]={1,1},pend[2]={1,1};
	uint32_t next_id()const{return log_base+uint32_t(log.size());} static int page_of(const Blit& b){return b.clipB-b.clipT<256?b.clipT>=254:b.y>=254&&b.y<508;}
	void scanline(); void draw_line(int y); void dma_go(); void run_slice(); void finish_frame(); void sound_irq();
	template<bool Scale> void blit(const Blit& b,uint32_t offset);
	friend class Tms34010;
};
void recomp_run(Tms34010& c); extern const bool recomp_available;
RomSet load_romset(const std::string& zip_or_dir,std::string& err);