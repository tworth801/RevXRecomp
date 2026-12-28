// dump <roms> <cmos> <frames> <out>: writes work RAM after some play; prints where it matches the ROM and who writes the blitter.
#include "play.hpp"
#include <map>
#include <unordered_map>
int main(int c,char**v){ Player p(v[1],v[2]); auto&m=*p.m; p.start(); std::map<std::pair<uint32_t,int>,int> who; const int N=atoi(v[3]);
	m.dma_trace=[&](int r){ who[{m.cpu.m_ppc,r}]++; }; for(int i=0;i<N;i++)p.step();
	if(FILE*f=fopen(v[4],"wb")){fwrite(m.ram.data(),2,m.ram.size(),f);fclose(f);}
	for(auto&[k,n]:who)printf("dma reg %d from pc %08x x%d\n",k.second,k.first,n);
	// longest runs of RAM that equal the ROM at a constant distance
	std::unordered_multimap<uint64_t,uint32_t> ix; auto key=[](const uint16_t*q){return uint64_t(q[0])|uint64_t(q[1])<<16|uint64_t(q[2])<<32|uint64_t(q[3])<<48;}; for(uint32_t i=0;i+4<m.rom.size();i+=16){const uint64_t k=key(&m.rom[i]);if(k&&k!=~0ull)ix.emplace(k,i);}
	for(uint32_t r=0;r+4<m.ram.size();){ uint32_t best=0,at=0; auto[a,b]=ix.equal_range(key(&m.ram[r])); int t=0; for(auto it=a;it!=b&&t<50;++it,++t){ uint32_t n=0;while(r+n<m.ram.size()&&it->second+n<m.rom.size()&&m.ram[r+n]==m.rom[it->second+n])n++; if(n>best){best=n;at=it->second;} } if(best>256){ printf("ram %08x..%08x = rom %08x (%u words)\n",0x20000000+(r<<4),0x20000000+((r+best)<<4),0xff000000u+(at<<4),best); r+=best; } else r++; }
}