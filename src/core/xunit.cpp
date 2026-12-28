#include "xunit.hpp"
#include <algorithm>
XUnit::XUnit(const RomSet& r):ram(0x100000),rom(0x100000),vram(0x80000+2048),cmos(0x2000),gfx(r.gfx){
	for(size_t i=0;i<rom.size();i++) rom[i]=uint16_t(r.main[i*2]|r.main[i*2+1]<<8);
	gfx.resize(0x1000000+4096); snd.set_rom(r.sound); pic.set_rom(r.pic);
	pic.read_a=[this]{return pic_cmd;}; pic.read_c=[this]{return uint8_t(pic_clk^1);}; pic.write_b=[this](uint8_t v){pic_data=v;}; pic.write_c=[this](uint8_t v){pic_status=v>>1&1;};
	cpu.m_bus=this;cpu.m_ram=ram.data();cpu.m_rom=rom.data(); frame.pix.resize(Frame::MaxW*Frame::MaxH); frame.layer.resize(Frame::MaxW*Frame::MaxH); own.resize(vram.size()); reset();
}
void XUnit::reset(){
	std::fill(std::begin(dma),std::end(dma),0);std::fill(std::begin(uart),std::end(uart),0);std::fill(ram.begin(),ram.end(),0);std::fill(vram.begin(),vram.end(),0);std::fill(own.begin(),own.end(),0);log.clear();log_base=mark[0]=mark[1]=pend[0]=pend[1]=1;
	pic_cmd=pic_data=pic_clk=pic_status=0;adc=0;adc_ready=~0ull;adc_int=false;dma_done=~0ull;vcount=0;next_line=now;
	program_ok=false;cpu.reset();snd.reset(now);pic.reset(now);
}
bool Tms34010::code_hook(){ // A9 = player object, A3 = position (y in the upper half)
	const uint32_t o=uint32_t(m_regs[9].reg)-XUnit::PlayerBase; if(o%XUnit::PlayerStride==0&&o/XUnit::PlayerStride<3){ const uint32_t q=o/XUnit::PlayerStride; if(m_bus->aim_on[q])m_regs[3].reg=int32_t(uint32_t(m_bus->aim_y[q])<<16|uint32_t(m_bus->aim_x[q]&0xffff)); } return false; }
uint16_t Tms34010::bus_r(uint32_t a){return m_bus->read(a);}
void Tms34010::bus_w(uint32_t a,uint16_t v){m_bus->write(a,v);}
void Tms34010::m_to_shiftreg_cb(uint32_t a,uint16_t* sr){memcpy(sr,&m_bus->vram[(a>>3)&0x7ffff],2048);}
void Tms34010::m_from_shiftreg_cb(uint32_t a,uint16_t* sr){const uint32_t o=(a>>3)&0x7ffff;memcpy(&m_bus->vram[o],sr,2048);memset(&m_bus->own[o],0,4096);}
uint16_t Tms34010::io_register_r(uint32_t o){
	if(o==REG020_REFADR) return uint16_t(m_bus->cpu_now()/XUnit::NsPerCycle/8);
	if(o==REG020_HCOUNT){ const int t=m_IOregs[REG020_HTOTAL]+1; const int64_t left=int64_t(m_bus->next_line)-int64_t(m_bus->cpu_now()); int r=t-int(left/125)+m_IOregs[REG020_HEBLNK]; return uint16_t(r>t?r-t:r); }
	return m_IOregs[o];
}
void XUnit::sound_irq(){ if(uart[1]!=0x66) cpu.set_irq1(snd.output_full()); }
uint16_t XUnit::read(uint32_t a){
	if(a<0x00400000){const uint32_t o=(a>>4)*2;return uint16_t((vram[o]&0xff)|vram[o+1]<<8);}
	if(a>=0x00800000&&a<0x00c00000){const uint32_t o=((a-0x00800000)>>4)*2;return uint16_t(vram[o]>>8|(vram[o+1]&0xff00));}
	if(a>=0xf8000000&&a<0xff000000){const uint32_t o=(a-0xf8000000)>>3&~1u;return uint16_t(gfx[o]|gfx[o+1]<<8);}
	if(a>=0xa0800000&&a<0xa0900000)return a&16?0:frame.pal[(a-0xa0800000)>>5];
	if(a>=0xa0440000&&a<0xa0480000)return a&16?0:cmos[(a-0xa0440000)>>5];
	if((a&0xffbfff00)==0xc0800000){int r=(a>>4)&15;return dma[r?r:1];}
	if(a>=0xc0000000&&a<0xc0000400)return cpu.io_register_r((a>>4)&63);
	if(trace)trace(a,0,false);
	switch(a&~31u){
	case 0x60400000: if(a&16)return 0; pic.run_until(cpu_now()); if(cpu_now()>=adc_ready){adc_int=true;adc_ready=~0ull;} return uint16_t(pic_status<<1|(adc_int?1:0));
	case 0x60c00000: return a&16?0xffff:in.in0; case 0x60c00020: return a&16?0xffff:in.in1; case 0x60c00040: return a&16?0xffff:in.in2; case 0x60c00060: return a&16?0xffff:in.dsw;
	case 0x60c000e0: if(a&16)return 0; pic.run_until(cpu_now()); return pic_data;
	case 0x80800000: { if(a&16)return 0; adc_int=false; const int c=(adc&0x18)==8?adc&7:-1; return c<0||c>5?0:c&1?in.gun_y[c>>1]:in.gun_x[c>>1]; }
	}
	if(a>=0x80c00000&&a<0x80c00100&&!(a&16)){ const int r=(a>>5)&7; const bool loop=uart[1]==0x66; if(!loop){snd.run_until(cpu_now());}
		uint16_t v; switch(r){ case 0:v=0x13;break; case 1:v=loop?5:uint16_t((snd.output_full()?1:0)|(snd.input_empty()?4:0));break; case 5:v=loop?5:uint16_t((snd.input_empty()?1:0)|(snd.output_full()?4:0));break;
			case 3:v=loop?uart[3]:snd.read();sound_irq();break; default:v=uart[r]; } return v; }
	return 0;
}
void XUnit::write(uint32_t a,uint16_t v){
	if(a<0x00400000){const uint32_t o=(a>>4)*2;own[o]=own[o+1]=(next_id()-1)|CpuBit;vram[o]=uint16_t((v&0xff)|dma[8]<<8);vram[o+1]=uint16_t(v>>8|(dma[8]&0xff00));return;}
	if(a>=0x00800000&&a<0x00c00000){const uint32_t o=((a-0x00800000)>>4)*2;own[o]=own[o+1]=(next_id()-1)|CpuBit;vram[o]=uint16_t((vram[o]&0xff)|v<<8);vram[o+1]=uint16_t((vram[o+1]&0xff)|(v&0xff00));return;}
	if(a>=0xa0800000&&a<0xa0900000){if(!(a&16))frame.pal[(a-0xa0800000)>>5]=v;return;}
	if(a>=0xa0440000&&a<0xa0480000){if(!(a&16))cmos[(a-0xa0440000)>>5]=uint8_t(v);return;}
	if((a&0xffbfff00)==0xc0800000){int r=(a>>4)&15;if(!(dma[15]&0x20)&&(r==12||r==13))r+=4;dma[r]=v;if(dma_trace)dma_trace(r);if(r==1){cpu.set_irq0(false);if(v&0x8000)dma_go();}return;}
	if(a>=0xc0000000&&a<0xc0000400){cpu.io_register_w((a>>4)&63,v);return;}
	if(trace)trace(a,v,true);
	if(a>=0x40800000&&a<0x50000000){ if((a&~15u)==0x40c00000)snd.reset_line(cpu_now(),(v&2)!=0); return; }
	if(a&16)return;
	switch(a&~31u){
	case 0x60400000: pic.run_until(cpu_now());pic_clk=v>>1&1;return;
	case 0x60c000e0: pic.run_until(cpu_now());pic_cmd=v&15;return;
	case 0x80800000: adc=uint8_t(v);adc_int=false;adc_ready=cpu_now()+40000;return;
	}
	if(a>=0x60c00080&&a<0x60c000e0){ if(((a-0x60c00080)>>5)!=2)for(int i=0;i<3;i++)recoil[i]=v>>i&1; return; }
	if(a>=0x80c00000&&a<0x80c00100){ const int r=(a>>5)&7; const bool loop=uart[1]==0x66; if(!loop)snd.run_until(cpu_now()); if(r==3){if(loop)uart[3]=uint8_t(v);else snd.write(uint8_t(v));} else if(r==5)snd.read(); else uart[r]=uint8_t(v); sound_irq(); }
}
template<bool Scale> void XUnit::blit(const Blit& b,uint32_t offset){
	const int bpp=((b.cmd>>12)&7)?(b.cmd>>12)&7:8,mask=(1<<bpp)-1,xstep=Scale?b.xstep:0x100,ystep=Scale?b.ystep:0x100; const bool skip=b.cmd&0x80,fx=b.cmd&0x10,fy=b.cmd&0x20; const int preS=(b.cmd>>8)&3,postS=(b.cmd>>10)&3;
	const int zero=b.cmd&4?2:b.cmd&1,solid=b.cmd&8?2:(b.cmd>>1)&1; const uint16_t cv=b.pal|b.color; const uint32_t end=0x8000000;
	auto get=[&](uint32_t o,int m){const uint32_t y=(o&(end-1))>>3;return ((gfx[y]|gfx[y+1]<<8)>>(o&7))&m;};
	int sy=b.y&511; const uint32_t id=next_id()-1;
	for(int iy=0;iy<b.h<<8;){
		int pre=0,post=0,ix=0,sx=b.x&1023,width=b.w<<8; uint32_t o=offset;
		if(skip){ const int v=get(o,0xff);o+=8;pre=(v&15)<<preS;post=(v>>4)<<postS;const int tx=(pre<<8)/xstep;sx=(sx+(fx?-tx:tx))&1023;ix=tx*xstep;width-=post<<8; }
		if(sy>=b.clipT&&sy<=b.clipB){
			if(ix<b.skipL<<8){const int tx=(((b.skipL<<8)-ix)/xstep)*xstep;ix+=tx;o+=uint32_t(tx>>8)*uint32_t(bpp);}
			width=std::min(width,(b.w-b.skipR)<<8); uint16_t* d=&vram[size_t(sy)*512]; uint32_t* ow=&own[size_t(sy)*512];
			while(ix<width){
				if(sx>=b.clipL&&sx<=b.clipR){ const int p=get(o,mask); const int k=p?solid:zero; if(k){d[sx]=k==2?cv:uint16_t(b.pal|p);ow[sx]=id;} }
				sx=(sx+(fx?-1:1))&1023; const int t=ix>>8; ix+=xstep; o+=uint32_t(((ix>>8)-t)*bpp); } }
		sy=(sy+(fy?-1:1))&511; int rows=(iy+ystep)>>8; rows-=iy>>8; iy+=ystep;
		if(!skip)offset+=uint32_t(rows*b.w*bpp);
		else while(rows-->0){ const int v=get(offset,0xff);offset+=8;const int n=b.w-((v&15)<<preS)-((v>>4)<<postS);if(n>0)offset+=uint32_t(n*bpp); }
	}
}
void XUnit::dma_go(){
	const uint16_t c=dma[1]; Blit b{}; b.x=int16_t(dma[4]&1023);b.y=int16_t(dma[5]&511);b.w=dma[6]&1023;b.h=dma[7]&1023;b.pal=dma[8]&0x7f00;b.color=uint8_t(dma[9]);b.cmd=c;b.xstep=dma[10]?dma[10]:0x100;b.ystep=dma[11]?dma[11]:0x100;
	b.clipT=dma[12]&511;b.clipB=dma[13]&511;b.clipL=dma[16]&1023;b.clipR=dma[17]&1023; if(c&0x40){b.skipL=dma[0]&0xff;b.skipR=dma[0]>>8;}else b.skipR=dma[0];
	uint32_t g=dma[2]|uint32_t(dma[3])<<16; if((c&15)==12)g=0; if(g>=0xf8000000)g-=0xf8000000; int tw=(b.w<<8)/b.xstep; const int th=(b.h<<8)/b.ystep;
	if(wide_margin){ // the widened window must not reach the real picture, and must not slow the game down
		b.clipL=48;b.clipR=463; int x=b.x; if(x>=768)x-=1024; const int l=b.cmd&0x10?x-tw+1:x; tw=std::max(0,std::min(l+tw,464)-std::max(l,48)); }
	if(g<0x10000000){ b.gfx=g;
		if(log.size()>20000){ const uint32_t keep=std::min({mark[0],mark[1]}); const size_t n=log.size()>40000?log.size()/2:std::min<size_t>(keep-log_base,log.size()); log.erase(log.begin(),log.begin()+ptrdiff_t(n)); log_base+=uint32_t(n); }
		log.push_back(b); if(b.xstep==0x100&&b.ystep==0x100)blit<false>(b,g);else blit<true>(b,g); }
	dma_done=cpu_now()+41ull*uint64_t(tw*th);
	if(dma_done<now){const int cut=int((now-dma_done)/NsPerCycle);cpu.m_icount-=cut;now-=uint64_t(cut)*NsPerCycle;}
}
void XUnit::draw_line(int y){
	const auto*r=cpu.m_IOregs; if(y<0||y>=Frame::MaxH)return; const int w=std::clamp<int>(r[REG020_HSBLNK]-r[REG020_HEBLNK],0,512); const uint32_t f=(uint32_t(r[REG020_DPYNXH])<<16|(r[REG020_DPYNXL]&0xffe0))>>3;
	const uint16_t* s=&vram[f&0x3fe00]; uint16_t* d=&frame.pix[size_t(y)*Frame::MaxW]; frame.width=w; if(!y){frame.row0=int(f>>9&511);frame.col0=int(f&511);} const bool en=r[REG_DPYCTL]&0x8000;
	const uint32_t* o=&own[f&0x3fe00]; uint32_t* l=&frame.layer[size_t(y)*Frame::MaxW]; const int pg=frame.row0>=128&&frame.row0<384;
	if(!y)for(uint32_t i=std::max(pend[pg],log_base);i<next_id();i++)if(page_of(log[i-log_base])==pg){mark[pg]=pend[pg];break;}     // nothing new: the page is shown again, so is its list
	for(int x=0;x<w;x++){ const uint32_t c=(f+uint32_t(x))&511; d[x]=en?s[c]&0x7fff:0; const uint32_t k=o[c],id=k&~CpuBit; l[x]=!en||id<mark[pg]||((k&CpuBit)&&id+1==mark[pg])?d[x]|Frame::LayerBelow:k&CpuBit?d[x]|Frame::LayerAbove:0; }
}
void XUnit::scanline(){
	auto*r=cpu.m_IOregs; const int vs=r[REG020_VSBLNK],ve=r[REG020_VEBLNK],vt=r[REG020_VTOTAL]; r[REG020_VCOUNT]=uint16_t(vcount);
	if((r[REG_DPYCTL]&0x8000)&&vcount==r[REG_DPYINT])r[REG_INTPEND]|=TMS34010_DI;
	if(vcount==vs){r[REG020_DPYNXL]=r[REG020_DPYSTL]&0xffe0;r[REG020_DPYNXH]=r[REG020_DPYSTH];}
	if(vcount>=ve&&vcount<vs){ draw_line(vcount-ve); uint32_t n=r[REG020_DPYNXL]|uint32_t(r[REG020_DPYNXH])<<16; const uint32_t i=r[REG020_DINCL]|uint32_t(r[REG020_DINCH])<<16; n=(n&~31u)|((n+i)&31); if(!(n&31))n+=i&~31u; r[REG020_DPYNXL]=uint16_t(n);r[REG020_DPYNXH]=uint16_t(n>>16); }
	if(vcount==(vt>0?vs:256)){frame.height=std::clamp(vs-ve,0,int(Frame::MaxH));finish_frame();}
	if(++vcount>(vt>0?vt:288))vcount=0;
	next_line+=vt>0&&r[REG020_HTOTAL]>0?(r[REG020_HTOTAL]+1)*125ull:63250ull;
}
void XUnit::finish_frame(){
	const int pg=frame.row0>=128&&frame.row0<384,row=frame.row0>=384?frame.row0-512:frame.row0; frame.blits.clear();
	// Coordinates wrap at 1024 columns and 512 rows; take the copy that lies nearest to the middle of the picture.
	auto near=[](int a,int n,int mid,int wrap){while(a+n/2>mid+wrap/2)a-=wrap;while(a+n/2<mid-wrap/2)a+=wrap;return a;};
	for(uint32_t i=std::max(mark[pg],log_base);i<next_id();i++){ Blit b=log[i-log_base]; if(page_of(b)!=pg||!b.srcW()||!b.h)continue;
		const int l=b.left()-frame.col0,t=b.top()-row; b.x=int16_t(b.x-frame.col0+near(l,b.outW(),200,1024)-l); b.y=int16_t(b.y-row+near(t,b.outH(),127,512)-t);
		b.clipT=int16_t(std::max(b.clipT-row,-1)); b.clipB=int16_t(std::min(b.clipB-row,255)); frame.blits.push_back(b); }
	pend[pg]=next_id(); frame.number=++frames; if(on_vblank)on_vblank(*this); frame_done=true; }
void XUnit::run_slice(){
	const uint64_t t=std::min(next_line,dma_done);
	if(now<t){ const int c=int((t-now+NsPerCycle-1)/NsPerCycle); cpu.m_icount=c; now+=uint64_t(c)*NsPerCycle; if(recompiled&&recomp_available)recomp_run(cpu);else cpu.run_interpreter(); if(cpu.m_icount<0)now+=uint64_t(-cpu.m_icount)*NsPerCycle; cpu.m_icount=0; }
	if(dma_done<=now){dma_done=~0ull;dma[1]&=0x7fff;cpu.set_irq0(true);}
	while(next_line<=now){scanline(); snd.run_until(now); sound_irq();}
}
void XUnit::run_frame(){frame_done=false;while(!frame_done)run_slice();}