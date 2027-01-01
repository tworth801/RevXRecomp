#include "Guns.hpp"
#include <cmath>
#include <cstdlib>
namespace rx {
static std::string Str(const char* s){ return s?s:""; }
Guns::~Guns(){ for(auto& d:devs_)if(d.h)SDL_CloseJoystick(d.h); }
bool Guns::Uses(SDL_JoystickID id) const { return std::ranges::any_of(guns_,[&](auto& g){return g.dev>=0&&devs_[size_t(g.dev)].id==id;}); }

std::array<int,3> Guns::Match(const std::array<GunMap,3>& m,std::span<const Device> devs){
	std::array<int,3> out{-1,-1,-1}; std::vector<bool> taken(devs.size());
	for(size_t p=0;p<3;p++)if(m[p].On()&&!m[p].path.empty())for(size_t d=0;d<devs.size();d++)if(devs[d].path==m[p].path&&devs[d].guid==m[p].guid){out[p]=int(d);taken[d]=true;break;}
	for(size_t p=0;p<3;p++)if(m[p].On()&&out[p]<0){
		for(size_t q=0;q<p;q++)if(m[q].guid==m[p].guid&&m[q].path==m[p].path)out[p]=out[q];      // two guns on one board stay together
		if(out[p]<0)for(size_t d=0;d<devs.size();d++)if(!taken[d]&&devs[d].guid==m[p].guid){out[p]=int(d);taken[d]=true;break;} }
	return out;
}
bool Guns::Calibrate(GunMap& m,const std::vector<int>& tl,const std::vector<int>& tr,const std::vector<int>& br){
	const size_t n=std::min({tl.size(),tr.size(),br.size()}); int x=-1,y=-1,dx=2000,dy=2000;            // of 65536: less is noise, not aiming
	for(size_t i=0;i<n;i++)if(const int d=std::abs(tr[i]-tl[i]);d>dx){dx=d;x=int(i);}
	for(size_t i=0;i<n;i++)if(const int d=std::abs(br[i]-tr[i]);int(i)!=x&&d>dy){dy=d;y=int(i);}
	if(x<0||y<0)return false;
	auto range=[](int near,int far,int& lo,int& hi){const float per=float(far-near)/(1-2*Inset);lo=int(std::lround(float(near)-per*Inset));hi=int(std::lround(float(far)+per*Inset));};
	m.axisX=x; m.axisY=y; range(tl[size_t(x)],tr[size_t(x)],m.range[0],m.range[1]); range(tr[size_t(y)],br[size_t(y)],m.range[2],m.range[3]); return true;
}
bool Guns::Update(double now,std::array<GunMap,3>& maps){
	const bool listen=step_!=Step::Idle; bool changed=false;
	if(now>=nextScan_||std::ranges::any_of(devs_,[](auto& d){return d.h&&!SDL_JoystickConnected(d.h);})){
		nextScan_=now+0.5; int n=0; SDL_JoystickID* ids=SDL_GetJoysticks(&n);
		std::erase_if(devs_,[&](Device& d){for(int i=0;ids&&i<n;i++)if(ids[i]==d.id)return false;if(d.h)SDL_CloseJoystick(d.h);return true;});
		for(int i=0;ids&&i<n;i++)if(std::ranges::none_of(devs_,[&](auto& d){return d.id==ids[i];})){ Device d; d.id=ids[i]; char g[33]; SDL_GUIDToString(SDL_GetJoystickGUIDForID(ids[i]),g,33); d.guid=g; d.path=Str(SDL_GetJoystickPathForID(ids[i])); d.name=Str(SDL_GetJoystickNameForID(ids[i])); if(d.name.empty())d.name="joystick"; devs_.push_back(std::move(d)); }
		SDL_free(ids); }
	const auto match=Match(maps,devs_);
	for(size_t p=0;p<3;p++){ auto& g=guns_[p]; const bool was=g.dev>=0,is=match[p]>=0; if(!is)g=Gun{}; g.dev=match[p];
		if(was!=is&&started_&&!listen&&maps[p].On())news=(is?tr("Gun connected, player ","Gun aangesloten, speler "):tr("Gun disconnected, player ","Gun losgekoppeld, speler "))+std::to_string(p+1)+": "+maps[p].name; }
	started_=true;
	for(size_t i=0;i<devs_.size();i++){ auto& d=devs_[i]; const bool want=listen||std::ranges::find(match,int(i))!=match.end(); d.pressed=-1;
		if(want&&!d.h){d.h=SDL_OpenJoystick(d.id);d.held.clear();} else if(!want&&d.h){SDL_CloseJoystick(d.h);d.h=nullptr;} if(!d.h)continue;
		const size_t n=size_t(std::max(0,SDL_GetNumJoystickButtons(d.h))); const bool first=d.held.size()!=n; d.held.resize(n);
		for(size_t b=0;b<n;b++){const bool dn=SDL_GetJoystickButton(d.h,int(b));if(dn&&!d.held[b]&&!first&&d.pressed<0)d.pressed=int(b);d.held[b]=dn;} }
	for(size_t p=0;p<3;p++){ auto& g=guns_[p]; g.moved=false; if(g.dev<0)continue; const auto& d=devs_[size_t(g.dev)]; const auto& m=maps[p]; if(!d.h)continue; const int axes=SDL_GetNumJoystickAxes(d.h);
		auto at=[&](int axis,int lo,int hi,float old){return axis<0||axis>=axes||lo==hi?old:std::clamp(float(SDL_GetJoystickAxis(d.h,axis)-lo)/float(hi-lo),0.f,1.f);};
		const float x=at(m.axisX,m.range[0],m.range[1],g.x),y=at(m.axisY,m.range[2],m.range[3],g.y);
		if(std::abs(x-g.x)>0.0015f||std::abs(y-g.y)>0.0015f||((x==0||x==1)&&x!=g.x)||((y==0||y==1)&&y!=g.y)){g.x=x;g.y=y;g.moved=true;}   // half a game pixel: a resting potentiometer is never quite still
		for(size_t a=0;a<GunActions;a++){const int b=m.buttons[a];g.held[a]=b>=0&&size_t(b)<d.held.size()&&d.held[size_t(b)];g.blocked[a]=g.blocked[a]&&g.held[a];} }
	if(listen){
		if(now>until_){step_=Step::Idle;return false;}            // a cabinet may have no keyboard to cancel with
		for(auto& d:devs_)if(d.h&&d.pressed>=0){
			if(step_==Step::Trigger){ Assign(setup_,d); setup_.buttons[GunFire]=d.pressed; if(setup_.buttons[GunBomb]==d.pressed)setup_.buttons[GunBomb]=-1; setupId_=d.id; step_=Step::TopLeft; until_=now+30; break; }
			if(d.id!=setupId_||d.pressed!=setup_.buttons[GunFire])continue;
			std::vector<int> v; for(int i=0;i<SDL_GetNumJoystickAxes(d.h);i++)v.push_back(SDL_GetJoystickAxis(d.h,i)); until_=now+30; failed_=false;
			if(step_==Step::TopLeft){a_=v;step_=Step::TopRight;} else if(step_==Step::TopRight){b_=v;step_=Step::BottomRight;}
			else if(Calibrate(setup_,a_,b_,v)){ auto& m=maps[size_t(player_)]; if(m.guid==setup_.guid&&m.path==setup_.path)for(size_t a=GunBomb;a<GunActions;a++)setup_.buttons[a]=m.buttons[a]==setup_.buttons[GunFire]?-1:m.buttons[a];
				for(size_t q=0;q<3;q++)if(auto& o=maps[q];int(q)!=player_&&o.guid==setup_.guid&&o.path==setup_.path)for(auto& ob:o.buttons){ if(ob==setup_.buttons[GunFire])ob=-1; for(size_t a=GunBomb;a<GunActions;a++)if(ob>=0&&setup_.buttons[a]==ob)setup_.buttons[a]=-1; }   // two guns on one board: a button belongs to one player
				m=setup_; step_=Step::Idle; changed=true; }   // setting up again keeps the other buttons
			else {failed_=true;step_=Step::TopLeft;}
			break; } }
	return changed;
}
}
