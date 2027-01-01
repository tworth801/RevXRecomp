// Guns.hpp - mounted arcade guns: potentiometers that Windows sees as an analog joystick (DirectInput). The axes give the place on the
// screen itself, not a direction. One gun per player; two guns may also share one USB board with four axes.
#pragma once
#include "EngineConfig.hpp"
#include <SDL3/SDL.h>
#include <array>
#include <span>
#include <string>
#include <vector>
namespace rx {
class Guns {
public:
	struct Device { SDL_JoystickID id=0; std::string guid,path,name; SDL_Joystick* h=nullptr; std::vector<bool> held; int pressed=-1; };   // pressed: button that went down this frame
	struct Gun { int dev=-1; float x=0.5f,y=0.5f; bool moved=false; std::array<bool,GunActions> held{},blocked{}; };   // x, y: 0..1 across the window
	enum class Step { Idle, Trigger, TopLeft, TopRight, BottomRight };
	static constexpr float Inset=0.1f;                        // the targets of the setup are this far from the edges of the window

	~Guns();
	bool Update(double now,std::array<GunMap,3>& maps);       // once per frame, before Pads; true when the setup changed a map
	void BlockHeld(){ for(auto& g:guns_)g.blocked=g.held; }
	[[nodiscard]] const Gun* ForPlayer(int p) const { const auto& g=guns_[size_t(p)]; return g.dev>=0?&g:nullptr; }
	[[nodiscard]] static bool Down(const Gun* g,int action){ return g&&g->held[size_t(action)]&&!g->blocked[size_t(action)]; }
	[[nodiscard]] const std::vector<Device>& Devices() const { return devs_; }
	[[nodiscard]] const Device* DeviceOf(int p) const { const int d=guns_[size_t(p)].dev; return d>=0?&devs_[size_t(d)]:nullptr; }
	[[nodiscard]] bool Uses(SDL_JoystickID id) const;         // then it is not a controller as well
	static void Assign(GunMap& m,const Device& d){ m=GunMap{}; m.guid=d.guid; m.path=d.path; m.name=d.name; }

	void Setup(int player,double now){ step_=Step::Trigger; player_=player; failed_=false; until_=now+30; }
	void Cancel(){ step_=Step::Idle; }
	[[nodiscard]] Step Current() const { return step_; } [[nodiscard]] int Player() const { return player_; } [[nodiscard]] bool Failed() const { return failed_; }
	std::string news;

	// Which device plays which player (-1: none). The same USB port first; a gun on another port is found by its type.
	[[nodiscard]] static std::array<int,3> Match(const std::array<GunMap,3>& maps,std::span<const Device> devs);
	// Three readings of all axes -> axes, direction and range. False when the gun did not move enough.
	[[nodiscard]] static bool Calibrate(GunMap& m,const std::vector<int>& topLeft,const std::vector<int>& topRight,const std::vector<int>& bottomRight);
private:
	std::vector<Device> devs_; std::array<Gun,3> guns_; double nextScan_=0,until_=0; Step step_=Step::Idle; int player_=0; bool failed_=false,started_=false; SDL_JoystickID setupId_=0; GunMap setup_; std::vector<int> a_,b_;
};
}
