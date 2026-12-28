// SpriteStore.hpp - unpacks the blitter's pictures (1 to 8 bits per pixel, optional row skipping) to one byte per pixel.
//
// The renderer cannot step through packed rows of varying length, so every picture is unpacked once, kept in one big
// buffer and copied to the graphics card. A picture is known by its address, size and format.
#pragma once
#include "xunit.hpp"
#include <span>
#include <unordered_map>
namespace rx {
class SpriteStore {
public:
	static constexpr uint32_t Size=64u<<20;
	explicit SpriteStore(std::vector<uint8_t> gfx):gfx_(std::move(gfx)),px_(Size) {}
	// Offset of the unpacked picture (row length = b.w). Fills need no picture.
	uint32_t Get(const Blit& b) {
		if((b.cmd&15)==12||!b.w||!b.h) return 0;
		const uint64_t key=uint64_t(b.gfx)<<28|uint64_t(b.w&1023)<<18|uint64_t(b.h&1023)<<8|uint64_t(b.cmd>>7&0xff); if(auto i=map_.find(key);i!=map_.end()) return i->second;
		const uint32_t n=(uint32_t(b.w)*b.h+3)&~3u; if(used_+n>Size){ map_.clear(); used_=4; dirtyLo_=0; dirtyHi_=0; ++generation; }
		const uint32_t at=used_; used_+=n; Unpack(b,&px_[at]); if(dirtyLo_==dirtyHi_) dirtyLo_=at; dirtyHi_=used_; map_.emplace(key,at); return at;
	}
	void Unpack(const Blit& b,uint8_t* d) const {
		const uint32_t bpp=uint32_t(b.bpp()),mask=(1u<<bpp)-1; const int w=b.w; uint32_t o=b.gfx;
		for(int y=0;y<b.h;y++,d+=w){ int pre=0,post=0; if(b.cmd&0x80){const uint32_t v=Bits(o,255);o+=8;pre=int(v&15)<<(b.cmd>>8&3);post=int(v>>4)<<(b.cmd>>10&3);}
			const int e=std::max(pre,w-post); for(int x=0;x<w;x++) if(x>=pre&&x<e){d[x]=uint8_t(Bits(o,mask));o+=bpp;}else d[x]=0; }
	}
	[[nodiscard]] const uint8_t* Pixels(uint32_t at=0) const { return &px_[at]; }
	[[nodiscard]] std::span<const uint8_t> Dirty(uint32_t& at) { at=dirtyLo_; const uint32_t n=dirtyHi_-dirtyLo_; dirtyLo_=dirtyHi_; return {&px_[at],n}; }   // new since the last call
	int generation=0;                                                    // changes when the buffer was full and started again
private:
	uint32_t Bits(uint32_t o,uint32_t m) const { const uint32_t y=(o>>3)&0xffffff; return ((gfx_[y]|uint32_t(gfx_[y+1])<<8)>>(o&7))&m; }
	std::vector<uint8_t> gfx_,px_; std::unordered_map<uint64_t,uint32_t> map_; uint32_t used_=4,dirtyLo_=0,dirtyHi_=0;
};
// Software version of the display list renderer, for tests: pens like Frame::pix. margin = extra columns per side.
inline std::vector<uint16_t> Compose(const Frame& f,SpriteStore& s,int margin=0) {
	const int W=f.width+2*margin; std::vector<uint16_t> c(size_t(W*Frame::MaxH));
	auto layer=[&](uint32_t bit){ for(int y=0;y<f.height;y++)for(int x=0;x<f.width;x++){const uint32_t v=f.layer[size_t(y*Frame::MaxW+x)];if(v&bit)c[size_t(y*W+x+margin)]=uint16_t(v&0x7fff);} };
	layer(Frame::LayerBelow);
	for(const Blit& b:f.blits){ const uint8_t* p=s.Pixels(s.Get(b)); const int n=b.outW(),m=b.outH(),zero=b.cmd&4?2:b.cmd&1,solid=b.cmd&8?2:(b.cmd>>1)&1; const uint16_t cv=b.pal|b.color;
		for(int j=0;j<m;j++){ const int ty=b.cmd&0x20?b.y-j:b.y+j; if(ty<std::max<int>(b.clipT,0)||ty>b.clipB||ty>=f.height)continue; const uint8_t* r=p+size_t((j*b.ystep)>>8)*b.w;
			for(int k=0;k<n;k++){ const int tx=(b.cmd&0x10?b.x-k:b.x+k)+margin; if(tx<0||tx>=W)continue; const int v=(b.cmd&15)==12?1:r[b.skipL+((k*b.xstep)>>8)]; const int q=v?solid:zero; if(q)c[size_t(ty*W+tx)]=q==2?cv:uint16_t(b.pal|v); } } }
	layer(Frame::LayerAbove); return c;
}
} // namespace rx