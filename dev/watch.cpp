// watch <roms> <cmos> <frames> <addr hex>...: which instruction changes these RAM words? Build tms34010.cpp with -DRX_WATCH.
#include "play.hpp"
#include <map>
static std::vector<uint32_t> A; static std::vector<uint16_t> last; static std::map<std::pair<uint32_t,uint32_t>,int> who; static bool on=false;
void rx_step(Tms34010& c){ if(!on)return; for(size_t i=0;i<A.size();i++){ const uint16_t v=c.m_ram[(A[i]>>4)&0x1fffff]; if(v!=last[i]){ last[i]=v; who[{A[i],c.m_ppc}]++; } } }
int main(int c,char**v){ Player p(v[1],v[2]); for(int i=4;i<c;i++)A.push_back(uint32_t(strtoul(v[i],nullptr,16))); last.resize(A.size()); p.start(); on=true; for(int i=0;i<atoi(v[3]);i++){p.god();p.step();} for(auto&[k,n]:who)printf("%08x changed by pc %08x x%d\n",k.first,k.second,n); }