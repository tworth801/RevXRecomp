#include "SceneBuilder.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
namespace rx {
static bool IsCockpit(const Blit& b){ return b.xstep==0x100&&std::ranges::find(map::CockpitGfx,b.gfx)!=map::CockpitGfx.end(); }
static bool IsCrosshair(const Blit& b){ return b.xstep==0x100&&std::ranges::find(map::CrosshairGfx,b.gfx)!=map::CrosshairGfx.end(); }
static bool IsLifeBar(const Blit& b){ return b.y==240&&b.h==9&&b.gfx>=map::LifeBarGfx&&b.gfx<map::LifeBarGfx+131*8; }
// Life bar, the word HIT, and everything drawn in the status rows (panel flashes, digits): scenery is clipped below row 32.
static bool IsHud(const Blit& b){ return IsLifeBar(b)||(b.gfx==map::HitGfx&&b.y==221)||(b.clipT<32&&b.top()+b.outH()<=map::PanelRows); }

void SceneBuilder::Push(FramePtr f){ prev_=std::move(cur_); cur_=std::move(f); Match(); FindRowPens(); cockpit_=std::ranges::any_of(cur_->blits,IsCockpit)?3:std::max(0,cockpit_-1); panels_=std::ranges::any_of(cur_->blits,IsLifeBar)?3:std::max(0,panels_-1); }

// Sky and ground are not pictures: the hardware erases every row of the page to one pen. The extra columns have to show
// that pen as well. Rows covered by pictures take the pen of the nearest row; rows with real artwork in the background
// (title screens) have none and stay black.
void SceneBuilder::FindRowPens(){
	rows_.fill(NoPen); constexpr uint32_t Unknown=~0u; const int H=std::min(cur_->height,256); int seen=0,mixed=0;
	for(int y=32;y<H;y++){ const uint32_t* r=&cur_->layer[size_t(y*Frame::MaxW)]; uint32_t pen=Unknown; int n=0,k=0;
		for(int x=0;x<map::PlayfieldW;x++) if(r[x]&Frame::LayerBelow){ if(!n) pen=r[x]&0x7fff; n++; k+=(r[x]&0x7fff)==pen; }
		if(n<4) rows_[size_t(y)]=Unknown; else if(k*100>=n*95){ rows_[size_t(y)]=pen|Frame::LayerBelow; seen++; } else mixed++; }
	if(mixed>seen+8) { rows_.fill(NoPen); return; }
	uint32_t last=Unknown; for(int y=32;y<H;y++){ auto& v=rows_[size_t(y)]; if(v==Unknown) v=last; else last=v; }
	last=NoPen; for(int y=H-1;y>=32;y--){ auto& v=rows_[size_t(y)]; if(v==Unknown) v=last; else last=v; }
}

// The blitter list carries no object identity, so blits are paired: same palette, then same image
// (or nearly the same size for animation steps), nearest position, each previous blit used once.
void SceneBuilder::Match(){
	match_.assign(cur_->blits.size(),-1); if(!prev_||cur_->number!=prev_->number+1) return;
	const auto &A=prev_->blits,&B=cur_->blits; auto key=[](const Blit& b){return uint32_t(b.pal)<<8|(b.cmd&63);}; std::unordered_multimap<uint32_t,int> byPal; byPal.reserve(A.size());
	for(int i=0;i<int(A.size());i++) byPal.emplace(key(A[size_t(i)]),i);
	std::vector<char> used(A.size());
	for(int pass=0;pass<2;pass++) for(size_t i=0;i<B.size();i++){ if(match_[i]>=0) continue; const Blit&b=B[i]; int best=-1; float bd=pass?16.f*16.f:48.f*48.f; const int bw=b.outW(),bh=b.outH();
		auto [lo,hi]=byPal.equal_range(key(b));
		for(auto it=lo;it!=hi;++it){ const Blit&a=A[size_t(it->second)]; if(used[size_t(it->second)]) continue; const int aw=a.outW(),ah=a.outH();
			if(pass==0){ if(a.gfx!=b.gfx||a.w!=b.w||a.h!=b.h) continue; } if(std::abs(aw-bw)*8>bw+16||std::abs(ah-bh)*8>bh+16) continue;
			const float dx=float(b.left()-a.left())+float(bw-aw)/2,dy=float(b.top()-a.top())+float(bh-ah)/2,d=dx*dx+dy*dy+std::abs(float(it->second)-float(i))*0.01f; if(d<bd){bd=d;best=it->second;} }
		if(best>=0){match_[i]=best;used[size_t(best)]=1;} }
}
std::span<const SpriteInstance> SceneBuilder::Build(float alpha,const GraphicsConfig& g){
	const int margin=ExtraColumns(g.aspect); const bool hide=g.crosshair!=Crosshair::GameSprite, hud=margin&&g.hudEdges&&panels_>0, fill=margin&&g.edgeFill; const float mf=float(margin);
	for(int attempt=0;attempt<2;attempt++){ out_.clear(); src_.clear(); if(!cur_) return out_; const auto& B=cur_->blits; const int gen=store.generation;
		for(size_t i=0;i<B.size();i++){ const Blit&b=B[i]; if(hide&&IsCrosshair(b)) continue;
			float x=float(b.left()),y=float(b.top()),w=float(b.outW()),h=float(b.outH());
			if(g.interpolation&&match_[i]>=0){ const Blit&a=prev_->blits[size_t(match_[i])]; x=Lerp(float(a.left()),x,alpha);y=Lerp(float(a.top()),y,alpha); if(a.srcW()==b.srcW()&&a.h==b.h){w=Lerp(float(a.outW()),w,alpha);h=Lerp(float(a.outH()),h,alpha);} }
			if(x+w<=-mf||x>=float(map::PlayfieldW)+mf||y+h<=0||y>=float(map::PlayfieldH)) continue;
			if(hud&&IsHud(b)) x+=b.left()<map::Panel2-4?-mf:b.left()>=map::Panel3-4?mf:0; else if(fill&&IsCockpit(b)) x+=b.cmd&0x10?mf:-mf;
			out_.push_back({x,y,w,h,store.Get(b)+b.skipL,b.w,b.pal,(b.cmd&63u)|uint32_t(b.color)<<16,-1,float(b.w),float(b.h),float(b.skipL),float(b.srcW()),float(b.h),float(b.clipT),float(b.clipB)}); src_.push_back(uint32_t(i)); }
		if(gen==store.generation) break; }                                   // the store was full and started again: earlier offsets are gone
	return out_;
}
}