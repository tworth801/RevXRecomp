// Renderer - Direct3D 12, flip model, tearing/VRR, scRGB and HDR10.
#pragma once
#include "SceneBuilder.hpp"
#include <array>
#include <filesystem>
#include <memory>
#include <string>
namespace rx {
struct CrosshairState { float x=0.5f,y=0.5f; bool visible=false; float muzzle=0; };
struct RenderInput { const Frame* frame; std::span<const SpriteInstance> sprites; const GraphicsConfig* gfx; SpriteStore* store; const std::array<uint32_t,256>* rowPens; std::array<CrosshairState,3> cross; float flashGain=1; float time=0; bool hudEdges=false,cockpit=false; };
struct ViewRect { float x,y,w,h; };
[[nodiscard]] ViewRect ComputeView(int outW,int outH,const GraphicsConfig& g);

class Renderer {
public:
	Renderer(void* hwnd,int w,int h,std::filesystem::path base,std::filesystem::path data);   // base: next to the program; data: what the game writes
	~Renderer();
	void Resize(int w,int h);
	void BeginUi();                                    // starts the ImGui frame for this back end
	void Render(const RenderInput& in);
	bool ReloadShaders(std::string& log);              // compiles shaders/*.hlsl with dxcompiler.dll when present
	void ResolveHd(SpriteInstance& s,const Blit& b);   // fills s.hd/uv* when hd/<address>_<width>x<height>.dds exists
	int  ExportSprites(const Frame& f,SpriteStore& s);                // writes the current sprites as DDS templates
	bool Screenshot(const std::filesystem::path& bmp);
	[[nodiscard]] bool HdrAvailable() const; [[nodiscard]] bool TearingAvailable() const; [[nodiscard]] int HdCount() const; [[nodiscard]] const std::string& AdapterName() const;
private:
	struct Impl; std::unique_ptr<Impl> d;
};
}
