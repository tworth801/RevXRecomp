// EngineConfig.hpp - every visual option and cheat, with JSON persistence and presets.
#pragma once
#include "lang.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <string>

namespace rx {

enum class Preset      { Purist1994, UltraModern };
enum class AspectMode  { Arcade4x3, Wide16x9, Ultra21x9 };
enum class SpriteFilter{ Nearest, SharpBilinear, Bicubic };
enum class HdrMode     { Off, ScRgb, Hdr10 };
enum class FlashMode   { Original, Reduced, MuzzleOnly };
enum class Crosshair   { GameSprite, Cross, Dot, Circle, Hidden };

NLOHMANN_JSON_SERIALIZE_ENUM(AspectMode,  {{AspectMode::Arcade4x3,"4:3"},{AspectMode::Wide16x9,"16:9"},{AspectMode::Ultra21x9,"21:9"}})
NLOHMANN_JSON_SERIALIZE_ENUM(SpriteFilter,{{SpriteFilter::Nearest,"nearest"},{SpriteFilter::SharpBilinear,"sharp"},{SpriteFilter::Bicubic,"bicubic"}})
NLOHMANN_JSON_SERIALIZE_ENUM(HdrMode,     {{HdrMode::Off,"off"},{HdrMode::ScRgb,"scrgb"},{HdrMode::Hdr10,"hdr10"}})
NLOHMANN_JSON_SERIALIZE_ENUM(FlashMode,   {{FlashMode::Original,"original"},{FlashMode::Reduced,"reduced"},{FlashMode::MuzzleOnly,"muzzle"}})
NLOHMANN_JSON_SERIALIZE_ENUM(Crosshair,   {{Crosshair::GameSprite,"game"},{Crosshair::Cross,"cross"},{Crosshair::Dot,"dot"},{Crosshair::Circle,"circle"},{Crosshair::Hidden,"hidden"}})

struct GraphicsConfig {
	// --- motion / presentation
	bool  interpolation   = true;     // sub-tick sprite interpolation above 54.7 Hz
	bool  vsync           = false;    // off = ALLOW_TEARING / VRR
	int   fpsLimit        = 0;        // 0 = unlimited
	// --- picture geometry
	AspectMode aspect     = AspectMode::Wide16x9;
	bool  edgeFill        = true;     // widescreen: sky, ground and the helicopter window run on to the edges of the screen
	bool  hudEdges        = true;     // widescreen: life bars and score panels at the edges of the screen
	bool  edgeAim         = true;     // widescreen: aim and hit in the extra columns too (slightly easier game)
	bool  integerScaling  = false;
	bool  bezel           = false;
	// --- sprites
	SpriteFilter filter   = SpriteFilter::Bicubic;
	float renderScale     = 1.0f;     // internal resolution relative to the window
	bool  hdSprites       = true;     // use replacements from the hd/ folder when present
	// --- post-processing
	bool  deband          = true;   float debandStrength = 0.5f;
	bool  grading         = true;   float saturation = 1.08f, contrast = 1.04f, gamma = 1.0f;
	bool  bloom           = true;   float bloomStrength = 0.25f;
	HdrMode hdr           = HdrMode::Off; float hdrBoost = 0.6f, paperWhite = 200.0f, peakNits = 800.0f;
	bool  crt             = false;  float scanlines = 0.45f, mask = 0.3f, curvature = 0.12f, mirrorGlass = 0.0f;
	// --- light gun / comfort
	Crosshair crosshair   = Crosshair::Cross; float crosshairSize = 1.0f;
	FlashMode flash       = FlashMode::Reduced;

	[[nodiscard]] static constexpr GraphicsConfig Make(Preset p) {
		GraphicsConfig g{};
		if (p == Preset::Purist1994) {
			g.interpolation=false; g.aspect=AspectMode::Arcade4x3; g.edgeFill=false; g.edgeAim=false; g.hudEdges=false; g.filter=SpriteFilter::Nearest; g.hdSprites=false;
			g.deband=g.grading=g.bloom=g.crt=g.bezel=false; g.hdr=HdrMode::Off; g.crosshair=Crosshair::GameSprite; g.flash=FlashMode::Original;
		}
		return g;
	}
	// The display list path is only needed once something deviates from the original picture.
	[[nodiscard]] constexpr bool NeedsSpritePath() const {
		return interpolation || aspect!=AspectMode::Arcade4x3 || filter!=SpriteFilter::Nearest || hdSprites || crosshair!=Crosshair::GameSprite;
	}
	void Sanitize() {
		renderScale=std::clamp(renderScale,0.5f,2.0f); fpsLimit=std::clamp(fpsLimit,0,1000); debandStrength=std::clamp(debandStrength,0.f,1.f);
		saturation=std::clamp(saturation,0.f,2.f); contrast=std::clamp(contrast,0.5f,2.f); gamma=std::clamp(gamma,0.5f,2.f); bloomStrength=std::clamp(bloomStrength,0.f,1.5f);
		hdrBoost=std::clamp(hdrBoost,0.f,1.f); paperWhite=std::clamp(paperWhite,80.f,500.f); peakNits=std::clamp(peakNits,paperWhite,4000.f);
		scanlines=std::clamp(scanlines,0.f,1.f); mask=std::clamp(mask,0.f,1.f); curvature=std::clamp(curvature,0.f,0.5f); mirrorGlass=std::clamp(mirrorGlass,0.f,1.f); crosshairSize=std::clamp(crosshairSize,0.3f,3.f);
	}
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(GraphicsConfig, interpolation,vsync,fpsLimit,aspect,edgeFill,edgeAim,hudEdges,integerScaling,bezel,filter,renderScale,hdSprites,
	deband,debandStrength,grading,saturation,contrast,gamma,bloom,bloomStrength,hdr,hdrBoost,paperWhite,peakNits,crt,scanlines,mask,curvature,mirrorGlass,crosshair,crosshairSize,flash)

struct PlayerCheats { bool energy=false, gunPower=false, cds=false; };
struct CheatState {
	std::array<PlayerCheats,3> player{};
	bool credits=false;               // never fewer than nine; credits live in battery-backed CMOS, not in work RAM
	int  startArea=1;                 // 1..6, used by the next game start
	[[nodiscard]] bool AnyActive() const { return credits||startArea!=1||std::ranges::any_of(player,[](auto&p){return p.energy||p.gunPower||p.cds;}); }
};

// Controller actions and their default buttons. Bit n = SDL gamepad button n; bits 26 and 27 are the left and right trigger.
enum PadAction { PadFire, PadBomb, PadStart, PadCoin, PadMenu, PadActions };
inline constexpr std::array<uint32_t,PadActions> DefaultBinds{ 1u<<27|1u<<0, 1u<<26|1u<<1|1u<<2, 1u<<6, 1u<<4, 1u<<3 };
// A mounted arcade gun: an analog joystick whose axes give the place on the screen. Empty guid = no gun for this player.
enum GunAction { GunFire, GunBomb, GunStart, GunCoin, GunActions };
struct GunMap {
	std::string guid,path,name;       // kind of device, USB port, name to show
	int axisX=0,axisY=1;
	std::array<int,4> range{-32768,32767,-32768,32767};       // axis values at the left, right, top and bottom of the window; left > right = reversed
	std::array<int,GunActions> buttons{0,1,2,3};              // -1 = none
	[[nodiscard]] bool On() const { return !guid.empty(); }
	void Bind(int action,int b) { const int old=buttons[size_t(action)]; for(auto& q:buttons) if(q==b) q=old; buttons[size_t(action)]=b; }   // a button in use swaps places
	void Sanitize() { axisX=std::clamp(axisX,0,63); axisY=std::clamp(axisY,0,63); for(auto& r:range) r=std::clamp(r,-200000,200000); for(auto& b:buttons) b=std::clamp(b,-1,255); }
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(GunMap, guid, path, name, axisX, axisY, range, buttons)
struct InputConfig {
	std::array<GunMap,3> guns{}; bool recoilOut=false; int recoilPulse=1;      // recoil signals on TCP port 8000; one shot = 1..3 game ticks
	bool moreMice=false; float volume=0.8f; bool mute=false; bool fullscreen=false;
	int  padPlayer=0;                 // who the first controller plays: 0 = player 1 (together with the mouse), 1 = player 2, 2 = player 3
	int  padSpeed=5;                  // 1..10
	float deadZone=0.15f; bool rumble=true;
	std::array<uint32_t,PadActions> binds=DefaultBinds;
	// Gives an action one button. An action that loses its last button that way gets the old ones in return.
	void Bind(int action,uint32_t bit) {
		const uint32_t old=binds[size_t(action)];
		for(auto& b:binds) if(&b!=&binds[size_t(action)] && (b&bit)) { b&=~bit; if(!b) b=old&~bit; }
		binds[size_t(action)]=bit;
	}
	void Sanitize() {
		volume=std::clamp(volume,0.f,1.f); padPlayer=std::clamp(padPlayer,0,2); padSpeed=std::clamp(padSpeed,1,10); deadZone=std::clamp(deadZone,0.f,0.5f);
		for(auto& g:guns) g.Sanitize(); recoilPulse=std::clamp(recoilPulse,1,3);
		for(auto& b:binds) if(!(b&=0x0fffffffu)) { binds=DefaultBinds; break; }
	}
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(InputConfig, moreMice, volume, mute, fullscreen, padPlayer, padSpeed, deadZone, rumble, binds, guns, recoilOut, recoilPulse)

struct GameConfig { bool freePlay=true; bool skipTest=true; bool dutch=false; bool pauseInMenu=true; };
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(GameConfig, freePlay, skipTest, dutch, pauseInMenu)

struct Config {
	GraphicsConfig gfx{}; InputConfig input{}; GameConfig game{};
	// Cheats are deliberately not persisted: every session starts clean.
	static std::expected<Config,std::string> Load(const std::filesystem::path& p) {
		std::ifstream f(p); if(!f) return Config{};
		try { auto j=nlohmann::json::parse(f); Config c; c.gfx=j.value("graphics",GraphicsConfig{}); c.input=j.value("input",InputConfig{}); c.game=j.value("game",GameConfig{}); c.gfx.Sanitize(); c.input.Sanitize(); return c; }
		catch(const std::exception& e) { return std::unexpected(std::string(e.what())); }
	}
	std::expected<void,std::string> Save(const std::filesystem::path& p) const {
		auto tmp=p; tmp+=".tmp";
		{ std::ofstream f(tmp); if(!f) return std::unexpected(tr("cannot write: ","kan niet schrijven: ")+p.string()); nlohmann::json j{{"graphics",gfx},{"input",input},{"game",game}}; for(auto& part:j) for(auto& v:part) if(v.is_number_float()) v=std::round(v.get<double>()*1e4)/1e4; f<<j.dump(2); }   // 0.8, not 0.800000011920929
		std::error_code ec; std::filesystem::rename(tmp,p,ec); if(ec) return std::unexpected(ec.message()); return {};
	}
};
} // namespace rx
