// DCS sound board of the X-Unit: ADSP-2105 at 10 MHz, 2K words of shared RAM, 8 sound ROMs, serial DAC.
// The processor core was written for this project from Analog Devices' ADSP-2100 family documentation;
// board behaviour follows MAME's dcs.cpp (BSD-3-Clause, Aaron Giles).
#pragma once
#include <cstdint>
#include <span>
#include <vector>
class Dcs {
public:
	static constexpr double SampleRate=31250;
	std::vector<float> out; std::vector<uint8_t> cmdlog; uint32_t unknown_ops=0; double dac_rate=0;
	void set_rom(std::span<const uint8_t> r){rom_.assign(r.begin(),r.end());}
	void reset(uint64_t now); void reset_line(uint64_t now,bool asserted); void run_until(uint64_t now);
	void write(uint8_t v){in_=v;inFull_=true;line2_=true;if(icntl&4)pend_|=32;idle_=false;cmdlog.push_back(v);} uint8_t read(){outFull_=false;return uint8_t(outv_);}
	bool output_full()const{return outFull_;} bool input_empty()const{return !inFull_;}
	uint16_t pc=0; uint32_t peek(uint16_t a)const{return pr(a);} uint16_t reg(int g,int n){return rd(g,n);} int trace_left=0;   // tests
private:
	static constexpr uint64_t Cyc=100;
	std::vector<uint8_t> rom_; uint32_t pm_[0x4000]{}; uint16_t dm_[0x200]{},ctl_[32]{}; int bank_=0; uint16_t in_=0,outv_=0; bool inFull_=false,outFull_=false,line2_=false,held_=false,idle_=false; uint64_t t_=0,nextSample_=0;
	struct Bank{uint16_t ax[2],ay[2],ar,af,mx[2],my[2],mf,si;int16_t se,sb;int64_t mr;uint32_t sr;} r{},alt{};
	uint16_t I[8]{},L[8]{},Bs[8]{}; int16_t M[8]{}; uint8_t astat=0,mstat=0,imask=0,icntl=0,px=0,pend_=0; uint16_t cntr=0; uint16_t loop_=0xffff;uint8_t loopc_=0;
	std::vector<uint16_t> pcs_,cns_; std::vector<uint32_t> lps_; std::vector<uint32_t> sts_;
	bool dac_=false; int ireg_=0,incs_=0,size_=0; uint64_t bufNext_=0; double sampNs_=32000; std::vector<int16_t> fifo_; size_t fifoPos_=0; int timerLeft_=0,timerPre_=0;
	void boot(); void cpuReset(); void step(); bool cond(int c); void interrupts(); void take(int bit,int vec); void half();
	uint32_t pr(uint16_t a)const{a&=0x3fff;return a<0x400?pm_[a]:a>=0x800&&a<0x2000?pm_[0x800+(a&0x7ff)]:0;} void pw(uint16_t a,uint32_t v){a&=0x3fff;if(a<0x400)pm_[a]=v;else if(a>=0x800&&a<0x2000)pm_[0x800+(a&0x7ff)]=v;}
	uint16_t dr(uint16_t a); void dw(uint16_t a,uint16_t v); uint16_t dag(int i,int m,bool rev);
	uint16_t rd(int g,int n); void wr(int g,int n,uint16_t v); void setMstat(uint8_t v); void compute(uint32_t op,bool toF); void shift(int f,int x,int e); void flags(bool z,bool n,bool v,bool c);
	uint16_t xalu(int n),xsh(int n); void rebase(int i); uint16_t ppop(){if(pcs_.empty())return 0;const uint16_t v=pcs_.back();pcs_.pop_back();return v;} void lpop(){if(!lps_.empty())lps_.pop_back();if(lps_.empty())loop_=0xffff;else{loop_=uint16_t(lps_.back()>>4);loopc_=lps_.back()&15;}}
};