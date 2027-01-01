// gun_test [revx.zip]: arcade guns with virtual joysticks, and the recoil signals over a real TCP connection. With a ROM set also the game itself.
#include "EngineLoop.hpp"
#include "Guns.hpp"
#include "Outputs.hpp"
#include "Pads.hpp"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdio>
#include <cstring>
using namespace rx; static int fails=0;
#define CHECK(c) do{ const bool ok_=(c); std::printf("%s  %s\n",ok_?"ok  ":"FAIL",#c); fails+=!ok_; }while(0)
static constexpr uint16_t TestPort=18000;                     // not 8000: another program may be using that
struct Client { SOCKET s; std::string got;
	explicit Client(bool v6=false){ s=socket(v6?AF_INET6:AF_INET,SOCK_STREAM,IPPROTO_TCP); sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(TestPort);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK); sockaddr_in6 b{};b.sin6_family=AF_INET6;b.sin6_port=htons(TestPort);b.sin6_addr=in6addr_loopback; if(v6?connect(s,(sockaddr*)&b,sizeof b):connect(s,(sockaddr*)&a,sizeof a)){closesocket(s);s=INVALID_SOCKET;} DWORD ms=150; if(s!=INVALID_SOCKET)setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,(char*)&ms,sizeof ms); }
	~Client(){ if(s!=INVALID_SOCKET)closesocket(s); }
	bool closed=false; std::string Read(){ std::string r; char b[4096]; int n; while((n=recv(s,b,sizeof b,0))>0)r.append(b,size_t(n)); closed=n==0; return r; } };
static int Count(const std::string& s,const char* w){ int n=0; for(size_t i=0;(i=s.find(w,i))!=std::string::npos;i+=std::strlen(w))n++; return n; }

static SDL_JoystickID Attach(const char* name,Uint16 product,int axes,int buttons,SDL_JoystickType type=SDL_JOYSTICK_TYPE_UNKNOWN){ SDL_VirtualJoystickDesc d; SDL_INIT_INTERFACE(&d); d.type=Uint16(type); d.vendor_id=0x1209; d.product_id=product; d.naxes=Uint16(axes); d.nbuttons=Uint16(buttons); d.name=name; return SDL_AttachVirtualJoystick(&d); }
int main(int c,char**v){
	std::setvbuf(stdout,nullptr,_IONBF,0); WSADATA w; WSAStartup(MAKEWORD(2,2),&w);
	{ // ---- which device belongs to which player
		using D=Guns::Device; std::array<GunMap,3> m; auto dev=[](const char* g,const char* p){D d;d.guid=g;d.path=p;return d;}; auto map=[&](int i,const char* g,const char* p){m[size_t(i)].guid=g;m[size_t(i)].path=p;}; using A=std::array<int,3>;
		std::vector<D> two{dev("G","port1"),dev("G","port2")}; CHECK((Guns::Match(m,two)==A{-1,-1,-1}));
		map(0,"G","port2");map(1,"G","port1"); CHECK((Guns::Match(m,two)==A{1,0,-1}));              // identical guns keep their own USB port
		std::vector<D> moved{dev("G","port3"),dev("G","port1")}; CHECK((Guns::Match(m,moved)==A{0,1,-1}));   // one in another port: the other one is not stolen
		std::vector<D> one{dev("G","port1")}; CHECK((Guns::Match(m,one)==A{-1,0,-1})); CHECK((Guns::Match(m,std::vector<D>{dev("X","port1")})==A{-1,-1,-1}));
		map(0,"B","old");map(1,"B","old"); CHECK((Guns::Match(m,std::vector<D>{dev("B","new")})==A{0,0,-1})); // one board with two guns
	}
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1"); CHECK(SDL_Init(SDL_INIT_GAMEPAD));
	{ // ---- set up two guns by shooting at the targets; the first has its axes swapped round and covers a part of the range
		const auto idA=Attach("Gun A",0x0A01,4,6),idB=Attach("Gun B",0x0A02,2,4),idP=Attach("Pad",0x0A03,6,15,SDL_JOYSTICK_TYPE_GAMEPAD); CHECK(idA&&idB&&idP);
		SDL_Joystick *a=SDL_OpenJoystick(idA),*b=SDL_OpenJoystick(idB); Guns g; Pads pads; std::array<GunMap,3> m; double t=1; int changes=0;
		auto step=[&]{SDL_UpdateJoysticks();t+=0.6;changes+=g.Update(t,m);pads.Update(t,0.15f,[&](SDL_JoystickID i){return g.Uses(i);});};
		auto shoot=[&](SDL_Joystick* j,int btn,std::initializer_list<int> ax){int n=0;for(int q:ax)SDL_SetJoystickVirtualAxis(j,n++,Sint16(q));step();SDL_SetJoystickVirtualButton(j,btn,true);step();SDL_SetJoystickVirtualButton(j,btn,false);step();};
		step(); CHECK(g.ForPlayer(0)==nullptr); g.Setup(0,t); step(); shoot(a,2,{0,0,0,0}); CHECK(g.Current()==Guns::Step::TopLeft);
		shoot(b,0,{5000,5000}); CHECK(g.Current()==Guns::Step::TopLeft);                     // another gun does not disturb it
		shoot(a,2,{100,0,0,8000}); shoot(a,2,{150,0,0,8100}); shoot(a,2,{120,0,0,8050}); CHECK(g.Failed()&&g.Current()==Guns::Step::TopLeft&&!m[0].On());   // did not move
		// x on axis 4, reversed, 16000..-16000 between the targets; y on axis 1, -8000..8000
		shoot(a,2,{-8000,0,0,16000}); shoot(a,2,{-8000,0,0,-16000}); shoot(a,2,{8000,0,0,-16000});
		CHECK(changes==1&&g.Current()==Guns::Step::Idle&&m[0].axisX==3&&m[0].axisY==0&&m[0].buttons[GunFire]==2); CHECK(m[0].range==(std::array<int,4>{20000,-20000,-10000,10000}));
		auto at=[&](int p,float x,float y){const auto* q=g.ForPlayer(p);return q&&std::abs(q->x-x)<0.002f&&std::abs(q->y-y)<0.002f;};
		shoot(a,2,{-8000,0,0,16000}); CHECK(at(0,0.1f,0.1f)); shoot(a,2,{0,0,0,0}); CHECK(at(0,0.5f,0.5f)); shoot(a,2,{8000,0,0,-16000}); CHECK(at(0,0.9f,0.9f)); shoot(a,2,{32000,0,0,-32000}); CHECK(at(0,1,1)); shoot(a,2,{-32000,0,0,32000}); CHECK(at(0,0,0));
		SDL_SetJoystickVirtualButton(a,2,true); step(); CHECK(Guns::Down(g.ForPlayer(0),GunFire)&&!Guns::Down(g.ForPlayer(0),GunBomb)); g.BlockHeld(); step(); CHECK(!Guns::Down(g.ForPlayer(0),GunFire)); SDL_SetJoystickVirtualButton(a,2,false); step(); SDL_SetJoystickVirtualButton(a,2,true); step(); CHECK(Guns::Down(g.ForPlayer(0),GunFire)); SDL_SetJoystickVirtualButton(a,2,false); step();
		shoot(a,2,{0,0,0,0}); SDL_SetJoystickVirtualAxis(a,3,20); step(); CHECK(!g.ForPlayer(0)->moved); SDL_SetJoystickVirtualAxis(a,3,400); step(); CHECK(g.ForPlayer(0)->moved);   // noise
		// second gun by hand, both at the same time
		for(auto& d:g.Devices())if(d.id==idB)Guns::Assign(m[1],d); step(); shoot(b,0,{-32768,32767}); CHECK(at(1,0,1)&&g.ForPlayer(0)->x>0.4f); SDL_SetJoystickVirtualButton(b,0,true);SDL_SetJoystickVirtualButton(b,1,true);step(); CHECK(Guns::Down(g.ForPlayer(1),GunFire)&&Guns::Down(g.ForPlayer(1),GunBomb)&&!Guns::Down(g.ForPlayer(0),GunFire)); SDL_SetJoystickVirtualButton(b,0,false);SDL_SetJoystickVirtualButton(b,1,false);step();
		m[1].Bind(GunBomb,0); CHECK(m[1].buttons==(std::array<int,4>{1,0,2,3})); m[1].Bind(GunBomb,1);
		// settings survive the file
		{ Config k; k.input.guns=m; k.input.recoilOut=true; k.input.recoilPulse=2; const auto f=std::filesystem::temp_directory_path()/"revx_gun_cfg.json"; CHECK(k.Save(f).has_value()); const auto q=Config::Load(f); CHECK(q&&q->input.recoilOut&&q->input.recoilPulse==2&&q->input.guns[0].range==m[0].range&&q->input.guns[0].axisX==3&&q->input.guns[1].name=="Gun B"&&!q->input.guns[2].On()); std::ofstream(f)<<R"({"input":{"volume":0.5}})"; const auto old=Config::Load(f); CHECK(old&&old->input.volume==0.5f&&!old->input.recoilOut&&!old->input.guns[0].On()); std::filesystem::remove(f); }
		// a device that SDL also knows as a controller is one or the other
		auto isPad=[&]{for(int p=0;p<3;p++)if(const auto* q=pads.ForPlayer(p,0);q&&SDL_GetGamepadID(q->h)==idP)return true;return false;};
		CHECK(isPad()); for(auto& d:g.Devices())if(d.id==idP)Guns::Assign(m[2],d); step(); CHECK(!isPad()&&g.ForPlayer(2)); m[2]=GunMap{}; step(); step(); CHECK(isPad()&&!g.ForPlayer(2));
		// unplug and plug in again
		g.news.clear(); SDL_CloseJoystick(b); SDL_DetachVirtualJoystick(idB); step(); step(); CHECK(!g.ForPlayer(1)&&g.ForPlayer(0)&&g.news.find("disconnected")!=std::string::npos); Attach("Gun B",0x0A02,2,4); step(); step(); CHECK(g.ForPlayer(1)&&g.news.find("Gun connected")!=std::string::npos);
		// two guns on one board: the second trigger is taken away from player 1's other actions
		m[1]=GunMap{}; m[0].buttons={2,1,0,3}; g.Setup(1,t); step(); shoot(a,1,{0,0,0,0}); shoot(a,1,{0,-9000,-9000,0}); shoot(a,1,{0,9000,-9000,0}); shoot(a,1,{0,9000,9000,0}); CHECK(m[1].axisX==1&&m[1].axisY==2&&m[1].buttons[GunFire]==1&&m[0].buttons==(std::array<int,4>{2,-1,0,3})&&m[1].buttons==(std::array<int,4>{1,-1,-1,-1})); CHECK(g.ForPlayer(0)&&g.ForPlayer(1)&&g.DeviceOf(0)==g.DeviceOf(1));
		g.Setup(0,t); t+=31; step(); CHECK(g.Current()==Guns::Step::Idle); SDL_CloseJoystick(a);
	}
	{ // ---- recoil signals
		Outputs o; o.Enable(true,TestPort); CHECK(o.Current()==Outputs::State::Listening); Outputs second; second.Enable(true,TestPort); CHECK(second.Current()==Outputs::State::PortInUse);
		auto ticks=[&](std::initializer_list<int> q){for(int x:q){o.Tick({bool(x&1),bool(x&2),bool(x&4)});SDL_Delay(18);}};
		Client a,b(true); CHECK(a.s!=INVALID_SOCKET&&b.s!=INVALID_SOCKET); CHECK(a.Read()=="mame_start = revx\r"&&b.Read()=="mame_start = revx\r"&&o.Clients()==2);
		ticks({1,0,0,0}); const std::string shot="Player1_Gun_Recoil = 1\rP1_CtmRecoil = 1\rPlayer1_Gun_Recoil = 0\rP1_CtmRecoil = 0\r"; CHECK(a.Read()==shot&&b.Read()==shot);
		ticks({2,0,0,0,4,0}); const auto two=a.Read(); CHECK(Count(two,"P2_CtmRecoil = 1\r")==1&&Count(two,"P3_CtmRecoil = 1\r")==1&&Count(two,"P1_")==0&&Count(two," = 0\r")==4);
		o.SetPulse(3); o.Tick({true,false,false}); CHECK(Count(a.Read(),"P1_CtmRecoil = 0\r")==1);   // the game stops right after the shot: the signal falls by itself
		ticks({0,1,1,1,1,1,1,1}); const auto stuck=a.Read(); CHECK(Count(stuck,"P1_CtmRecoil = 1\r")==1&&Count(stuck,"P1_CtmRecoil = 0\r")==1);   // an output that stays on is one pulse
		{ Client gone; } SDL_Delay(60); CHECK(o.Clients()==2); o.Enable(false); CHECK(a.Read()=="mame_stop = 1\r"&&a.closed&&o.Clients()==0); second.Enable(true,TestPort); CHECK(second.Current()==Outputs::State::Listening);
	}
	if(c>1){ // ---- the game itself: holding the trigger gives the recoil pulses of the cabinet
		std::string err; auto roms=load_romset(v[1],err); if(!err.empty()){std::puts(err.c_str());return 2;} const auto nv=std::filesystem::temp_directory_path()/"revx_gun_nv.bin"; std::filesystem::remove(nv);
		Outputs o; EngineLoop e(std::make_unique<XUnit>(roms),nv); e.onRecoil=[&](const std::array<bool,3>& r){o.Tick(r);}; PadInput p; e.RunFrames(60,p); e.JumpToArea(1); e.RunFrames(400,p); o.Enable(true,TestPort); Client k; k.Read(); p.gun[0].trigger=true; e.RunFrames(80,p); p.gun[0].trigger=false; e.RunFrames(10,p); const auto s=k.Read(); const int on=Count(s,"P1_CtmRecoil = 1\r"); std::printf("      %d shots in 80 ticks\n",on); CHECK(on==20&&Count(s,"P1_CtmRecoil = 0\r")==on&&Count(s,"P2_")==0); e.Stop(); std::filesystem::remove(nv);
	}
	SDL_Quit(); std::printf("gun_test: %s (%d failed)\n",fails?"FAILED":"ALL PASSED",fails); return fails!=0;
}
