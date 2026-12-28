// GameMap.hpp - Revolution X (Midway 1994), program revision 2.0.
//
// All addresses are TMS34020 *bit* addresses. They were found and tested against the running program; nothing here was
// copied from a cheat list. The game copies its program to RAM at 0x20800000; variables live below that.
#pragma once
#include <array>
#include <cstdint>
namespace rx::map {
using BitAddr = uint32_t;
inline constexpr BitAddr RamBase = 0x20000000, RamEnd = 0x21000000;   // 2 MiB work RAM

// ---- player structures (static, one per player) ----------------------------------------------
inline constexpr std::array<BitAddr,3> Player{ 0x203f2d70, 0x203f33d0, 0x203f3a30 };   // stride 0x660
namespace player {                                                     // 16-bit fields
	inline constexpr BitAddr Score    = 0x040;   // 32 bits
	inline constexpr BitAddr GunX     = 0x0D0;   // 0..399, screen space
	inline constexpr BitAddr GunY     = 0x0E0;
	inline constexpr BitAddr Energy   = 0x100;   // 187 = full, 0 = not playing
	inline constexpr BitAddr GunPower = 0x110;   // 220 = cool, drops while firing
	inline constexpr BitAddr Cds      = 0x120;   // 25 at game start
	inline constexpr BitAddr Shield   = 0x380;   // ticks of invulnerability left; counts down after joining
}
inline constexpr uint16_t EnergyMax=187, GunPowerMax=220, CdsMax=25;

// ---- game flow --------------------------------------------------------------------------------
inline constexpr BitAddr Scene = 0x203f4d20;     // counts the scenes inside an area
struct AreaInfo { int id; const char *name,*nameNl; };
// The order of the cabinet's own "starting wave" setting.
inline constexpr std::array<AreaInfo,6> Areas{{ {1,"1 - Los Angeles, Club X","1 - Los Angeles, Club X"},{2,"2 - Helicopter flight","2 - Helikoptervlucht"},{3,"3 - The Amazon","3 - De Amazone"},
	{4,"4 - Pacific Rim","4 - Verre Oosten"},{5,"5 - The Middle East","5 - Midden-Oosten"},{6,"6 - Wembley Stadium (finale)","6 - Wembley Stadium (finale)"} }};

// ---- battery-backed CMOS (byte index) ----------------------------------------------------------
inline constexpr uint32_t CmosCredits=0x9c2, CmosCreditsCheck=0x9c9;                          // value and one's complement
inline constexpr uint32_t CmosVolume=0x1073, CmosStartWave=0x107b, CmosAdjustSum=0x10d8;      // adjustments; the sum drops by one for every step up

// ---- renderer: object clip window ----------------------------------------------------------------
inline constexpr BitAddr ClipX0=0x2001c860, ClipX1=0x2001c880;        // 0 and 399
inline constexpr int PlayfieldW=400, PlayfieldH=254;

// ---- pictures the host treats specially (bit address in the graphics ROM) ---------------------------
inline constexpr std::array<uint32_t,3> CrosshairGfx{0x75f56dc,0x75f60b6,0x75f6bd4};
inline constexpr uint32_t LifeBarGfx=0x2f504cd;                                                // 131 wide, one per player at x 0, 134 and 268
inline constexpr uint32_t HitGfx=0x2fcaf62;                                                    // the word HIT above a life bar
inline constexpr std::array<uint32_t,3> CockpitGfx{0x0015162,0x0017918,0x0017912};             // window frame of the helicopter
inline constexpr int PanelRows=23, Panel2=134, Panel3=267;                                     // status panels: player 2 starts at 134, player 3 at 267
} // namespace rx::map