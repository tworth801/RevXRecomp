#include "dcs.hpp"
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <utility>
enum:uint8_t{AZ=1,AN=2,AV=4,AC=8,AS=16,AQ=32,MV=64,SS=128};
void Dcs::reset(uint64_t now){t_=now;nextSample_=now;held_=false;std::memset(pm_,0,sizeof pm_);std::memset(dm_,0,sizeof dm_);out.clear();cpuReset();}
void Dcs::reset_line(uint64_t now,bool asserted){run_until(now);if(asserted){if(!held_){held_=true;cpuReset();}}else if(held_){held_=false;t_=now;}}
void Dcs::cpuReset(){bank_=0;std::memset(ctl_,0,sizeof ctl_);inFull_=outFull_=line2_=false;dac_=false;fifo_.clear();fifoPos_=0;boot();}
void Dcs::boot(){
	pc=0;r={};alt={};std::fill(I,I+8,uint16_t(0));std::fill(L,L+8,uint16_t(0));std::fill(M,M+8,int16_t(0));std::fill(Bs,Bs+8,uint16_t(0));astat=mstat=imask=icntl=pend_=0;cntr=0;loop_=0xffff;pcs_.clear();cns_.clear();lps_.clear();sts_.clear();idle_=false;
	if(rom_.empty())return; const uint8_t*s=&rom_[(size_t(bank_)*0x1000)%rom_.size()]; const int n=8*(s[3]+1); for(int i=0;i<n&&i<0x400;i++)pm_[i]=uint32_t(s[i*4]<<16|s[i*4+1]<<8|s[i*4+2]);
}
void Dcs::rebase(int i){uint16_t m=0;if(L[i])m=uint16_t(std::bit_ceil(unsigned(L[i]))-1);Bs[i]=I[i]&uint16_t(~m)&0x3fff;}
uint16_t Dcs::dag(int i,int m,bool rev){
	uint16_t a=I[i];int n=I[i]+M[m];if(L[i]){if(n<Bs[i])n+=L[i];else if(n>=Bs[i]+L[i])n-=L[i];}I[i]=uint16_t(n)&0x3fff;
	if(rev&&(mstat&2)){uint16_t b=0;for(int k=0;k<14;k++)if(a>>k&1)b|=uint16_t(1<<(13-k));a=b;}return a;
}
uint16_t Dcs::dr(uint16_t a){a&=0x3fff;if(a<0x2000)return uint16_t(pm_[0x800+(a&0x7ff)]>>8);if(a<0x3000)return uint16_t(0xff00|rom_[(size_t(bank_)*0x1000+(a&0xfff))%rom_.size()]);
	if(a==0x3403){inFull_=false;line2_=false;return in_;}if(a>=0x3800&&a<0x3a00)return dm_[a&0x1ff];if(a>=0x3fe0)return a==0x3ffc?uint16_t(timerLeft_):ctl_[a&31];return 0;}
void Dcs::dw(uint16_t a,uint16_t v){a&=0x3fff;if(a<0x2000){uint32_t&p=pm_[0x800+(a&0x7ff)];p=(p&0xff)|uint32_t(v)<<8;return;}if(a>=0x3000&&a<0x3400){bank_=v&0x7ff;return;}if(a==0x3403){outv_=v;outFull_=true;return;}if(a>=0x3800&&a<0x3a00){dm_[a&0x1ff]=v;return;}
	if(a>=0x3fe0){ctl_[a&31]=v;if(a==0x3fff&&(v&0x200)){ctl_[31]=v&uint16_t(~0x200);boot();pc=0xffff;}if(a==0x3fef&&!(v&2))dac_=false;if(a==0x3ffc)timerLeft_=v;}}
void Dcs::setMstat(uint8_t v){if((v^mstat)&1)std::swap(r,alt);if((v^mstat)&0x20)timerPre_=0;mstat=v&0x7f;}
uint16_t Dcs::rd(int g,int n){
	if(g==0)switch(n){case 0:case 1:return r.ax[n];case 2:case 3:return r.mx[n-2];case 4:case 5:return r.ay[n-4];case 6:case 7:return r.my[n-6];case 8:return r.si;case 9:return uint16_t(r.se);case 10:return r.ar;case 11:return uint16_t(r.mr);case 12:return uint16_t(r.mr>>16);case 13:return uint16_t(int16_t(int8_t(r.mr>>32)));case 14:return uint16_t(r.sr);default:return uint16_t(r.sr>>16);}
	if(g<3){const int i=(g-1)*4+(n&3);switch(n>>2){case 0:return I[i];case 1:return uint16_t(M[i]);case 2:return L[i];}return 0;}
	switch(n){case 0:return astat;case 1:return mstat;case 2:return uint16_t((pcs_.empty()?1:0)|(cns_.empty()?4:0)|(sts_.empty()?16:0)|(lps_.empty()?64:0));case 3:return imask;case 4:return icntl;case 5:return cntr;case 6:return uint16_t(r.sb);case 7:return px;}return 0;
}
void Dcs::wr(int g,int n,uint16_t v){
	auto mr=[&](int64_t x){r.mr=(x<<24)>>24;};
	if(g==0)switch(n){case 0:case 1:r.ax[n]=v;return;case 2:case 3:r.mx[n-2]=v;return;case 4:case 5:r.ay[n-4]=v;return;case 6:case 7:r.my[n-6]=v;return;case 8:r.si=v;return;case 9:r.se=int8_t(v);return;case 10:r.ar=v;return;
		case 11:mr((r.mr&~0xffffll)|v);return;case 12:mr(int64_t(int16_t(v))*65536|(r.mr&0xffff));return;case 13:mr(int64_t(int8_t(v))*(1ll<<32)|(r.mr&0xffffffffll));return;case 14:r.sr=(r.sr&0xffff0000u)|v;return;default:r.sr=(r.sr&0xffff)|uint32_t(v)<<16;return;}
	if(g<3){const int i=(g-1)*4+(n&3);switch(n>>2){case 0:I[i]=v&0x3fff;rebase(i);return;case 1:M[i]=int16_t(int16_t(v<<2)>>2);return;case 2:L[i]=v&0x3fff;rebase(i);return;}return;}
	switch(n){case 0:astat=uint8_t(v);return;case 1:setMstat(uint8_t(v));return;case 3:imask=v&0x3f;return;case 4:icntl=v&0x1f;return;case 5:cns_.push_back(cntr);if(cns_.size()>4)cns_.erase(cns_.begin());cntr=v&0x3fff;return;case 6:r.sb=int16_t(int16_t(v<<11)>>11);return;case 7:px=uint8_t(v);return;
		case 11:{ if(!(ctl_[31]&0x800)||!(ctl_[15]&2)){dac_=false;return;} ireg_=ctl_[15]>>9&7;const int m=(ctl_[15]>>7&3)|(ireg_&4);incs_=M[m]?M[m]:1;size_=L[ireg_];I[ireg_]&=uint16_t(~15);
			sampNs_=ctl_[18]&0x4000?100.0*2*(ctl_[17]+1)*16:32000; dac_rate=1e9/sampNs_; if(size_>1){dac_=true;bufNext_=t_+uint64_t(sampNs_*(size_/(2*incs_)));}return; }
		case 12:for(int b=0;b<6;b++){if(v>>b&1)pend_&=uint8_t(~(1<<b));if(v>>(b+6)&1)pend_|=uint8_t(1<<b);}return;case 13:cntr=v&0x3fff;return;}
}
void Dcs::half(){ // the serial port has sent half of the circular buffer
	uint16_t a=I[ireg_];const int n=size_/(2*incs_);if(fifoPos_>4096){fifo_.erase(fifo_.begin(),fifo_.begin()+ptrdiff_t(fifoPos_));fifoPos_=0;}for(int i=0;i<n;i++){fifo_.push_back(int16_t(dr(a)));a=uint16_t(a+incs_);}
	if(a>=Bs[ireg_]+size_){a=Bs[ireg_];pend_|=4;idle_=false;}I[ireg_]=a;bufNext_+=uint64_t(sampNs_*n);
}
bool Dcs::cond(int c){const bool z=astat&AZ,n=astat&AN,v=astat&AV;bool k;switch(c>>1){case 0:k=z;break;case 1:k=!((n!=v)||z);break;case 2:k=n!=v;break;case 3:k=v;break;case 4:k=astat&AC;break;case 5:k=astat&AS;break;case 6:k=astat&MV;break;default:if(c==15)return true;cntr=(cntr-1)&0x3fff;if(cntr!=0&&cntr<0x3fff)return true;if(!cns_.empty()){cntr=cns_.back();cns_.pop_back();}return false;}return k!=bool(c&1);}
uint16_t Dcs::xalu(int n){switch(n){case 0:case 1:return r.ax[n];case 2:return r.ar;case 3:return uint16_t(r.mr);case 4:return uint16_t(r.mr>>16);case 5:return uint16_t(int16_t(int8_t(r.mr>>32)));case 6:return uint16_t(r.sr);default:return uint16_t(r.sr>>16);}}
uint16_t Dcs::xsh(int n){return n<2?r.si:xalu(n);}
void Dcs::flags(bool z,bool n,bool v,bool c){astat=uint8_t((astat&~(AZ|AN|AC|(mstat&4?0:AV)))|(z?AZ:0)|(n?AN:0)|(v?AV:0)|(c?AC:0));}
void Dcs::compute(uint32_t op,bool toF){
	const int f=op>>13&31,yn=op>>11&3,xn=op>>8&7;if(!f)return;
	if(f<16){ const uint16_t x=xn<2?r.mx[xn]:xalu(xn),y=yn<2?r.my[yn]:yn==2?r.mf:0; const int sg=f<4?0:f&3; const int64_t xs=sg&2?int64_t(x):int64_t(int16_t(x)),ys=sg&1?int64_t(y):int64_t(int16_t(y)); int64_t p=xs*ys; if(!(mstat&16))p*=2;
		const int kind=f<4?f:(f>>2); int64_t v=kind==1?p:kind==2?r.mr+p:r.mr-p; if(f<4){const bool tie=(v&0xffff)==0x8000;v+=0x8000;if(tie)v&=~0x10000ll;} v=(v<<24)>>24;
		if(toF)r.mf=uint16_t(v>>16);else{r.mr=v;const int64_t top=v>>31;astat=uint8_t((astat&~MV)|(top!=0&&top!=-1?MV:0));} return; }
	const uint16_t x=xalu(xn),y=yn<2?r.ay[yn]:yn==2?r.af:0;const uint32_t c=astat&AC?1:0;uint32_t q=0;bool v=false,cy=false;
	auto add=[&](uint32_t a,uint32_t b,uint32_t k){q=a+b+k;v=(~(a^b)&(a^q))&0x8000;cy=q>>16;};
	switch(f){case 16:q=y;break;case 17:add(y,0,1);v=y==0x7fff;break;case 18:add(x,y,c);break;case 19:add(x,y,0);break;case 20:q=uint16_t(~y);break;case 21:q=uint16_t(-y);v=y==0x8000;cy=!y;break;case 22:add(x,uint16_t(~y),c);break;case 23:add(x,uint16_t(~y),1);break;
	case 24:add(y,0xffff,0);break;case 25:add(y,uint16_t(~x),1);break;case 26:add(y,uint16_t(~x),c);break;case 27:q=uint16_t(~x);break;case 28:q=x&y;break;case 29:q=x|y;break;case 30:q=x^y;break;default:q=x&0x8000?uint16_t(-x):x;v=x==0x8000;astat=uint8_t((astat&~AS)|(x&0x8000?AS:0));}
	q&=0xffff;flags(!q,q&0x8000,v,cy);if(toF)r.af=uint16_t(q);else r.ar=(mstat&8)&&v?(cy?0x8000:0x7fff):uint16_t(q);
}
void Dcs::shift(int f,int xn,int e){
	const uint16_t x=xsh(xn);uint32_t v=0;auto lead=[](uint16_t a){const uint16_t s=a&0x8000?uint16_t(~a):a;return s?std::countl_zero(s)-1:15;};
	auto lsh=[](uint32_t a,int n){return n>=32||n<=-32?0u:n>=0?a<<n:a>>-n;};auto ash=[](int32_t a,int n){return n>=32?0u:n>=0?uint32_t(a)<<n:uint32_t(a>>std::min(-n,31));};
	switch(f){
	case 0:case 1:v=lsh(uint32_t(x)<<16,e);break;case 2:case 3:v=lsh(x,e);break;case 4:case 5:v=ash(int32_t(uint32_t(x)<<16),e);break;case 6:case 7:v=ash(int16_t(x),e);break;
	case 8:case 9:if(e>0){const uint32_t a=uint32_t(x)<<15|(astat&AC?0x80000000u:0);v=ash(int32_t(a),-(e-1));}else v=lsh(uint32_t(x)<<16,-e);break;case 10:case 11:v=lsh(x,-e);break;
	case 12:case 13:if(f==13&&(astat&AV)){r.se=1;astat=uint8_t((astat&~SS)|(x&0x8000?0:SS));}else{r.se=int16_t(-lead(x));astat=uint8_t((astat&~SS)|(x&0x8000?SS:0));}return;
	case 14:if(r.se==-15){const uint16_t s=astat&SS?uint16_t(~x):x;r.se=int16_t(-15-std::countl_zero(s));}return;
	default:{const int n=-lead(x);if(n>r.sb)r.sb=int16_t(n);return;} }
	r.sr=f&1?r.sr|v:v;
}
void Dcs::take(int bit,int vec){pend_&=uint8_t(~(1<<bit));pcs_.push_back(pc);sts_.push_back(uint32_t(imask)<<16|uint32_t(mstat)<<8|astat);imask=icntl&16?uint8_t(imask&((1<<bit)-1)):0;pc=uint16_t(vec);idle_=false;}
void Dcs::interrupts(){
	if((imask&32)&&(icntl&4?pend_&32:line2_)){take(5,4);return;}const uint8_t p=pend_&imask;if(p&4)take(2,0x10);else if(p&2)take(1,0x14);else if(p&1)take(0,0x18);
}
void Dcs::step(){
	const uint32_t op=pr(pc);const uint16_t at=pc; if(trace_left>0){--trace_left;std::printf("%04x %06x ar %04x ay0 %04x i0 %04x i4 %04x se %d astat %02x imask %02x icntl %02x mstat %02x cntr %x\n",pc,op,r.ar,r.ay[0],I[0],I[4],r.se,astat,imask,icntl,mstat,cntr);}
	if(pc!=loop_)pc=(pc+1)&0x3fff;else if(cond(loopc_))pc=pcs_.empty()?0:pcs_.back();else{lpop();ppop();pc=(pc+1)&0x3fff;}
	const int h=op>>16,lo=op&15,d=op>>4&15;const int i2=op>>2&3,m2=op&3;
	if(h>=0xc0){static const int dd[4]={0,1,2,3},pd[4]={4,5,6,7};compute(op,false);const uint16_t a=dag(i2,m2,true);wr(0,dd[op>>18&3],dr(a));const uint32_t p=pr(dag(4+(op>>6&3),4+(op>>4&3),false));px=uint8_t(p);wr(0,pd[op>>20&3],uint16_t(p>>8));return;}
	switch(h>>4){
	case 0xa:dw(dag(i2,m2,true),uint16_t(op>>4));return;case 0xb:dw(dag(4+i2,4+m2,false),uint16_t(op>>4));return;
	case 0x9:dw(op>>4&0x3fff,rd(op>>18&3,lo));return;case 0x8:wr(op>>18&3,lo,dr(op>>4&0x3fff));return;
	case 0x6:case 0x7:{const bool g2=h&0x10;const bool z=op>>18&1;if(h&8){const uint16_t v=rd(0,d);compute(op,z);dw(g2?dag(4+i2,4+m2,false):dag(i2,m2,true),v);}else{compute(op,z);wr(0,d,dr(g2?dag(4+i2,4+m2,false):dag(i2,m2,true)));}return;}
	case 0x5:{const bool z=op>>18&1;if(h&8){const uint16_t v=rd(0,d);compute(op,z);pw(dag(4+i2,4+m2,false),uint32_t(v)<<8|px);}else{compute(op,z);const uint32_t p=pr(dag(4+i2,4+m2,false));px=uint8_t(p);wr(0,d,uint16_t(p>>8));}return;}
	case 0x4:wr(0,lo,uint16_t(op>>4));return;case 0x3:wr(op>>18&3,lo,op>>4&0x3fff);return;
	case 0x2:if(h&8){const uint16_t v=rd(0,lo);compute(op,op>>18&1);wr(0,d,v);}else if(cond(lo))compute(op,op>>18&1);return; }
	switch(h){
	case 0x00:return;case 0x02:if(op&0x8000)idle_=true;return;case 0x03:return;
	case 0x04:if(op&16)ppop();if(op&8)lpop();if((op&4)&&!cns_.empty()){cntr=cns_.back();cns_.pop_back();}if(op&2){if(op&1){if(!sts_.empty()){const uint32_t s=sts_.back();sts_.pop_back();imask=uint8_t(s>>16);setMstat(uint8_t(s>>8));astat=uint8_t(s);}}else sts_.push_back(uint32_t(imask)<<16|uint32_t(mstat)<<8|astat);}return;
	case 0x05:if(astat&MV)r.mr=r.mr<0?-0x80000000ll:0x7fffffffll;return;
	case 0x06:{const uint16_t x=xalu(op>>8&7),y=(op>>11&3)==1?r.ay[1]:(op>>11&3)==2?r.af:(op>>11&3)?0:r.ay[0];const bool q=(x^y)&0x8000;astat=uint8_t((astat&~AQ)|(q?AQ:0));r.af=uint16_t(y<<1|r.ay[0]>>15);r.ay[0]=uint16_t(r.ay[0]<<1|(q?1:0));return;}
	case 0x07:{const uint16_t x=xalu(op>>8&7);const uint16_t v=uint16_t(astat&AQ?r.af+x:r.af-x);const bool q=(x^v)&0x8000;astat=uint8_t((astat&~AQ)|(q?AQ:0));r.af=uint16_t(v<<1|r.ay[0]>>15);r.ay[0]=uint16_t(r.ay[0]<<1|(q?0:1));return;}
	case 0x09:{const int b=op&16?4:0;dag(b+i2,b+m2,false);return;}
	case 0x0a:if(cond(lo)){pc=ppop();if((op&16)&&!sts_.empty()){const uint32_t s=sts_.back();sts_.pop_back();imask=uint8_t(s>>16);setMstat(uint8_t(s>>8));astat=uint8_t(s);}}return;
	case 0x0b:if(cond(lo)){if(op&16)pcs_.push_back(pc);pc=I[4+(op>>6&3)];}return;
	case 0x0c:{uint8_t m=mstat;for(int b=0;b<6;b++){const int k=op>>(4+2*b)&3;if(k&2)m=uint8_t((m&~(1<<b))|((k&1)<<b));}setMstat(m);return;}
	case 0x0d:wr(op>>10&3,d,rd(op>>8&3,lo));return;
	case 0x0e:if(cond(lo))shift(op>>11&15,op>>8&7,r.se);return;case 0x0f:shift(op>>11&15,op>>8&7,int8_t(op));return;
	case 0x10:{const uint16_t v=rd(0,lo);shift(op>>11&15,op>>8&7,r.se);wr(0,d,v);return;}
	case 0x11:case 0x12:case 0x13:{const uint16_t v=rd(0,d);shift(op>>11&15,op>>8&7,r.se);const uint16_t a=h==0x12?dag(i2,m2,true):dag(4+i2,4+m2,false);if(op&0x8000){if(h==0x11)pw(a,uint32_t(v)<<8|px);else dw(a,v);}else if(h==0x11){const uint32_t p=pr(a);px=uint8_t(p);wr(0,d,uint16_t(p>>8));}else wr(0,d,dr(a));return;}
	case 0x14:case 0x15:case 0x16:case 0x17:pcs_.push_back(pc);loop_=op>>4&0x3fff;loopc_=uint8_t(lo);lps_.push_back(uint32_t(loop_)<<4|uint32_t(lo));return;
	case 0x18:case 0x19:case 0x1a:case 0x1b:if(cond(lo))pc=op>>4&0x3fff;return;
	case 0x1c:case 0x1d:case 0x1e:case 0x1f:if(cond(lo)){pcs_.push_back(pc);pc=op>>4&0x3fff;}return; }
	(void)at;++unknown_ops;
}
void Dcs::run_until(uint64_t now){
	const uint64_t samp=uint64_t(1e9/SampleRate);
	while(t_<now){
		if(!held_){
			interrupts();
			if(idle_){uint64_t w=now;if(dac_)w=std::min(w,bufNext_);w=std::min(w,nextSample_+samp);if(mstat&0x20)w=std::min(w,t_+Cyc);t_=std::max(w,t_+Cyc);}
			else{step();if(pc==0xffff)pc=0;t_+=Cyc;}
			if((mstat&0x20)&&++timerPre_>(ctl_[27]&0xff)){timerPre_=0;if(timerLeft_--<=0){timerLeft_=ctl_[29];pend_|=1;}}
			if(dac_&&t_>=bufNext_)half();
		}else t_=now;
		while(nextSample_<=t_){nextSample_+=samp;float v=0;if(fifoPos_<fifo_.size())v=float(fifo_[fifoPos_++])/32768.f;out.push_back(v);out.push_back(v);}
	}
}