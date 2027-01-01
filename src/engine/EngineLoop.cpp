#include "EngineLoop.hpp"
#include <cmath>
#include <fstream>
namespace rx {
using namespace std::chrono;
static constexpr int SelfTest=505;                                          // frames of power-on test; Start then skips the results
EngineLoop::EngineLoop(std::unique_ptr<XUnit> hw,std::filesystem::path nv):hw_(std::move(hw)),nvram_(std::move(nv)){ hw_->on_vblank=[this](XUnit&){ OnVblank(); }; }
EngineLoop::~EngineLoop(){ Stop(); }
void EngineLoop::Start(int area){ booting_=true; th_=std::jthread([this,area](std::stop_token s){Run(s,area);}); }
void EngineLoop::Stop(){ if(th_.joinable()){th_.request_stop();th_.join();} std::scoped_lock l(mx_); if(ticks) SaveNvram(); }

// Runs inside the emulated vertical blank, before the game reads its variables for the next frame.
void EngineLoop::OnVblank(){
	MemoryBridge m=Bridge(); m.ApplyCheats(cheats); watch.ApplyFrozen(m);
	// The cabinet has its own setting for the first area. It is only touched when it holds something the program could have put there.
	if(const uint8_t w=hw_->cmos[map::CmosStartWave]; w>=1&&w<=6) m.SetAdjustment(map::CmosStartWave,uint8_t(std::clamp(cheats.startArea,1,6)));
	// A small extra margin when interpolating: sprites sliding in are then known before they show.
	const int margin=ExtraColumns(gfx_.aspect)+(gfx_.interpolation?40:0); culling_.Apply(m,margin); hw_->wide_margin=margin;
}
void EngineLoop::ApplyInput(const PadInput& p){
	uint16_t a=0xffff,b=0xffff,c=0xffff; auto on=[](uint16_t& r,uint16_t m,bool v){if(v)r&=uint16_t(~m);};
	on(a,0x0010,p.gun[0].trigger);on(a,0x0020,p.gun[0].bomb);on(a,0x1000,p.gun[1].trigger);on(a,0x2000,p.gun[1].bomb);on(b,0x0010,p.gun[2].trigger);on(b,0x0020,p.gun[2].bomb);
	// A coin switch that stays closed counts as jammed, so a key press becomes one short pulse.
	static constexpr uint16_t Coin[]={0x0001,0x0002,0x0080},StartBit[]={0x0004,0x0020,0x0200};
	for(size_t i=0;i<3;i++){ if(p.coin[i]&&!coinHeld_[i])coinPulse_[i]=6; coinHeld_[i]=p.coin[i]; on(c,Coin[i],coinPulse_[i]>0); if(coinPulse_[i]>0)--coinPulse_[i]; on(c,StartBit[i],p.start[i]); }
	on(c,0x0010,p.test);on(c,0x0040,p.service); hw_->in.in0=a;hw_->in.in1=b;hw_->in.in2=c;
	hw_->in.dsw=freePlay_?Inputs::FreePlay:Inputs::Dip;
	// The gun reading keeps its 8-bit value (calibration and menus read it); the player routine gets the exact position.
	const int edge=AimColumns(gfx_);
	for(size_t i=0;i<3;i++){ const float x=std::clamp(p.gun[i].x,0.f,1.f),y=std::clamp(p.gun[i].y,0.f,1.f); hw_->in.gun_x[i]=uint8_t(255-std::lround(x*255)); hw_->in.gun_y[i]=uint8_t(std::lround(y*255));
		hw_->aim_on[i]=true; hw_->aim_x[i]=int(std::clamp<long>(std::lround(p.gun[i].x*float(map::PlayfieldW-1)),-edge,map::PlayfieldW-1+edge)); hw_->aim_y[i]=int(std::lround(y*float(map::PlayfieldH-1))); }
}
void EngineLoop::StepOnce(bool silent){
	const auto t0=Clock::now(); hw_->run_frame(); simMs=duration<double,std::milli>(Clock::now()-t0).count(); ++ticks; for(int i=0;i<3;i++)recoil[i]=hw_->recoil[i]; if(onRecoil&&!silent) onRecoil({hw_->recoil[0],hw_->recoil[1],hw_->recoil[2]});
	std::vector<float> a; a.swap(hw_->snd.out); if(silent) return;
	auto f=std::make_shared<Frame>(hw_->frame); std::scoped_lock l(io_); out_.push_back(std::move(f)); while(out_.size()>4)out_.pop_front();
	if(audio_.size()<60000) audio_.insert(audio_.end(),a.begin(),a.end());
}
void EngineLoop::Run(std::stop_token st,int area){
	{ std::scoped_lock l(mx_); stop_=st; EnsureNvram(); Boot(area); booting_=false; }
	auto origin=Clock::now(); int64_t n=0;
	while(!st.stop_requested()){
		const auto due=origin+duration_cast<Clock::duration>(Tick(n+1));
		if(due-Clock::now()>milliseconds(2)) std::this_thread::sleep_until(due-milliseconds(2));
		while(Clock::now()<due) std::this_thread::yield();
		if(Clock::now()-due>milliseconds(120)){origin=Clock::now();n=0;} else ++n;     // after a stall: resync, never fast-forward
		if(const int q=request_.exchange(-1);q>=0){ { std::scoped_lock l(mx_); SaveNvram(); Boot(q); booting_=false; } origin=Clock::now(); n=0; }
		if(paused_) continue;
		PadInput in; { std::scoped_lock l(io_); in=in_; }
		{ std::scoped_lock l(mx_); ApplyInput(in); StepOnce(); }
		lastTickNs_=due.time_since_epoch().count();
	}
}
EngineLoop::Snapshot EngineLoop::Poll(){
	Snapshot s; { std::scoped_lock l(io_); s.fresh.assign(out_.begin(),out_.end()); out_.clear(); }
	const auto since=Clock::now().time_since_epoch()-Clock::duration(lastTickNs_.load());
	s.alpha=float(std::clamp(duration<double>(since).count()*TickHz,0.0,1.0)); s.simStalled=paused_; return s;
}
std::vector<float> EngineLoop::TakeAudio(){ std::scoped_lock l(io_); std::vector<float> a; a.swap(audio_); return a; }
void EngineLoop::SetInput(const PadInput& p){ std::scoped_lock l(io_); in_=p; }
void EngineLoop::SetGraphics(const GraphicsConfig& g){ std::scoped_lock l(mx_); gfx_=g; }

void EngineLoop::RunFrames(int n,const PadInput& p){ std::scoped_lock l(mx_); if(!ticks){EnsureNvram();Boot(0);} for(int i=0;i<n;i++){ApplyInput(p);StepOnce();} }
void EngineLoop::JumpToArea(int a){ if(th_.joinable()){ booting_=true; request_=a; return; } std::scoped_lock l(mx_); SaveNvram(); Boot(a); }
void EngineLoop::Hold(PadInput& p,int n){ for(int i=0;i<n&&!stop_.stop_requested();i++){ApplyInput(p);StepOnce(true);} }

// Power on. The self-test takes nine seconds on the cabinet; it still runs completely, but without waiting for the picture.
void EngineLoop::Boot(int area){
	hw_->reset(); hw_->snd.out.clear(); PadInput p; if(!skipTest_&&!area) return;
	Hold(p,SelfTest); p.start[0]=true; Hold(p,6); p.start[0]=false;
	if(area){ const int keep=cheats.startArea; cheats.startArea=area; Hold(p,400);
		if(!freePlay_) for(int i=0;i<3;i++){ p.coin[0]=true; Hold(p,6); p.coin[0]=false; Hold(p,40); }
		p.start[0]=true; Hold(p,6); p.start[0]=false; Hold(p,30); cheats.startArea=keep; }
	hw_->snd.out.clear();
}

// A blank battery RAM makes the board stop for "factory settings" and gun calibration. Do both once.
void EngineLoop::EnsureNvram(){
	{ std::ifstream f(nvram_,std::ios::binary); std::vector<uint8_t> c(hw_->cmos.size()); if(f&&f.read(reinterpret_cast<char*>(c.data()),std::streamsize(c.size()))){hw_->cmos=c;nvramGood_=true;return;} }
	std::ranges::fill(hw_->cmos,uint8_t(0)); hw_->reset(); PadInput p;
	auto shoot=[&](size_t g,float x,float y){p.gun[g].x=x;p.gun[g].y=y;Hold(p,30);p.gun[g].trigger=true;Hold(p,8);p.gun[g].trigger=false;Hold(p,40);};
	Hold(p,SelfTest); p.start[0]=true; Hold(p,6); p.start[0]=false; Hold(p,150);          // Start ends the long ROM test
	p.gun[0].trigger=true; Hold(p,8); p.gun[0].trigger=false; Hold(p,300);                 // "errors detected, any button to continue"
	for(size_t g=0;g<3;g++){ shoot(g,0,0); shoot(g,1,1); }                      // upper left first, then lower right
	Hold(p,120); if(stop_.stop_requested()) return;
	Bridge().SetAdjustment(map::CmosVolume,0xd0);                                // factory setting is a quarter of full volume, too soft for a PC
	nvramGood_=true; SaveNvram();
}
void EngineLoop::SaveNvram(){ if(!nvramGood_) return; std::ofstream f(nvram_,std::ios::binary); f.write(reinterpret_cast<const char*>(hw_->cmos.data()),std::streamsize(hw_->cmos.size())); }
}