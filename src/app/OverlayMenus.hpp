#pragma once
#include "EngineLoop.hpp"
#include "Guns.hpp"
#include "Outputs.hpp"
#include "Pads.hpp"
#include "Renderer.hpp"
namespace rx {
enum MenuTab { TabCheats, TabPicture, TabGame, TabControls, TabSound, TabCount };
// What the keyboard and the controllers ask of the menu this frame.
struct MenuInput { int up=0,down=0,left=0,right=0,ok=0,prevTab=0,nextTab=0; bool close=false; };
struct UiState { bool menu=false, scanner=false, quit=false, overlay=false, toggleFullscreen=false, reloadShaders=false, exportSprites=false, dirty=false;
	int tab=TabCheats; std::array<int,TabCount> sel{}; float scroll=0; int bindAction=-1,bindGun=-1,gunPlayer=0; int pickArea=1; bool reveal=true; std::string status; double statusUntil=0, fps=0;
	void Say(std::string s,double now){status=std::move(s);statusUntil=now+4;} [[nodiscard]] bool AnyOpen()const{return menu||scanner;} };
void LoadFonts();                                                            // once, before the first frame
void ApplyStyle(float scale);
void DrawMenu(Config& c,EngineLoop& e,const Renderer& r,const Pads& pads,Guns& guns,const Outputs& out,UiState& ui,const MenuInput& in);   // F1 / ESC / controller
void DrawScanner(EngineLoop& e,UiState& ui);                                 // RAM scanner, opened from the Cheats tab
void DrawBooting(bool firstStart);                                            // while the cabinet runs its power-on test
void DrawStatus(EngineLoop& e,const Renderer& r,UiState& ui,double now);
}
