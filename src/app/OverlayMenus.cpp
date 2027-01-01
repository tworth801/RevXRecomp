// OverlayMenus.cpp - the settings menu (F1, ESC or the controller), the RAM scanner and the status line.
#include "OverlayMenus.hpp"
#include "imgui.h"
#include "lang.hpp"
#include <cfloat>
#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>
namespace rx {
static ImFont *regular=nullptr,*bold=nullptr;
void ApplyStyle(float k){
	ImGuiStyle s; ImGui::StyleColorsDark(&s); s.WindowRounding=6;s.FrameRounding=4;s.GrabRounding=4;s.TabRounding=4;s.WindowPadding={14,12};s.ItemSpacing={8,7};s.FramePadding={8,5};
	auto c=s.Colors;const ImVec4 red{0.55f,0.20f,0.72f,1},dim{0.25f,0.10f,0.34f,1};c[ImGuiCol_WindowBg]={0.05f,0.055f,0.065f,0.94f};c[ImGuiCol_TitleBgActive]=dim;c[ImGuiCol_CheckMark]={1,0.78f,0.36f,1};c[ImGuiCol_SliderGrab]=red;c[ImGuiCol_SliderGrabActive]={0.72f,0.32f,0.92f,1};c[ImGuiCol_Button]=dim;c[ImGuiCol_ButtonHovered]=red;c[ImGuiCol_ButtonActive]={0.72f,0.32f,0.92f,1};c[ImGuiCol_Header]=dim;c[ImGuiCol_HeaderHovered]=red;c[ImGuiCol_FrameBg]={0.19f,0.20f,0.23f,1};c[ImGuiCol_TableHeaderBg]={0.14f,0.15f,0.17f,1};c[ImGuiCol_FrameBgHovered]={0.24f,0.14f,0.31f,1};c[ImGuiCol_Tab]=dim;c[ImGuiCol_TabHovered]=red;c[ImGuiCol_TabSelected]=red;
	s.ScaleAllSizes(k); s.FontSizeBase=18; s.FontScaleDpi=k; ImGui::GetStyle()=s;
}
static void ScannerTab(EngineLoop& e){
	static int width=1,arg=0;static char label[32]="";static uint32_t addr=0x203F2D70; static const RamWatch::Width W[]={RamWatch::Width::U8,RamWatch::Width::U16,RamWatch::Width::U32};
	ImGui::TextWrapped(tr("Start a scan, make something happen (get hit, for example) and filter on what changed. Repeat until few addresses are left.","Begin een scan, laat iets gebeuren (bijv. geraakt worden) en filter op wat er veranderde. Herhaal tot er weinig adressen overblijven."));
	ImGui::SetNextItemWidth(ImGui::GetFontSize()*6);ImGui::Combo(tr("width","breedte"),&width,"8-bit\0" "16-bit\0" "32-bit\0");ImGui::SameLine();
	e.WithMachine([&](XUnit&,MemoryBridge& m){ auto&w=e.watch;
		if(ImGui::Button(tr("New scan","Nieuwe scan")))w.Begin(m.Ram(),W[width]); if(w.Active()){ using F=RamWatch::Filter; auto b=[&](const char*n,F f){if(ImGui::Button(n))w.Narrow(m.Ram(),f,uint32_t(arg));ImGui::SameLine();}; b(tr("Decreased","Gedaald"),F::Decreased);b(tr("Increased","Gestegen"),F::Increased);b(tr("Changed","Veranderd"),F::Changed);b(tr("Unchanged","Gelijk"),F::Unchanged);ImGui::NewLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize()*6);ImGui::InputInt(tr("value","waarde"),&arg);ImGui::SameLine();b(tr("Equals value","Is waarde"),F::EqualTo);b(tr("Decreased by","Daalde met"),F::DecreasedBy);ImGui::NewLine(); ImGui::Text(tr("%zu candidates","%zu kandidaten"),w.Hits().size());
			if(ImGui::BeginChild("hits",{0,ImGui::GetFontSize()*9},ImGuiChildFlags_Borders)){int k=0;for(uint32_t o:w.Hits()){if(++k>200){ImGui::TextDisabled(tr("(first 200)","(eerste 200)"));break;}ImGui::PushID(int(o));ImGui::Text("%08X  = %u",RamWatch::ToBitAddr(o),RamWatch::Get(m.Ram(),o,w.CurrentWidth()));ImGui::SameLine();if(ImGui::SmallButton(tr("Watch","Volg")))w.watches.push_back({RamWatch::ToBitAddr(o),w.CurrentWidth(),"",{}});ImGui::PopID();}}ImGui::EndChild(); }
		ImGui::SeparatorText(tr("Watch list","Volglijst")); ImGui::SetNextItemWidth(ImGui::GetFontSize()*7);ImGui::InputScalar("##a",ImGuiDataType_U32,&addr,nullptr,nullptr,"%08X",ImGuiInputTextFlags_CharsHexadecimal);ImGui::SameLine();ImGui::SetNextItemWidth(ImGui::GetFontSize()*9);ImGui::InputTextWithHint("##l",tr("name","naam"),label,32);ImGui::SameLine();if(ImGui::Button(tr("Add","Toevoegen"))){w.watches.push_back({addr&~7u,W[width],label,{}});label[0]=0;}
		for(size_t i=0;i<w.watches.size();i++){auto&t=w.watches[i];ImGui::PushID(int(i)+100000);const uint32_t off=(t.addr-map::RamBase)>>3;const bool ok=t.addr>=map::RamBase&&off+uint32_t(t.width)<=m.Ram().size();const uint32_t v=ok?RamWatch::Get(m.Ram(),off,t.width):0;bool fz=t.frozen.has_value();if(ImGui::Checkbox(tr("freeze","vast"),&fz)){if(fz)t.frozen=v;else t.frozen.reset();}ImGui::SameLine();ImGui::Text(ok?"%08X %-12s %u (0x%X)":tr("%08X %-12s outside RAM","%08X %-12s buiten RAM"),t.addr,t.label.c_str(),v,v);ImGui::SameLine();const bool del=ImGui::SmallButton("x");ImGui::PopID();if(del){w.watches.erase(w.watches.begin()+ptrdiff_t(i));break;}} });
}

void LoadFonts(){
	// Windows' own Segoe UI, like the rest of the system; the scalable font inside ImGui when it is missing (Wine).
	auto& io=ImGui::GetIO(); const char* win=std::getenv("WINDIR"); const std::filesystem::path dir=std::filesystem::path(win?win:"C:/Windows")/"Fonts"; std::error_code ec;
	auto load=[&](const char* f)->ImFont*{ const auto p=dir/f; if(!std::filesystem::exists(p,ec))return nullptr; ImFontConfig c; c.Flags|=ImFontFlags_NoLoadError; const auto u=p.u8string(); return io.Fonts->AddFontFromFileTTF(std::string(u.begin(),u.end()).c_str(),0,&c); };
	regular=load("segoeui.ttf"); if(!regular)regular=io.Fonts->AddFontDefaultVector(); bold=load("segoeuib.ttf"); if(!bold)bold=regular; io.FontDefault=regular;
}

namespace {
struct Row {
	std::string label,value,help; bool head=false,info=false,sub=false;
	std::function<void(int)> step;            // -1 / +1: previous or next value
	std::function<void()> press;              // actions; without it, OK means step(+1)
	float frac=-1; std::function<void(float)> set;   // sliders: 0..1
};
struct Rows {
	std::vector<Row> v; bool changed=false;
	void Head(const char* t){ Row r; r.label=t; r.head=true; v.push_back(std::move(r)); }
	void Info(std::string l,std::string val={}){ Row r; r.label=std::move(l); r.value=std::move(val); r.info=true; v.push_back(std::move(r)); }
	Row& Item(const char* l,const char* help){ Row r; r.label=l; r.help=help; v.push_back(std::move(r)); return v.back(); }
	Row& Toggle(const char* l,bool& b,const char* help=""){ auto& r=Item(l,help); r.value=b?tr("On","Aan"):tr("Off","Uit"); r.step=[this,&b](int){b=!b;changed=true;}; return r; }
	template<class E> Row& Choice(const char* l,E& e,std::vector<const char*> names,const char* help=""){ auto& r=Item(l,help); const int n=int(names.size()); r.value=names[size_t(std::clamp(int(e),0,n-1))]; r.step=[this,&e,n](int d){e=E((int(e)+d+n)%n);changed=true;}; return r; }
	Row& Slider(const char* l,float& f,float lo,float hi,float inc,const char* fmt="%.2f",float shown=1,const char* help=""){ auto& r=Item(l,help); char b[32]; std::snprintf(b,32,fmt,double(f*shown)); r.value=b; r.frac=(f-lo)/(hi-lo);
		auto snap=[=,this,&f](float x){f=std::clamp(lo+std::round((x-lo)/inc)*inc,lo,hi);changed=true;}; r.step=[snap,&f,inc](int d){snap(f+float(d)*inc);}; r.set=[snap,lo,hi](float t){snap(lo+t*(hi-lo));}; return r; }
	Row& Action(const char* l,std::function<void()> f,const char* help=""){ auto& r=Item(l,help); r.press=std::move(f); return r; }
};
}
static const char* ActionName(int a){ switch(a){case PadFire:return tr("Shoot","Schieten");case PadBomb:return tr("Throw CD","CD gooien");case PadStart:return "Start";case PadCoin:return tr("Insert coin","Munt inwerpen");default:return tr("Open this menu","Dit menu openen");} }

static const char* GunActionName(int a){ return ActionName(a==GunFire?PadFire:a==GunBomb?PadBomb:a==GunStart?PadStart:PadCoin); }
static void GunRows(Rows& m,Config& c,Guns& guns,const Outputs& out,UiState& ui){
	auto& i=c.input; const int p=ui.gunPlayer; auto& g=i.guns[size_t(p)]; const auto& devs=guns.Devices(); const auto* now=guns.DeviceOf(p);
	m.Head(tr("Arcade guns (analog joysticks)","Arcadeguns (analoge joysticks)"));
	m.Choice(tr("Gun of","Gun van"),ui.gunPlayer,{tr("Player 1","Speler 1"),tr("Player 2","Speler 2"),tr("Player 3","Speler 3")},tr("The lines below are about the gun of this player.","De regels hieronder gaan over de gun van deze speler."));
	m.Action(tr("Set up this gun","Deze gun instellen"),[&guns,p]{guns.Setup(p,double(SDL_GetTicksNS())*1e-9);},tr("For mounted guns that Windows sees as a joystick. Pull the trigger, then shoot three targets: the game finds the gun, its axes and its range by itself.","Voor vaste guns die Windows als joystick ziet. Haal de trekker over en schiet op drie doelen: het spel vindt zelf de gun, de assen en het bereik."));
	{ auto& r=m.Item(tr("Device","Apparaat"),tr("Choose the device by hand, or Off for no arcade gun.","Kies het apparaat met de hand, of Uit voor geen arcadegun.")); r.value=!g.On()?tr("Off","Uit"):now?g.name:g.name+tr(" (not connected)"," (niet aangesloten)");
	  r.step=[&m,&g,&devs,now](int d){ const int n=int(devs.size())+1; const int at=now?int(now-devs.data())+1:0,to=(at+d+n)%n; if(!to)g=GunMap{}; else Guns::Assign(g,devs[size_t(to-1)]); m.changed=true; }; }
	if(g.On()){
		if(const auto* q=guns.ForPlayer(p))m.Info(tr("Aims at","Richt op"),std::to_string(int(std::lround(q->x*100)))+"% / "+std::to_string(int(std::lround(q->y*100)))+"%");
		const int axes=now&&now->h?std::max(1,SDL_GetNumJoystickAxes(now->h)):8;
		auto axis=[&](const char* l,int& a,size_t lo,const char* turn){ auto& r=m.Item(l,tr("Changing this by hand sets the full range again. Use Set up this gun to fit it to the screen.","Met de hand wijzigen zet het volledige bereik terug. Gebruik Deze gun instellen om het op het scherm af te stemmen.")); r.sub=true; r.value=tr("Axis ","As ")+std::to_string(a+1); r.step=[&m,&g,&a,lo,axes](int d){a=(a+d+axes)%axes;g.range[lo]=-32768;g.range[lo+1]=32767;m.changed=true;};
			auto& t=m.Item(turn,""); t.sub=true; t.value=g.range[lo]>g.range[lo+1]?tr("On","Aan"):tr("Off","Uit"); t.step=[&m,&g,lo](int){std::swap(g.range[lo],g.range[lo+1]);m.changed=true;}; };
		axis(tr("Left and right","Links en rechts"),g.axisX,0,tr("Swap left and right","Links en rechts omdraaien")); axis(tr("Up and down","Omhoog en omlaag"),g.axisY,2,tr("Swap up and down","Omhoog en omlaag omdraaien"));
		for(int a=0;a<GunActions;a++){ auto& b=m.Item(GunActionName(a),tr("Select this and press the button on the gun or the cabinet. Left or right clears it. Esc cancels.","Kies dit en druk op de knop van de gun of de kast. Links of rechts maakt leeg. Esc annuleert.")); b.sub=true; const int n=g.buttons[size_t(a)];
			b.value=ui.bindGun==a?tr("Press a button...","Druk op een knop..."):n<0?tr("None","Geen"):tr("Button ","Knop ")+std::to_string(n+1); b.press=[&ui,a]{ui.bindGun=a;}; b.step=[&m,&g,a](int){g.buttons[size_t(a)]=-1;m.changed=true;}; } }
	m.Head(tr("Recoil of real guns","Terugslag van echte guns"));
	m.Toggle(tr("Send recoil signals","Terugslagsignalen sturen"),i.recoilOut,tr("For programs such as Hook of the Reaper or MAMEHooker on this PC: P1_CtmRecoil and Player1_Gun_Recoil (also 2 and 3) on TCP port 8000, as game revx.","Voor programma's als Hook of the Reaper of MAMEHooker op deze pc: P1_CtmRecoil en Player1_Gun_Recoil (ook 2 en 3) op TCP-poort 8000, als spel revx."));
	if(i.recoilOut){ m.Info(tr("Connection","Verbinding"),out.Current()==Outputs::State::PortInUse?tr("port 8000 is in use by another program","poort 8000 is bezet door een ander programma"):out.Clients()?std::to_string(out.Clients())+tr(" connected"," verbonden"):tr("waiting for a program","wacht op een programma"));
		static const char* ms[]={"18 ms","37 ms","55 ms"}; auto& r=m.Item(tr("Pulse length","Lengte van de puls"),tr("How long each shot keeps the signal on. 18 ms is what the cabinet did. Longer is stronger, but warms the coil more.","Hoe lang elk schot het signaal aan laat. De kast deed 18 ms. Langer is sterker, maar maakt de spoel warmer.")); r.sub=true; r.value=ms[i.recoilPulse-1]; r.step=[&m,&i](int d){i.recoilPulse=(i.recoilPulse-1+d+3)%3+1;m.changed=true;}; }
}
// The setup of a gun covers the whole window, because the targets have to be where the gun points.
static void DrawGunSetup(const Guns& guns){
	const auto ds=ImGui::GetIO().DisplaySize; const float k=std::max(0.5f,std::min(ds.x/1000,ds.y/720)); auto* d=ImGui::GetForegroundDrawList(); d->AddRectFilled({0,0},ds,IM_COL32(8,9,14,235));
	const auto st=guns.Current(); auto line=[&](ImFont* f,float size,float y,ImU32 col,const std::string& s){const float w=f->CalcTextSizeA(size,FLT_MAX,0,s.c_str()).x;d->AddText(f,size,{std::floor((ds.x-w)/2),std::floor(y)},col,s.c_str());};
	line(bold,30*k,ds.y*0.40f,IM_COL32(255,255,255,255),tr("Gun of player ","Gun van speler ")+std::to_string(guns.Player()+1)); const bool first=st==Guns::Step::Trigger;
	line(regular,22*k,ds.y*0.40f+48*k,IM_COL32(255,200,92,255),first?tr("Pull the trigger of this gun.","Haal de trekker van deze gun over."):tr("Aim at the target and pull the trigger.","Richt op het doel en haal de trekker over."));
	if(guns.Failed())line(regular,18*k,ds.y*0.40f+84*k,IM_COL32(255,140,120,255),tr("The gun hardly moved. Please try again.","De gun bewoog bijna niet. Probeer het opnieuw."));
	line(regular,16*k,ds.y*0.40f+116*k,IM_COL32(140,146,160,255),tr("Esc cancels. It also stops after 30 seconds without a shot.","Esc annuleert. Het stopt ook na 30 seconden zonder schot."));
	if(!first){ const float a=Guns::Inset; const ImVec2 at{ds.x*(st==Guns::Step::TopLeft?a:1-a),ds.y*(st==Guns::Step::BottomRight?1-a:a)}; const ImU32 c=IM_COL32(178,74,226,255); d->AddCircle(at,34*k,c,0,4*k); d->AddCircle(at,18*k,IM_COL32(255,255,255,255),0,3*k); d->AddCircleFilled(at,5*k,IM_COL32(255,200,92,255)); }
}

static void PictureRows(Rows& m,Config& c,const Renderer& r,UiState& ui){
	auto& g=c.gfx;
	m.Head(tr("Presets","Voorkeuzes"));
	m.Action(tr("Purist 1994","Puristisch 1994"),[&]{g=GraphicsConfig::Make(Preset::Purist1994);m.changed=true;},tr("The original arcade picture, pixel for pixel. Shortcut: F2.","Het originele kastbeeld, pixel voor pixel. Sneltoets: F2."));
	m.Action(tr("Ultra modern","Ultra modern"),[&]{const auto h=g.hdr;g=GraphicsConfig::Make(Preset::UltraModern);g.hdr=h;m.changed=true;},tr("Widescreen, smooth motion and all improvements. Shortcut: F3.","Breedbeeld, vloeiende beweging en alle verbeteringen. Sneltoets: F3."));
	m.Head(tr("Screen","Scherm"));
	m.Choice(tr("Aspect ratio","Beeldverhouding"),g.aspect,{tr("4:3 (original)","4:3 (origineel)"),"16:9","21:9"},tr("Widescreen shows more of the level. Nothing is stretched.","Breedbeeld laat meer van het level zien. Er wordt niets uitgerekt."));
	if(g.aspect!=AspectMode::Arcade4x3){
		m.Toggle(tr("Continue backgrounds","Achtergrond doortrekken"),g.edgeFill,tr("Sky, ground and the helicopter window run on to the edges of the screen instead of stopping at the old 4:3 edge.","Lucht, grond en het helikopterraam lopen door tot de schermrand in plaats van te stoppen bij de oude 4:3-rand.")).sub=true;
		m.Toggle(tr("Life and score at the screen edge","Levens en score aan de schermrand"),g.hudEdges).sub=true;
		m.Toggle(tr("Shoot in the extra edges","Schieten in de randen"),g.edgeAim,tr("Hit what is in the extra picture on both sides. The cabinet could not do that; it makes the game a little easier.","Je kunt ook raken wat in de extra beeldranden staat. Dat kon op de kast niet en maakt het spel iets makkelijker.")).sub=true; }
	auto& fs=m.Toggle(tr("Full screen","Volledig scherm"),c.input.fullscreen,tr("Shortcut: F11 or Alt+Enter.","Sneltoets: F11 of Alt+Enter.")); fs.step=[&ui](int){ui.toggleFullscreen=true;};
	m.Toggle(tr("Whole scaling factors only","Alleen hele schaalfactoren"),g.integerScaling);
	m.Toggle(tr("Lit border (bezel)","Verlichte rand (bezel)"),g.bezel,tr("For your own border, put bezel.dds next to the program.","Eigen rand: zet bezel.dds naast het programma."));
	m.Head(tr("Motion","Beweging"));
	m.Toggle(tr("Smooth motion","Vloeiende beweging"),g.interpolation,tr("Draws steps between two game ticks of 54.7 Hz. Costs one tick (18 ms) of extra picture delay; your crosshair always follows at once.","Tekent tussenstappen tussen twee speltikken van 54,7 Hz. Kost een tik (18 ms) extra beeldvertraging; je richtkruis volgt altijd direct."));
	m.Toggle("VSync",g.vsync,r.TearingAvailable()?"":tr("Tearing / VRR is not available on this system.","Tearing / VRR is op dit systeem niet beschikbaar."));
	static constexpr int fps[]={0,60,90,120,144,165,240,360}; auto& lim=m.Item(tr("Frame rate limit","Maximale beeldsnelheid"),""); lim.value=g.fpsLimit?std::to_string(g.fpsLimit)+" fps":tr("None","Geen");
	lim.step=[&m,&g](int d){const int n=int(std::size(fps));int i=0;while(i<n-1&&fps[i]<g.fpsLimit)i++;g.fpsLimit=fps[(i+d+n)%n];m.changed=true;};
	m.Head(tr("Sharpness and colour","Scherpte en kleur"));
	m.Choice(tr("Sprite scaling","Schaling van sprites"),g.filter,{tr("Blocks (original)","Blokjes (origineel)"),tr("Sharp","Scherp"),tr("Smooth","Vloeiend")});
	m.Slider(tr("Render scale","Renderschaal"),g.renderScale,0.5f,2,0.05f,"%.0f%%",100,tr("Internal resolution compared with the window.","Interne resolutie ten opzichte van het venster."));
	m.Toggle(tr("Smooth colour gradients","Vloeiende kleurverlopen"),g.deband); if(g.deband)m.Slider(tr("Strength","Sterkte"),g.debandStrength,0,1,0.05f,"%.0f%%",100).sub=true;
	m.Toggle(tr("Glow","Gloed"),g.bloom); if(g.bloom)m.Slider(tr("Strength","Sterkte"),g.bloomStrength,0,1.5f,0.05f,"%.0f%%",100).sub=true;
	m.Toggle(tr("Colour correction","Kleurcorrectie"),g.grading); if(g.grading){ m.Slider(tr("Saturation","Verzadiging"),g.saturation,0,2,0.02f).sub=true; m.Slider("Contrast",g.contrast,0.5f,2,0.02f).sub=true; m.Slider("Gamma",g.gamma,0.5f,2,0.02f).sub=true; }
	m.Head(tr("Aiming and comfort","Richten en comfort"));
	m.Choice(tr("Crosshair","Richtkruis"),g.crosshair,{tr("Original (sprite)","Origineel (sprite)"),tr("Cross","Kruis"),tr("Dot","Punt"),tr("Circle","Cirkel"),tr("Hidden","Verborgen")});
	if(g.crosshair!=Crosshair::GameSprite&&g.crosshair!=Crosshair::Hidden)m.Slider(tr("Size","Grootte"),g.crosshairSize,0.3f,3,0.1f,"%.1f").sub=true;
	m.Choice(tr("Screen flashes","Schermflitsen"),g.flash,{tr("Original","Origineel"),tr("Reduced","Gedempt"),tr("Muzzle flash only (OLED)","Alleen mondingsvlam (OLED)")});
	m.Head("HDR");
	m.Choice(tr("Output","Uitvoer"),g.hdr,{tr("Off (SDR)","Uit (SDR)"),"scRGB (16-bit)","HDR10 (10-bit)"},r.HdrAvailable()?"":tr("Turn on HDR for this screen in Windows first.","Zet eerst HDR aan in Windows voor dit scherm."));
	if(g.hdr!=HdrMode::Off){ m.Slider(tr("Brighten explosions and lights","Oplichten van explosies en lampen"),g.hdrBoost,0,1,0.05f,"%.0f%%",100).sub=true; m.Slider(tr("Paper white","Papierwit"),g.paperWhite,80,500,10,"%.0f nits").sub=true; m.Slider(tr("Peak","Piek"),g.peakNits,200,2000,50,"%.0f nits").sub=true; }
	m.Head(tr("Old monitor","Oude monitor"));
	m.Toggle(tr("CRT look","CRT-beeld"),g.crt); if(g.crt){ m.Slider("Scanlines",g.scanlines,0,1,0.05f,"%.0f%%",100).sub=true; m.Slider(tr("Mask","Masker"),g.mask,0,1,0.05f,"%.0f%%",100).sub=true; m.Slider(tr("Curvature","Bolling"),g.curvature,0,0.5f,0.02f).sub=true; }
	m.Slider(tr("Cabinet mirror","Kastspiegel"),g.mirrorGlass,0,1,0.05f,"%.0f%%",100);
	m.Head(tr("HD sprites","HD-sprites"));
	m.Toggle(tr("Use replacements","Vervangingen gebruiken"),g.hdSprites,tr("Uses the pictures in the hd folder.","Gebruikt de plaatjes in de map hd.")).value+=" ("+std::to_string(r.HdCount())+")";
	m.Action(tr("Export the sprites on screen","Exporteer sprites in beeld"),[&]{ui.exportSprites=true;},tr("Writes templates to the hd_export folder.","Schrijft sjablonen naar de map hd_export."));
	m.Action(tr("Reload shaders","Shaders herladen"),[&]{ui.reloadShaders=true;},tr("Shortcut: F5.","Sneltoets: F5."));
}

void DrawMenu(Config& c,EngineLoop& e,const Renderer& r,const Pads& pads,Guns& guns,const Outputs& out,UiState& ui,const MenuInput& in){
	if(!ui.menu||ui.scanner)return; if(guns.Current()!=Guns::Step::Idle){DrawGunSetup(guns);return;}
	CheatState cheats; e.WithMachine([&](XUnit&,auto&){cheats=e.cheats;}); int jump=0; bool reset=false,input=false,game=false; const int lastTab=ui.tab;
	ui.tab=(ui.tab+in.nextTab-in.prevTab+TabCount*8)%TabCount; const int shown=ui.tab;   // a click on another page takes effect next frame
	Rows m,mc,mi,mg;                                         // one 'changed' flag per kind of setting
	const char* tabs[TabCount]={"Cheats",tr("Picture","Beeld"),tr("Game","Spel"),tr("Controls","Besturing"),tr("Sound","Geluid")}; Rows* rows=&m;
	switch(ui.tab){
	case TabCheats: { rows=&mc;
		auto who=[&](const char* l,bool PlayerCheats::*f){ auto& p=cheats.player; int v=0; for(int q=0;q<3;q++)v|=int(p[size_t(q)].*f)<<q; auto& row=mc.Item(l,"");
			const char* names[]={tr("Off","Uit"),tr("Player 1","Speler 1"),tr("Player 2","Speler 2"),tr("Players 1 and 2","Speler 1 en 2"),tr("Player 3","Speler 3"),tr("Players 1 and 3","Speler 1 en 3"),tr("Players 2 and 3","Speler 2 en 3"),tr("All players","Alle spelers")}; row.value=names[v];
			row.step=[&mc,&p,f,v](int d){ static constexpr int order[]={0,1,2,4,7,3,5,6}; int at=0; while(order[at]!=v)at++; const int n=order[(at+d+8)%8]; for(int q=0;q<3;q++)p[size_t(q)].*f=n>>q&1; mc.changed=true; }; };
		mc.Head(tr("Players","Spelers")); who(tr("Unlimited energy","Onbeperkte energie"),&PlayerCheats::energy); who(tr("Unlimited gun power","Onbeperkte munitie (gunpower)"),&PlayerCheats::gunPower); who(tr("Unlimited CDs","Onbeperkte cd's"),&PlayerCheats::cds);
		mc.Toggle(tr("Unlimited continues (always 9 credits)","Onbeperkt doorgaan (altijd 9 credits)"),cheats.credits,tr("Not needed with Free Play.","Niet nodig met Free Play."));
		mc.Head(tr("Level select","Level kiezen")); const auto& st=map::Areas[size_t(std::clamp(ui.pickArea,1,6)-1)];
		auto& lv=mc.Item("Level",""); lv.value=tr(st.name,st.nameNl); lv.step=[&](int d){ui.pickArea=(ui.pickArea-1+d+6)%6+1; if(cheats.startArea!=1)cheats.startArea=ui.pickArea; mc.changed=true;};
		mc.Action(tr("Start this level now","Dit level nu starten"),[&]{jump=ui.pickArea;},tr("Restarts the cabinet and begins in this level.","Herstart de kast en begint direct in dit level."));
		auto& also=mc.Item(tr("Normal start also begins here","Gewone start begint ook hier"),""); also.value=cheats.startArea!=1?tr("On","Aan"):tr("Off","Uit"); also.step=[&](int){cheats.startArea=cheats.startArea!=1?1:ui.pickArea;mc.changed=true;};
		mc.Head(tr("Advanced","Gevorderd")); mc.Action(tr("RAM scanner","RAM-scanner"),[&]{ui.scanner=true;},tr("Find and freeze values in the game's memory. Works best with a mouse.","Zoek waarden in het spelgeheugen en zet ze vast. Gaat het handigst met een muis.")); break; }
	case TabPicture: PictureRows(m,c,r,ui); break;
	case TabGame: rows=&mg;
		mg.Head(tr("Cabinet","Kast"));
		mg.Toggle("Free Play",c.game.freePlay,tr("On: just press Start. Off: insert coins first. If the game does not follow at once, choose Restart game.","Aan: alleen op Start drukken. Uit: eerst munten inwerpen. Neemt het spel dit niet meteen over, kies dan Spel herstarten."));
		mg.Toggle(tr("Skip the power-on test","Zelftest bij het opstarten overslaan"),c.game.skipTest,tr("The cabinet tests its memory for nine seconds. On: this happens quickly in the background.","De kast test negen seconden lang zijn geheugen. Aan: dat gebeurt snel op de achtergrond."));
		mg.Action(tr("Restart game","Spel herstarten"),[&]{reset=true;},tr("Turns the cabinet off and on again. Scores are kept.","Zet de kast uit en weer aan. Scores blijven bewaard."));
		mg.Head(tr("Program","Programma"));
		{ auto& l=mg.Item(tr("Language","Taal"),""); l.value=c.game.dutch?"Nederlands":"English"; l.step=[&](int){c.game.dutch=!c.game.dutch;mg.changed=true;}; }
		mg.Toggle(tr("Pause while this menu is open","Pauze zolang dit menu open is"),c.game.pauseInMenu);
		mg.Toggle(tr("Show measurements","Meetwaarden tonen"),ui.overlay,tr("Shortcut: F9.","Sneltoets: F9."));
		mg.Action(tr("Resume","Verder spelen"),[&]{ui.menu=false;}); mg.Action(tr("Quit","Afsluiten"),[&]{ui.quit=true;}); break;
	case TabControls: { rows=&mi; auto& i=c.input;
		mi.Head("Controllers");
		for(int p=0;p<3;p++){ const auto* d=pads.ForPlayer(p,i.padPlayer); mi.Info(tr("Player ","Speler ")+std::to_string(p+1),(guns.ForPlayer(p)?i.guns[size_t(p)].name+(d||!p?" + ":""):std::string())+(d?Pads::Name(d)+(p?"":tr(" + mouse"," + muis")):p?guns.ForPlayer(p)?"":tr("no controller","geen controller"):tr("mouse","muis"))); }
		mi.Choice(tr("First controller plays","Eerste controller speelt"),i.padPlayer,{tr("Player 1","Speler 1"),tr("Player 2","Speler 2"),tr("Player 3","Speler 3")},tr("The controller that is used first counts as the first; the next ones play the players after it. Choose Player 2 to play together with one mouse and controllers.","De controller die het eerst gebruikt wordt, telt als eerste; de volgende horen bij de spelers erna. Kies Speler 2 om samen te spelen met een muis en controllers."));
		{ auto& s=mi.Item(tr("Aiming speed","Richtsnelheid"),""); s.value=std::to_string(i.padSpeed); s.frac=float(i.padSpeed-1)/9; s.step=[&](int d){i.padSpeed=std::clamp(i.padSpeed+d,1,10);mi.changed=true;}; s.set=[&](float t){i.padSpeed=1+int(std::lround(t*9));mi.changed=true;}; }
		mi.Slider(tr("Dead zone","Dode zone"),i.deadZone,0,0.5f,0.01f,"%.0f%%",100,tr("Raise this when the crosshair drifts by itself.","Zet dit hoger als het richtkruis uit zichzelf beweegt."));
		mi.Toggle(tr("Rumble when shooting","Trillen bij het schieten"),i.rumble);
		mi.Head(tr("Buttons","Knoppen"));
		for(int a=0;a<PadActions;a++){ auto& b=mi.Item(ActionName(a),tr("Select this and press the new button on the controller. Esc cancels.","Kies dit en druk op de nieuwe knop van de controller. Esc annuleert.")); b.value=ui.bindAction==a?tr("Press a button...","Druk op een knop..."):pads.ButtonNames(i.binds[size_t(a)]); b.press=[&ui,a]{ui.bindAction=a;}; }
		mi.Action(tr("Restore default buttons","Standaardknoppen terugzetten"),[&]{i.binds=DefaultBinds;mi.changed=true;});
		GunRows(mi,c,guns,out,ui);
		mi.Head(tr("Mouse and light gun","Muis en lightgun"));
		mi.Toggle(tr("A mouse / light gun per player","Een muis / lightgun per speler"),i.moreMice,tr("Up to three players each get their own mouse or light gun. The game then holds on to the cursor.","Tot drie spelers krijgen elk hun eigen muis of lightgun. De cursor wordt dan door het spel vastgehouden."));
		mi.Head(tr("Keyboard and mouse","Toetsenbord en muis"));
		mi.Info(tr("Aim, shoot, throw CD","Richten, schieten, cd gooien"),tr("mouse, left button, right button","muis, linkerknop, rechterknop")); mi.Info("Start",tr("1 (player 2: 2, player 3: 3)","1 (speler 2: 2, speler 3: 3)")); mi.Info(tr("Insert coin","Munt inwerpen"),tr("5 (player 2: 6, player 3: 7)","5 (speler 2: 6, speler 3: 7)")); mi.Info(tr("Pause","Pauze"),"P"); mi.Info(tr("Cabinet test menu","Testmenu van de kast"),"F10"); break; }
	default: m.Head(tr("Sound","Geluid")); m.Slider("Volume",c.input.volume,0,1,0.05f,"%.0f%%",100); m.Toggle(tr("Mute","Stil"),c.input.mute); break;
	}

	// ---- layout: everything scales with the window, so it reads the same on a laptop and on a television
	auto& io=ImGui::GetIO(); const float W=io.DisplaySize.x,H=io.DisplaySize.y,k=std::max(0.5f,std::min(W/1000,H/720)),px=20*k,rowH=32*k;
	const float pw=std::min(W,940*k),ph=std::min(H,680*k),x0=std::floor((W-pw)/2),y0=std::floor((H-ph)/2),x1=x0+pw,y1=y0+ph,pad=34*k; const float top=y0+126*k,bottom=y1-78*k,view=bottom-top;
	ImGui::SetNextWindowPos({0,0}); ImGui::SetNextWindowSize(io.DisplaySize);
	ImGui::Begin("##menu",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoNav|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBringToFrontOnFocus);
	auto* d=ImGui::GetWindowDrawList(); const ImVec2 mouse=io.MousePos; const bool moved=io.MouseDelta.x!=0||io.MouseDelta.y!=0,left=ImGui::IsMouseClicked(0),right=ImGui::IsMouseClicked(1);
	const ImU32 white=IM_COL32(255,255,255,255),text=IM_COL32(206,210,220,255),dim=IM_COL32(140,146,160,255),gold=IM_COL32(255,200,92,255),red=IM_COL32(104,38,138,255),bright=IM_COL32(178,74,226,255);
	auto width=[&](ImFont* f,float s,const std::string& t){return f->CalcTextSizeA(s,FLT_MAX,0,t.c_str()).x;};
	auto put=[&](ImFont* f,float s,float x,float y,ImU32 col,const std::string& t){d->AddText(f,s,{std::floor(x),std::floor(y)},col,t.c_str());};
	auto arrow=[&](float x,float y,float dir,ImU32 col){const float a=5*k;const ImVec2 p[3]={{x-dir*a*0.5f,y-a},{x+dir*a*0.5f,y},{x-dir*a*0.5f,y+a}};d->AddPolyline(p,3,col,0,2*k);};
	d->AddRectFilled({0,0},{W,H},IM_COL32(0,0,0,130)); d->AddRectFilled({x0,y0},{x1,y1},IM_COL32(16,18,26,244)); d->AddRectFilled({x0,y0},{x1,y0+4*k},bright);
	put(bold,32*k,x0+pad,y0+18*k,white,tr("Settings","Instellingen"));
	{ float x=x0+pad-14*k; const float y=y0+74*k,h=36*k; for(int t=0;t<TabCount;t++){ const float w=width(bold,px,tabs[t])+28*k; const bool over=mouse.x>=x&&mouse.x<x+w&&mouse.y>=y&&mouse.y<y+h; if(t==ui.tab){d->AddRectFilled({x,y},{x+w,y+h},red);}else if(over)d->AddRectFilled({x,y},{x+w,y+h},IM_COL32(52,36,64,255));
		put(bold,px,x+14*k,y+7*k,t==ui.tab?white:dim,tabs[t]); if(over&&left&&ui.bindAction<0&&ui.bindGun<0)ui.tab=t; x+=w+4*k; }
	  d->AddRectFilled({x0+pad-14*k,y+h},{x1-pad+14*k,y+h+2*k},red); }

	auto& v=rows->v; int& sel=ui.sel[size_t(shown)]; const int n=int(v.size()); auto ok=[&](int i){return !v[size_t(i)].head&&!v[size_t(i)].info;};
	if(lastTab!=ui.tab){ui.scroll=0;ui.reveal=true;}
	const bool tabClicked=ui.tab!=shown;
	if(!tabClicked&&n){
		sel=std::clamp(sel,0,n-1); auto move=[&](int dir){int i=sel;do i=(i+dir+n)%n;while(!ok(i)&&i!=sel);sel=i;ui.reveal=true;}; if(!ok(sel))move(1);
		const bool listening=ui.bindAction>=0||ui.bindGun>=0;
		if(!listening){for(int i=0;i<in.down;i++)move(1);for(int i=0;i<in.up;i++)move(-1);}
		if(ui.reveal){ const bool first=std::none_of(v.begin(),v.begin()+sel,[](const Row& q){return !q.head&&!q.info;}); const float a=first?0:float(sel)*rowH; ui.scroll=std::clamp(ui.scroll,std::min(a,float(sel+1)*rowH+(sel+1<n?rowH*0.5f:0)-view),a); ui.reveal=false; }
		if(io.MouseWheel!=0)ui.scroll-=io.MouseWheel*rowH*2;
		// The tail of a list can be plain information; let "down" on the last item show it.
		if(in.down&&std::none_of(v.begin()+sel+1,v.end(),[](const Row& q){return !q.head&&!q.info;}))ui.scroll=FLT_MAX;
		ui.scroll=std::clamp(ui.scroll,0.f,std::max(0.f,float(n)*rowH-view));
		static int drag=-1; if(!ImGui::IsMouseDown(0)||listening)drag=-1; int hot=-1;
		const float barW=170*k,vx=x1-pad; auto bar=[&]{return std::clamp((mouse.x-(vx-barW))/barW,0.f,1.f);};
		if(mouse.x>=x0&&mouse.x<x1&&mouse.y>=top&&mouse.y<bottom){const int i=int((mouse.y-top+ui.scroll)/rowH);if(i>=0&&i<n&&ok(i))hot=i;}
		if(hot>=0&&!listening&&drag<0&&(moved||left||right))sel=hot;
		std::function<void()> todo;                          // run after drawing: it may change what the rows point at
		if(!listening){ auto& s=v[size_t(sel)]; const int dir=in.right-in.left;
			if(dir&&s.step)todo=[&s,dir]{s.step(dir>0?1:-1);}; else if(in.ok)todo=[&s]{if(s.press)s.press();else if(s.step)s.step(1);};
			if(hot>=0&&(left||right)){ if(s.set&&left&&mouse.x>=vx-barW-8*k)drag=sel; else if(s.press){if(left)todo=s.press;} else if(s.step){const int q=right?-1:1;todo=[&s,q]{s.step(q);};} } if(drag==sel&&s.set&&(moved||left)){const float t=bar();todo=[&s,t]{s.set(t);};} }
		d->PushClipRect({x0,top},{x1,bottom});
		for(int i=0;i<n;i++){ const Row& q=v[size_t(i)]; const float y=top+float(i)*rowH-ui.scroll; if(y>bottom||y+rowH<top)continue; const float ty=y+(rowH-px)/2-1*k; const bool on=i==sel;
			if(q.head){put(bold,16*k,x0+pad,y+11*k,bright,q.label);continue;}
			if(on)d->AddRectFilled({x0+pad-14*k,y},{x1-pad+14*k,y+rowH},red);
			ImFont* f=on?bold:regular; put(f,px,x0+pad+(q.sub?26*k:0),ty,q.info?dim:on?white:text,q.label);
			if(q.frac>=0){ const float b=vx-barW,yc=y+rowH/2,xf=b+barW*std::clamp(q.frac,0.f,1.f); d->AddRectFilled({b,yc-3*k},{vx,yc+3*k},IM_COL32(70,74,88,255),3*k); d->AddRectFilled({b,yc-3*k},{xf,yc+3*k},on?white:gold,3*k); d->AddCircleFilled({xf,yc},7*k,on?white:gold); put(f,px,b-18*k-width(f,px,q.value),ty,on?white:gold,q.value); }
			else if(!q.value.empty()){ const bool ar=on&&q.step; const float xe=vx-(ar?16*k:0),w=width(f,px,q.value); put(f,px,xe-w,ty,q.info?dim:on?white:gold,q.value); if(ar){arrow(vx-3*k,y+rowH/2,1,white);arrow(xe-w-13*k,y+rowH/2,-1,white);} }
			else if(q.press&&on)arrow(vx-3*k,y+rowH/2,1,white); }
		d->PopClipRect();
		if(float(n)*rowH>view+1){ const float h=view*view/(float(n)*rowH),y=top+ui.scroll/(float(n)*rowH)*view; d->AddRectFilled({x1-9*k,y},{x1-5*k,y+h},IM_COL32(110,114,128,255),2*k); }
		const std::string help=v[size_t(sel)].help; d->AddRectFilled({x0+pad-14*k,bottom+4*k},{x1-pad+14*k,bottom+5*k},IM_COL32(60,64,78,255));
		if(!help.empty())d->AddText(regular,17*k,{std::floor(x0+pad),std::floor(bottom+10*k)},text,help.c_str(),nullptr,pw-2*pad);
		if(todo)todo();
	}
	if(v.empty()||tabClicked||v[size_t(std::clamp(sel,0,n-1))].help.empty()){ const auto A=pads.ButtonNames(PadBit(SDL_GAMEPAD_BUTTON_SOUTH)),B=pads.ButtonNames(PadBit(SDL_GAMEPAD_BUTTON_EAST)),L=pads.ButtonNames(PadBit(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)),R=pads.ButtonNames(PadBit(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
		put(regular,17*k,x0+pad,bottom+10*k,dim,std::string("Controller: ")+L+" / "+R+tr(" other page, left/right changes, "," andere pagina, links/rechts wijzigt, ")+A+tr(" selects, "," kiest, ")+B+tr(" closes."," sluit."));
		put(regular,17*k,x0+pad,bottom+32*k,dim,tr("Keyboard: Tab, arrows, Enter, Esc.  Mouse: click to change, right button goes back.","Toetsenbord: Tab, pijltjes, Enter, Esc.  Muis: klik om te wijzigen, rechterknop gaat terug.")); }
	ImGui::End();

	if(mc.changed)e.WithMachine([&](XUnit&,auto&){e.cheats=cheats;}); input=mi.changed; game=mg.changed;
	if(m.changed||input||game){c.gfx.Sanitize();c.input.Sanitize();ui.dirty=true;} if(in.close&&ui.bindAction<0&&ui.bindGun<0)ui.menu=false;
	if(jump){e.JumpToArea(jump);ui.menu=false;} if(reset){e.ResetGame();ui.menu=false;}
}
void DrawScanner(EngineLoop& e,UiState& ui){
	if(!ui.scanner)return; const float em=ImGui::GetFontSize(); ImGui::SetNextWindowSize({em*36,0},ImGuiCond_FirstUseEver); ImGui::SetNextWindowPos({em*2,em*2},ImGuiCond_FirstUseEver);
	if(ImGui::Begin(tr("RAM scanner###scan","RAM-scanner###scan"),&ui.scanner,ImGuiWindowFlags_AlwaysAutoResize))ScannerTab(e); ImGui::End();
}
void DrawBooting(bool first){
	const auto ds=ImGui::GetIO().DisplaySize; const float k=std::max(0.5f,std::min(ds.x/1000,ds.y/720)); auto* d=ImGui::GetForegroundDrawList(); const std::string a=first?tr("Setting up the cabinet for the first time...","De kast wordt voor het eerst ingesteld..."):tr("Starting the cabinet...","De kast start op...");
	const float w=bold->CalcTextSizeA(26*k,FLT_MAX,0,a.c_str()).x; d->AddText(bold,26*k,{std::floor((ds.x-w)/2),std::floor(ds.y*0.47f)},IM_COL32(230,220,240,255),a.c_str());
}
void DrawStatus(EngineLoop& e,const Renderer& r,UiState& ui,double now){
	const auto fl=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoFocusOnAppearing|ImGuiWindowFlags_NoSavedSettings; const auto ds=ImGui::GetIO().DisplaySize;
	if(ui.overlay){ImGui::SetNextWindowPos({ds.x-10,10},ImGuiCond_Always,{1,0});ImGui::SetNextWindowBgAlpha(0.6f);if(ImGui::Begin("##o",nullptr,fl))ImGui::Text(tr("%.0f fps   game %.2f ms/tick   tick %" PRIu64 "\n%s\n%s","%.0f fps   spel %.2f ms/tik   tik %" PRIu64 "\n%s\n%s"),ui.fps,e.simMs.load(),e.ticks.load(),r.AdapterName().c_str(),recomp_available?tr("statically recompiled","statisch gerecompileerd"):"interpreter");ImGui::End();}
	if(now<ui.statusUntil){const bool top=ui.AnyOpen();ImGui::SetNextWindowPos({ds.x*0.5f,top?ds.y*0.04f:ds.y-20},ImGuiCond_Always,{0.5f,top?0.f:1.f});if(ImGui::Begin("##s",nullptr,fl))ImGui::TextUnformatted(ui.status.c_str());ImGui::End();}
}
}
