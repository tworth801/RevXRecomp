// engine_test <revx.zip> [part 1..6]: end-to-end checks against the real program. Parts do not depend on each other and may run at the same time.
#include "EngineLoop.hpp"
#include <cstdio>
#include <cstring>
#include <string>
using namespace rx; static int fails=0;
#define CHECK(c) do{ const bool ok_=(c); std::printf("%s  %s\n",ok_?"ok  ":"FAIL",#c); fails+=!ok_; }while(0)
int main(int c,char**v){
	if(c<2){std::puts("usage: engine_test <revx.zip> [part 1..6]");return 2;} const int only=c>2?std::atoi(v[2]):0; auto part=[&](int n){return !only||only==n;}; std::setvbuf(stdout,nullptr,_IONBF,0);
	if(part(1)){ // no game needed
		std::vector<uint8_t> r(0x200000),cm(0x2000); MemoryBridge b(r,cm); const uint32_t B=map::RamBase;
		CHECK(b.Write<uint32_t>(B+0x10,0x11223344u).has_value()); CHECK(b.Read<uint16_t>(B+0x10)==0x3344); CHECK(b.Read<uint16_t>(B+0x20)==0x1122); CHECK(b.Read<uint8_t>(B+0x18)==0x33);
		CHECK(b.Read<uint16_t>(B+0x11).error()==MemError::Misaligned); CHECK(b.Read<uint32_t>(map::RamEnd-16).error()==MemError::OutOfRange); CHECK(b.Read<uint8_t>(B-8).error()==MemError::OutOfRange);
		cm[map::CmosStartWave]=1; cm[map::CmosAdjustSum]=0xfd; cm[map::CmosAdjustSum+1]=2; b.SetAdjustment(map::CmosStartWave,6); CHECK(cm[map::CmosStartWave]==6&&cm[map::CmosAdjustSum]==0xfc&&cm[map::CmosAdjustSum+1]==0xfd);
		InputConfig i; i.Bind(PadFire,1u<<3); CHECK(i.binds[PadFire]==1u<<3); CHECK(i.binds[PadMenu]==DefaultBinds[PadFire]); i.Bind(PadBomb,1u<<6); CHECK(i.binds[PadStart]==DefaultBinds[PadBomb]); for(auto q:i.binds)CHECK(q!=0);
		i.binds[0]=0; i.padSpeed=99; i.Sanitize(); CHECK(i.binds==DefaultBinds&&i.padSpeed==10); CHECK(GameConfig{}.freePlay&&!GameConfig{}.dutch&&InputConfig{}.padPlayer==0);
		Config a; a.gfx=GraphicsConfig::Make(Preset::Purist1994); a.gfx.crt=true; a.gfx.scanlines=0.7f; a.game.freePlay=false; a.input.Bind(PadFire,1u<<9); const auto f=std::filesystem::temp_directory_path()/"revx_cfg.json"; CHECK(a.Save(f).has_value()); auto q=Config::Load(f); CHECK(q&&q->gfx.crt&&q->gfx.scanlines==0.7f&&!q->game.freePlay&&q->input.binds==a.input.binds&&q->gfx.aspect==AspectMode::Arcade4x3); std::ofstream(f)<<"{broken"; CHECK(!Config::Load(f)); std::filesystem::remove(f);
	}
	std::string err; auto roms=load_romset(v[1],err); if(!err.empty()){std::puts(err.c_str());return 2;}
	const auto nv=std::filesystem::temp_directory_path()/("revx_test_nvram"+std::to_string(only)+".bin"); std::filesystem::remove(nv);
	const auto t0=Clock::now(); EngineLoop e(std::make_unique<XUnit>(roms),nv); PadInput p; GameConfig game; e.SetGame(game); e.RunFrames(60,p); std::printf("      first start: %llu ticks in %.1f s\n",(unsigned long long)e.ticks.load(),std::chrono::duration<double>(Clock::now()-t0).count());
	auto rd=[&](map::BitAddr a){int r=0;e.WithMachine([&](XUnit&,MemoryBridge&b){r=b.Read<uint16_t>(a).value_or(0);});return r;}; auto pl=[&](int q,map::BitAddr f){return rd(map::Player[size_t(q)]+f);}; using namespace map::player;
	auto cheat=[&](auto f){e.WithMachine([&](XUnit&,MemoryBridge&){e.cheats={};f(e.cheats);});}; auto cmos=[&](uint32_t i){int r=0;e.WithMachine([&](XUnit&h,MemoryBridge&){r=h.cmos[i];});return r;};
	if(part(1)){ // first start left a good CMOS file; a second machine accepts it
		CHECK(cmos(map::CmosVolume)==0xd0); CHECK(cmos(map::CmosStartWave)==1); std::printf("      credits %02x check %02x\n",cmos(map::CmosCredits),cmos(map::CmosCreditsCheck)); CHECK(cmos(map::CmosCredits)==0);
		auto begin=[&](bool on){ game.freePlay=on; e.SetGame(game); e.WithMachine([&](XUnit&h,auto&){h.cmos[map::CmosCredits]=0;h.cmos[map::CmosCreditsCheck]=0xff;}); e.ResetGame(); e.RunFrames(420,p); p.start[0]=true; e.RunFrames(6,p); p.start[0]=false; e.RunFrames(250,p); return pl(0,Energy); };
		CHECK(begin(true)>0); CHECK(begin(false)==0); CHECK(cmos(map::CmosVolume)==0xd0);
		// a coin key held for a second still counts as exactly one coin
		const int c0=cmos(map::CmosCredits); p.coin[0]=true;e.RunFrames(55,p);p.coin[0]=false;e.RunFrames(30,p); CHECK(cmos(map::CmosCredits)==c0+1);
	}
	if(part(2)){ // cheats
		cheat([](auto&){}); e.JumpToArea(1); CHECK(pl(0,Energy)>0); e.RunFrames(400,p); p.gun[0].trigger=true; e.RunFrames(90,p); const int hot=pl(0,GunPower); std::printf("      gun power after 90 ticks of fire: %d\n",hot); CHECK(hot<200);
		cheat([](auto&q){q.player[0].gunPower=q.player[0].cds=true;}); e.RunFrames(30,p); CHECK(pl(0,GunPower)>=210); p.gun[0].trigger=false;
		for(int i=0;i<4;i++){p.gun[0].bomb=true;e.RunFrames(8,p);p.gun[0].bomb=false;e.RunFrames(12,p);} CHECK(pl(0,Cds)>=24); cheat([](auto&){}); for(int i=0;i<4;i++){p.gun[0].bomb=true;e.RunFrames(8,p);p.gun[0].bomb=false;e.RunFrames(12,p);} std::printf("      cds after four throws: %d\n",pl(0,Cds)); CHECK(pl(0,Cds)<=22);
		cheat([](auto&q){q.credits=true;}); e.RunFrames(5,p); CHECK(cmos(map::CmosCredits)==9);
		cheat([](auto&){}); e.JumpToArea(1); int low=999; for(int i=0;i<60;i++){e.RunFrames(50,p);low=std::min(low,pl(0,Energy));} std::printf("      idle player: lowest energy %d\n",low); CHECK(low<map::EnergyMax/2);
		cheat([](auto&q){q.player[0].energy=true;}); e.JumpToArea(1); low=999; for(int i=0;i<60;i++){e.RunFrames(50,p);low=std::min(low,pl(0,Energy));} CHECK(low==map::EnergyMax);
	}
	if(part(3)){ // every area starts, and a normal start can begin there as well
		std::vector<uint32_t> first; for(int a=1;a<=6;a++){ e.JumpToArea(a); e.RunFrames(300,p); CHECK(pl(0,Energy)>0); uint32_t h=0; e.WithMachine([&](XUnit&m,MemoryBridge&){for(auto&b:m.frame.blits){ bool cross=false; for(auto g:map::CrosshairGfx)cross|=b.gfx==g; if(!cross&&b.w*b.h>400)h=h*31+b.gfx; }}); std::printf("      area %d: picture hash %08x\n",a,h); first.push_back(h); CHECK(cmos(map::CmosStartWave)==1); }
		std::ranges::sort(first); CHECK(std::ranges::adjacent_find(first)==first.end());
		// three players together
		cheat([](auto&){}); e.JumpToArea(1); p.start={false,true,true}; e.RunFrames(6,p); p.start={}; e.RunFrames(30,p); CHECK(pl(0,Energy)>0&&pl(1,Energy)>0&&pl(2,Energy)>0);
		p.gun[1].x=0.25f;p.gun[1].y=0.5f;p.gun[2].x=0.75f;p.gun[2].y=0.6f; e.RunFrames(300,p); CHECK(std::abs(pl(1,GunX)-100)<=1&&std::abs(pl(2,GunX)-299)<=1&&std::abs(pl(1,GunY)-127)<=1); p.gun[1].trigger=p.gun[2].trigger=true; e.RunFrames(60,p); CHECK(pl(1,GunPower)<map::GunPowerMax&&pl(2,GunPower)<map::GunPowerMax);
	}
	if(part(4)||part(5)){ // aiming in the margins: reaches the game, scores there, and is off when the option or widescreen is off
		auto score=[&]{int s=0;e.WithMachine([&](XUnit&,MemoryBridge&b){s=int(b.Read<uint32_t>(map::Player[0]+Score).value_or(0));});return s;}; auto gx=[&]{return int(int16_t(pl(0,GunX)));};
		GraphicsConfig w=GraphicsConfig::Make(Preset::UltraModern); w.aspect=AspectMode::Ultra21x9; e.SetGraphics(w); cheat([](auto&q){q.player[0].energy=q.player[0].gunPower=true;});
		auto volley=[&](int a,bool right,int shots=220){ e.JumpToArea(a); e.RunFrames(300,p); const int s0=score(); unsigned r=1; for(int i=0;i<shots;i++){ r=r*1103515245u+12345u; const float d=float((r>>16)%130+12)/400; p.gun[0].x=right?1+d:-d; p.gun[0].y=0.35f+float((r>>8)%130)/255; p.gun[0].trigger=true;e.RunFrames(7,p);p.gun[0].trigger=false;e.RunFrames(1,p); } return score()-s0; };
		for(int a:part(4)?std::vector{1,3}:std::vector{4,5}) if(!only||part(4)||part(5)) for(bool right:{false,true}){const int d=volley(a,right,a==3?600:220);std::printf("      area %d %s margin: %d points\n",a,right?"right":"left",d);CHECK(d>0);}
		if(part(4)){ auto aim=[&](float x){p.gun[0].x=x;p.gun[0].trigger=true;e.RunFrames(20,p);p.gun[0].trigger=false;return gx();};
			e.JumpToArea(1); e.RunFrames(400,p); CHECK(aim(-0.38f)==-152); CHECK(aim(5)==551); CHECK(std::abs(aim(0.5f)-200)<=1); w.aspect=AspectMode::Wide16x9; e.SetGraphics(w); CHECK(aim(5)==467); CHECK(aim(-5)==-68);
			w.edgeAim=false; e.SetGraphics(w); CHECK(aim(5)==399); CHECK(aim(-5)==0); w.edgeAim=true; w.aspect=AspectMode::Arcade4x3; e.SetGraphics(w); CHECK(aim(5)==399); CHECK(!GraphicsConfig::Make(Preset::Purist1994).edgeAim); p.gun[0]={}; }
	}
	if(part(6)){ // widescreen: the list extends beyond the playfield, and 4:3 restores the original clip window
		GraphicsConfig g=GraphicsConfig::Make(Preset::UltraModern); e.SetGraphics(g); cheat([](auto&){}); e.JumpToArea(5); e.RunFrames(400,p);
		SceneBuilder sb(roms.gfx); int lo=999,hi=0; for(int i=0;i<60;i++){e.RunFrames(1,p);for(auto&f:e.Poll().fresh)sb.Push(f);for(auto&s:sb.Build(0.5f,g)){lo=std::min(lo,int(s.x));hi=std::max(hi,int(s.x+s.w));}} std::printf("      sprite range %d..%d\n",lo,hi); CHECK(lo<=-68); CHECK(hi>=468);
		{ const auto& r=sb.RowPens(); int n=0; for(int y=32;y<254;y++)n+=r[size_t(y)]!=0; const auto&f=*sb.Current(); std::printf("      rows with a background colour: %d\n",n); CHECK(n==222); CHECK(f.pal[r[40]&0x7fff]!=f.pal[r[250]&0x7fff]); }
		{ long lit=0; const auto&f=*sb.Current(); for(int y=0;y<f.height;y++)for(int x=0;x<f.width;x++)lit+=f.pal[f.pix[size_t(y*512+x)]&0x7fff]!=0; CHECK(f.width==400&&f.height==254&&lit>50000); }
		e.SetGraphics(GraphicsConfig::Make(Preset::Purist1994)); e.RunFrames(3,p); CHECK(rd(map::ClipX0)==0); CHECK(rd(map::ClipX1)==399);
		// the scanner finds the energy variable the way a player would
		RamWatch w; cheat([](auto&){}); e.JumpToArea(1); e.RunFrames(300,p); int last=pl(0,Energy); e.WithMachine([&](XUnit&,MemoryBridge&b){w.Begin(b.Ram(),RamWatch::Width::U16);w.Narrow(b.Ram(),RamWatch::Filter::EqualTo,uint32_t(last));});
		for(int i=0;i<400&&w.Hits().size()>1;i++){e.RunFrames(20,p);const int now=pl(0,Energy);e.WithMachine([&](XUnit&,MemoryBridge&b){w.Narrow(b.Ram(),now<last?RamWatch::Filter::Decreased:RamWatch::Filter::Unchanged);});last=now;if(now<90)break;}
		bool found=false;for(auto o:w.Hits())found|=RamWatch::ToBitAddr(o)==map::Player[0]+Energy; std::printf("      scanner: %zu candidates left\n",w.Hits().size()); CHECK(found&&w.Hits().size()<10);
	}
	e.Stop(); std::filesystem::remove(nv); std::printf("part %d: %s (%d failed)\n",only,fails?"FAILED":"ALL PASSED",fails); return fails!=0;
}