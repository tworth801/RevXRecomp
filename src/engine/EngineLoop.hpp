// EngineLoop - fixed 54.706840 Hz simulation thread, decoupled from presentation.
#pragma once
#include "EngineConfig.hpp"
#include "MemoryBridge.hpp"
#include "RamWatch.hpp"
#include "SceneBuilder.hpp"
#include "xunit.hpp"
#include <atomic>
#include <chrono>
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <thread>
namespace rx {
using Clock=std::chrono::steady_clock;
// 8 MHz pixel clock / (506 x 289): the exact period as a rational number, so no drift accumulates.
using Tick=std::chrono::duration<int64_t,std::ratio<506*289,8000000>>;
inline constexpr double TickHz=XUnit::RefreshHz;
static_assert(TickHz>54.7068&&TickHz<54.7069);

struct GunInput { float x=0.5f,y=0.5f; bool trigger=false,bomb=false; };            // 0..1 across the 4:3 playfield; x goes beyond with edgeAim
struct PadInput { std::array<GunInput,3> gun; std::array<bool,3> start{},coin{}; bool service=false,test=false; };

class EngineLoop {
public:
	EngineLoop(std::unique_ptr<XUnit> hw,std::filesystem::path nvram);
	~EngineLoop();
	void Start(int area=0); void Stop();      // area: 1..6 begins there at once
	void SetInput(const PadInput& p);
	void SetGraphics(const GraphicsConfig& g);
	void SetGame(const GameConfig& g){ freePlay_=g.freePlay; skipTest_=g.skipTest; }     // the cabinet's own DIP switches; no coins needed
	void SetPaused(bool p){ paused_=p; }  bool Paused() const { return paused_; }
	void ResetGame(){ JumpToArea(0); }        // power cycle
	void JumpToArea(int area);                // power cycle, insert coin, start in that area. While the thread runs it does the work; see Booting
	[[nodiscard]] bool Booting() const { return booting_; }      // seconds long; WithMachine and SetGraphics would wait for it

	void RunFrames(int n,const PadInput& p);  // synchronous stepping without the thread (tests, tools)

	struct Snapshot { std::vector<FramePtr> fresh; float alpha=1; bool simStalled=false; };
	Snapshot Poll();                          // render thread: new frames since last call + interpolation phase
	std::vector<float> TakeAudio();
	// Exclusive access for menus (cheats, scanner). Keep it short: it holds up the simulation.
	template<class F> void WithMachine(F&& f){ std::scoped_lock l(mx_); MemoryBridge b=Bridge(); f(*hw_,b); }
	std::function<void(const std::array<bool,3>&)> onRecoil;      // simulation thread, every tick; set it before Start
	CheatState cheats; RamWatch watch;        // guarded by WithMachine
	std::atomic<double> simMs{0}; std::atomic<uint64_t> ticks{0}; std::atomic<bool> recoil[3]{};
private:
	void Run(std::stop_token st,int area); void StepOnce(bool silent=false); void OnVblank(); void ApplyInput(const PadInput&); void EnsureNvram(); void SaveNvram(); void Boot(int area); void Hold(PadInput& p,int frames);
	MemoryBridge Bridge(){ return {std::span(reinterpret_cast<uint8_t*>(hw_->ram.data()),hw_->ram.size()*2),std::span(hw_->cmos)}; }
	std::unique_ptr<XUnit> hw_; std::filesystem::path nvram_; std::mutex mx_,io_; std::jthread th_; std::stop_token stop_;
	std::deque<FramePtr> out_; std::vector<float> audio_; PadInput in_; GraphicsConfig gfx_; CullingHook culling_; std::atomic<bool> booting_{false}; std::atomic<int> request_{-1}; bool nvramGood_=false; std::atomic<bool> paused_{false},freePlay_{false},skipTest_{true}; std::atomic<int64_t> lastTickNs_{0}; std::array<int,3> coinPulse_{}; std::array<bool,3> coinHeld_{};
};
}