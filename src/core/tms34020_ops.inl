// The TMS34020 instructions Revolution X can meet on top of the 34010 set.
// Behaviour follows the TMS34020 User's Guide and MAME's core (BSD-3-Clause, Alex Pasadyn, Zsolt Vasvari, Aaron Giles).
uint32_t Tms34010::s_missing[65536>>4]{};
void Tms34010::missing020(uint16_t op){ s_missing[op>>4]++; COUNT_CYCLES(1); }
void Tms34010::op020(uint16_t op){
	const int d=op&15; const bool b=op&16; int32_t& rd=b?BREG(d):AREG(d); XY& rdxy=b?BREG_XY(d):AREG_XY(d); const int32_t rs=b?BREG(SRCREG(op)):AREG(SRCREG(op));
	const uint32_t hi=op&0xfe00;
	if((op&0xfc00)==0x3400){ int32_t k=PARAM_K(op); if(!k)k=32; const int32_t a=rd,r=int32_t(uint32_t(a)-uint32_t(k)); CLR_NCZV(); SET_NZCV_SUB(a,k,r); COUNT_CYCLES(1); return; }        // CMPK
	if(hi==0x7a00){ CLR_Z(); SET_Z_VAL(rs); rd=rs?std::countr_zero(uint32_t(rs)):0; COUNT_CYCLES(1); return; }                                                                            // RMO
	if(hi==0x7e00){ const uint32_t a=uint32_t(rs); const uint32_t v=RFIELD0(a); WFIELD0(a,uint32_t(rd)); rd=int32_t(v); CLR_NZV(); SET_NZ_VAL(rd); COUNT_CYCLES(5); return; }              // SWAPF
	switch(op&0xffe0){
	case 0x0c00: { const uint32_t a=uint32_t(PARAM_LONG()); rdxy.x=int16_t(rdxy.x+int16_t(a)); rdxy.y=int16_t(rdxy.y+int16_t(a>>16)); CLR_NCZV(); if(!rdxy.x)m_st|=STBIT_N; if(rdxy.y<0)m_st|=STBIT_C; if(!rdxy.y)m_st|=STBIT_Z; if(rdxy.x<0)m_st|=STBIT_V; COUNT_CYCLES(1); return; }   // ADDXYI
	case 0x0280: { uint32_t v=uint32_t(rd); const int n=1<<m_pixelshift; if(n<32){ v&=(1u<<n)-1; for(int s=n;s<32;s*=2)v|=v<<s; } rd=int32_t(v); COUNT_CYCLES(n<32?8-m_pixelshift:2); return; }     // RPIX
	case 0x02a0: { const uint16_t o=IOREG(REG_PSIZE); io_register_w(REG_PSIZE,uint16_t(rd)); rd=o; COUNT_CYCLES(2); return; }                                                               // EXGPS
	case 0x02c0: rd=IOREG(REG_PSIZE); COUNT_CYCLES(1); return;                                                                                                                              // GETPS
	case 0x0a80: { const uint32_t v=uint32_t(int32_t(rdxy.y)*DPTCH())+uint32_t(int32_t(rdxy.x)<<m_pixelshift)+uint32_t(OFFSET()); rd=int32_t(v); const int bits=std::popcount(uint32_t(DPTCH())); COUNT_CYCLES(bits==1?2:bits==2?3:14); return; }   // CVDXYL
	}
	switch(op){
	case 0x0040: m_icount=0; if(!(IOREG(REG_INTPEND)&IOREG(REG_INTENB)))m_pc-=16; return;                                                                                                    // IDLE
	case 0x0080: COUNT_CYCLES(1); return;                                                                                                                                                   // MWAIT
	case 0x0251: m_convsp=uint32_t(SPTCH()); COUNT_CYCLES(4); return;                                                                                                                       // SETCSP
	case 0x0273: m_convdp=uint32_t(DPTCH()); COUNT_CYCLES(4); return;                                                                                                                       // SETCDP
	case 0x00f0: case 0x00f1: case 0x00f2: case 0x00f3: {                                                                                                                                   // BLMOVE: interruptible, so progress stays in B0, B2 and B7
		uint32_t s=uint32_t(BREG(0)),t=uint32_t(BREG(2)),n=uint32_t(BREG(7));
		while(n>=16&&m_icount>0){ if(!((s|t)&15))TMS34010_WRMEM_WORD(t,TMS34010_RDMEM_WORD(s)); else (this->*s_wfield_functions[16])(t,(this->*s_rfield_functions[16])(s)); s+=16;t+=16;n-=16;COUNT_CYCLES(2); }
		if(n&&n<16&&m_icount>0){ (this->*s_wfield_functions[n])(t,(this->*s_rfield_functions[n])(s)); s+=n;t+=n;n=0;COUNT_CYCLES(2); }
		BREG(0)=int32_t(s);BREG(2)=int32_t(t);BREG(7)=int32_t(n); if(n)m_pc-=16; return; }
	case 0x08f2: {                                                                                                                                                                          // CLIP
		XY& p=DADDR_XY(); XY& z=DYDX_XY(); const XY a=WSTART_XY(),e=WEND_XY(); m_st&=~(STBIT_Z|STBIT_V); COUNT_CYCLES(3);
		const int x0=std::max<int>(p.x,a.x),y0=std::max<int>(p.y,a.y),x1=std::min<int>(p.x+z.x-1,e.x),y1=std::min<int>(p.y+z.y-1,e.y);
		if(x0>x1||y0>y1){m_st|=STBIT_Z|STBIT_V;return;}
		if(x0!=p.x||y0!=p.y||x1!=p.x+z.x-1||y1!=p.y+z.y-1)m_st|=STBIT_V; p.x=int16_t(x0);p.y=int16_t(y0);z.x=int16_t(x1-x0+1);z.y=int16_t(y1-y0+1); return; }
	}
	missing020(op);
}
const Tms34010::Table020 Tms34010::s_table020;
Tms34010::Table020::Table020(){
	for(int i=0;i<4096;i++) f[i]=s_opcode_table[i];
	for(int i=0;i<4096;i++) if(const int k=is_020(uint16_t(i<<4))) f[i]=k==1?&Tms34010::op020:&Tms34010::missing020;
}
