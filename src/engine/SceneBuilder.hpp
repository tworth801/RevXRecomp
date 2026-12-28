// SceneBuilder - turns two consecutive game frames into sub-pixel sprite instances.
#pragma once
#include "EngineConfig.hpp"
#include "SpriteStore.hpp"
#include "Widescreen.hpp"
#include "xunit.hpp"
#include <array>
#include <memory>
#include <span>
#include <vector>
namespace rx {
struct SpriteInstance {              // 64 bytes, mirrors struct Sprite in Sprites.hlsl
	float x,y,w,h; uint32_t at; int32_t pitch; uint32_t pal; uint32_t cmd;   // at: first pixel in the sprite store; cmd: bits 0-5 blitter command, bits 16-23 colour
	int32_t hd; float uvw,uvh,uvx; float srcW,srcH; float clipT,clipB;       // srcW/srcH: size in the picture; clipT/clipB: visible rows, inclusive
};
static_assert(sizeof(SpriteInstance)==64);
using FramePtr=std::shared_ptr<const Frame>;
class SceneBuilder {
public:
	explicit SceneBuilder(std::vector<uint8_t> gfx):store(std::move(gfx)) {}
	void Push(FramePtr f);                                                   // new simulation tick
	std::span<const SpriteInstance> Build(float alpha,const GraphicsConfig& g);  // any number of times per tick
	[[nodiscard]] const Blit& Source(size_t i) const { return cur_->blits[src_[i]]; }   // the blit behind instance i
	[[nodiscard]] bool Cockpit() const { return cockpit_>0; }                 // the window frame of the helicopter is on screen
	[[nodiscard]] bool HudPanels() const { return panels_>0; }                // life bars are on screen, so the top rows hold the three status panels
	// Per row: the pen the hardware erased the background to (sky, ground), or NoPen where the picture has no such colour.
	static constexpr uint32_t NoPen=0; [[nodiscard]] const std::array<uint32_t,256>& RowPens() const { return rows_; }
	const Frame* Current() const { return cur_.get(); }
	static constexpr float Lerp(float a,float b,float t){ return a+(b-a)*t; }
	SpriteStore store;
private:
	FramePtr prev_,cur_; std::vector<int> match_; std::array<uint32_t,256> rows_{}; int cockpit_=0,panels_=0; std::vector<SpriteInstance> out_; std::vector<uint32_t> src_;
	void Match(); void FindRowPens();
};
}