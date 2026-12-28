// Widescreen.hpp - what the game may draw beyond its 400-pixel playfield, and how that maps to the window.
//
// How the game culls: before building the blitter list the engine compares every object with a clip window in RAM
// (ClipX0/ClipX1, normally 0..399). Objects outside are skipped but keep running, so widening that window reveals
// enemies and scenery that already exist. No spawn or despawn logic is touched. When the window holds other values
// the game uses it for something else; it is then left alone.
#pragma once
#include "EngineConfig.hpp"
#include "MemoryBridge.hpp"
namespace rx {
inline constexpr double PixelAspect = (4.0/3.0)/(400.0/254.0);            // non-square tube pixels -> exact 4:3
[[nodiscard]] constexpr int ExtraColumns(AspectMode a) {                    // game pixels added per side
	switch(a){ case AspectMode::Wide16x9: return 68; case AspectMode::Ultra21x9: return 152; default: return 0; }
}
// Columns per side in which the guns may aim. The gun reading only spans the playfield, but the program's hit test
// compares signed 16-bit coordinates, so an aim point outside 0..399 hits whatever really is there.
[[nodiscard]] constexpr int AimColumns(const GraphicsConfig& g) { return g.edgeAim?ExtraColumns(g.aspect):0; }
class CullingHook {
public:
	// Called every tick before the game builds its next frame. margin = columns per side.
	void Apply(MemoryBridge& m,int margin) {
		auto x0=m.Read<int16_t>(map::ClipX0), x1=m.Read<int16_t>(map::ClipX1); if(!x0||!x1) return; constexpr int R=map::PlayfieldW-1;
		const bool original = *x0==0 && *x1==R, ours = applied_>0 && *x0==-applied_ && *x1==R+applied_;
		if((!original && !ours) || (ours && margin==applied_)) return;
		(void)m.Write<int16_t>(map::ClipX0,int16_t(-margin)); (void)m.Write<int16_t>(map::ClipX1,int16_t(R+margin)); applied_=margin;
	}
private: int applied_=0;
};
// Orthographic projection (scale + offset, the only non-trivial terms) from game pixels to clip space.
struct Projection { float sx,ox,sy,oy; };
[[nodiscard]] constexpr Projection MakeProjection(int margin) {
	const float w=float(map::PlayfieldW+2*margin), h=float(map::PlayfieldH); return { 2.0f/w, -1.0f+2.0f*float(margin)/w, -2.0f/h, 1.0f };
}
static_assert(MakeProjection(0).ox==-1.0f);
} // namespace rx