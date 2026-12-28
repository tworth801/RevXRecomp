// Dispatcher for the generated program. Anything not covered statically falls back to the interpreter.
#include "recomp_ops.hpp"
#include "xunit.hpp"
#include <cstring>
#include <memory>
extern const RecompEntry recomp_entries[]; extern const unsigned recomp_entry_count;
extern const bool recomp_available=true;
uint64_t recomp_fallback_ops=0; void (*recomp_miss)(uint32_t)=nullptr;   // tests: which addresses are not covered
static constexpr uint32_t Base=0x20800000u,Size=0x7df000u;                 // the game's own copy of its program in RAM
void recomp_run(Tms34010& c){
	static const std::unique_ptr<RecompFn[]> tab=[]{auto t=std::make_unique<RecompFn[]>(Size>>4);for(unsigned i=0;i<recomp_entry_count;i++)t[(recomp_entries[i].pc-Base)>>4]=recomp_entries[i].fn;return t;}();
	RC& r=static_cast<RC&>(c); r.m_executing=1; r.check_interrupt();
	// Compiled code may only run while the copy in RAM equals the ROM it was made from.
	XUnit& x=*r.m_bus; if(!x.program_ok&&r.m_pc-Base<Size) x.program_ok=!memcmp(&x.ram[(Base&0xffffff)>>4],&x.rom[0x80000],Size>>3);
	do{ RecompFn f = x.program_ok&&r.m_pc-Base<Size ? tab[(r.m_pc-Base)>>4] : nullptr;
		if(f) f(r); else { if(Tms34010::is_hook(r.m_pc)&&r.code_hook())continue; ++recomp_fallback_ops; if(recomp_miss)recomp_miss(r.m_pc); r.m_ppc=r.m_pc; uint16_t op=r.Tms34010::ROPCODE(); r.execute_op(op); }
	}while(r.m_icount>0);
	r.m_executing=0;
}