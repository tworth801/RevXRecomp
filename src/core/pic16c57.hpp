// PIC16C57 microcontroller: the board's serial-number chip. It runs the program from the player's own ROM set.
#pragma once
#include <cstdint>
#include <functional>
#include <span>
#include <vector>
class Pic16c57 {
public:
	static constexpr uint64_t NsPerInstruction=6400;       // 625 kHz, four clocks per instruction
	std::function<uint8_t()> read_a,read_c; std::function<void(uint8_t)> write_b,write_c;
	void set_rom(std::span<const uint8_t> r){ rom_.assign(2048,0xfff); for(size_t i=0;i<2048&&i*2+1<r.size();i++) rom_[i]=uint16_t((r[i*2]|r[i*2+1]<<8)&0xfff); }
	void reset(uint64_t now){ pc_=0x7ff; w_=0; status_=0x18; fsr_=0; option_=0x3f; tmr_=0; pre_=0; sp_=0; trisa_=trisb_=trisc_=0xff; pa_=pb_=pc_out_=0; for(auto& v:ram_)v=0; t_=now; }
	void run_until(uint64_t now){ if(rom_.empty())return; while(t_+NsPerInstruction<=now){ const int n=step(); t_+=uint64_t(n)*NsPerInstruction; tick(n); } }
	uint16_t pc() const { return pc_; }
private:
	std::vector<uint16_t> rom_; uint16_t pc_=0x7ff,stack_[2]{}; int sp_=0; uint8_t w_=0,status_=0,fsr_=0,option_=0,tmr_=0; int pre_=0; uint8_t trisa_=0xff,trisb_=0xff,trisc_=0xff,pa_=0,pb_=0,pc_out_=0,ram_[128]{}; uint64_t t_=0;
	enum:uint8_t{C=1,DC=2,Z=4};
	void tick(int n){ if(option_&0x20)return; if(option_&8){tmr_=uint8_t(tmr_+n);return;} pre_+=n; const int d=2<<(option_&7); while(pre_>=d){pre_-=d;tmr_++;} }
	int addr(int f) const { if(!f)f=fsr_&0x1f; return f<0x10?f:(f|(fsr_&0x60)); }                       // 0x10-0x1f are banked by FSR bits 5 and 6
	uint8_t rd(int f){ const int a=addr(f); switch(a){ case 0:return 0; case 1:return tmr_; case 2:return uint8_t(pc_); case 3:return status_; case 4:return uint8_t(fsr_|0x80);
		case 5:return uint8_t(((read_a?read_a():0)&trisa_)|(pa_&~trisa_))&0x0f; case 6:return uint8_t(pb_&~trisb_); case 7:return uint8_t(((read_c?read_c():0)&trisc_)|(pc_out_&~trisc_)); } return ram_[a&127]; }
	void wr(int f,uint8_t v){ const int a=addr(f); switch(a){ case 0:return; case 1:tmr_=v;pre_=0;return; case 2:pc_=uint16_t(((status_&0x60)<<4)|v);return; case 3:status_=uint8_t((status_&0x18)|(v&0xe7));return; case 4:fsr_=v;return;
		case 5:pa_=v;return; case 6:pb_=v;out_b();return; case 7:pc_out_=v;out_c();return; } ram_[a&127]=v; }
	void out_b(){ if(write_b)write_b(uint8_t(pb_&~trisb_)); } void out_c(){ if(write_c)write_c(uint8_t(pc_out_&~trisc_)); }
	void flag(uint8_t m,bool on){ status_=uint8_t(on?status_|m:status_&~m); }
	void push(uint16_t v){ stack_[1]=stack_[0]; stack_[0]=v; } uint16_t pop(){ const uint16_t v=stack_[0]; stack_[0]=stack_[1]; return v; }
	int step(){
		const uint16_t op=rom_[pc_&0x7ff]; pc_=(pc_+1)&0x7ff; const int f=op&0x1f; const bool toF=op&0x20; const uint8_t k=uint8_t(op);
		auto put=[&](uint8_t v){ if(toF){wr(f,v);return addr(f)==2?2:1;} w_=v; return 1; };
		switch(op>>8){
		case 0x8: w_=k; pc_=pop(); return 2;
		case 0x9: push(pc_); pc_=uint16_t(((status_&0x60)<<4)|k); return 2;
		case 0xa: case 0xb: pc_=uint16_t(((status_&0x60)<<4)|(op&0x1ff)); return 2;
		case 0xc: w_=k; return 1; case 0xd: w_|=k; flag(Z,!w_); return 1; case 0xe: w_&=k; flag(Z,!w_); return 1; case 0xf: w_^=k; flag(Z,!w_); return 1;
		case 0x4: { const uint8_t v=rd(f); wr(f,uint8_t(v&~(1<<((op>>5)&7)))); return 1; }
		case 0x5: { const uint8_t v=rd(f); wr(f,uint8_t(v|(1<<((op>>5)&7)))); return 1; }
		case 0x6: if(!(rd(f)>>((op>>5)&7)&1)){pc_=(pc_+1)&0x7ff;return 2;} return 1;
		case 0x7: if(rd(f)>>((op>>5)&7)&1){pc_=(pc_+1)&0x7ff;return 2;} return 1;
		}
		switch(op>>6){
		case 0x00:
			if(op&0x20){ wr(f,w_); return addr(f)==2?2:1; }
			switch(op){ case 2:option_=w_&0x3f;break; case 5:trisa_=w_;break; case 6:trisb_=w_;out_b();break; case 7:trisc_=w_;out_c();break; default:break; } return 1;   // SLEEP and CLRWDT need no action here
		case 0x01: if(toF)wr(f,0);else w_=0; flag(Z,true); return 1;
		case 0x02: { const uint8_t v=rd(f); const int r=v-w_; flag(C,r>=0); flag(DC,(v&15)>=(w_&15)); flag(Z,!uint8_t(r)); return put(uint8_t(r)); }
		case 0x03: { const uint8_t v=uint8_t(rd(f)-1); flag(Z,!v); return put(v); }
		case 0x04: { const uint8_t v=rd(f)|w_; flag(Z,!v); return put(v); }
		case 0x05: { const uint8_t v=rd(f)&w_; flag(Z,!v); return put(v); }
		case 0x06: { const uint8_t v=rd(f)^w_; flag(Z,!v); return put(v); }
		case 0x07: { const uint8_t v=rd(f); const int r=v+w_; flag(C,r>255); flag(DC,(v&15)+(w_&15)>15); flag(Z,!uint8_t(r)); return put(uint8_t(r)); }
		case 0x08: { const uint8_t v=rd(f); flag(Z,!v); return put(v); }
		case 0x09: { const uint8_t v=uint8_t(~rd(f)); flag(Z,!v); return put(v); }
		case 0x0a: { const uint8_t v=uint8_t(rd(f)+1); flag(Z,!v); return put(v); }
		case 0x0b: { const uint8_t v=uint8_t(rd(f)-1); const int n=put(v); if(!v){pc_=(pc_+1)&0x7ff;return 2;} return n; }
		case 0x0c: { const uint8_t v=rd(f); const uint8_t r=uint8_t(v>>1|(status_&C?0x80:0)); flag(C,v&1); return put(r); }
		case 0x0d: { const uint8_t v=rd(f); const uint8_t r=uint8_t(v<<1|(status_&C?1:0)); flag(C,v&0x80); return put(r); }
		case 0x0e: { const uint8_t v=rd(f); return put(uint8_t(v<<4|v>>4)); }
		case 0x0f: { const uint8_t v=uint8_t(rd(f)+1); const int n=put(v); if(!v){pc_=(pc_+1)&0x7ff;return 2;} return n; }
		}
		return 1;
	}
};
