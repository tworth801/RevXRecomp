#include "MemoryBridge.hpp"
namespace rx {
std::expected<size_t,MemError> MemoryBridge::Offset(map::BitAddr a,size_t n) const {
	if(a&7) return std::unexpected(MemError::Misaligned);
	if(a<map::RamBase || a>=map::RamEnd) return std::unexpected(MemError::OutOfRange);
	const size_t o=(a-map::RamBase)>>3; if(o+n>ram_.size()) return std::unexpected(MemError::OutOfRange);
	return o;
}
void MemoryBridge::SetAdjustment(uint32_t i,uint8_t v) {
	if(cmos_.size()<=map::CmosAdjustSum+1 || cmos_[i]==v) return;
	const uint32_t s=map::CmosAdjustSum; const auto sum=uint16_t((cmos_[s]<<8|cmos_[s+1])+cmos_[i]-v); cmos_[i]=v; cmos_[s]=uint8_t(sum>>8); cmos_[s+1]=uint8_t(sum);
}
void MemoryBridge::ApplyCheats(const CheatState& c) {
	for(size_t i=0;i<3;i++) {
		const auto base=map::Player[i]; const auto& p=c.player[i];
		// Only a player who is in the game is topped up. Writing energy into an absent player would leave
		// the game in a state it never expects (alive without having joined).
		if(Read<uint16_t>(base+map::player::Energy).value_or(0)==0) continue;
		// Refilling energy alone is not enough: several hits in one tick can add up. The game's own shield after joining keeps every hit away.
		if(p.energy) { (void)Write<uint16_t>(base+map::player::Energy,map::EnergyMax); (void)Write<uint16_t>(base+map::player::Shield,60); }
		if(p.gunPower) (void)Write<uint16_t>(base+map::player::GunPower,map::GunPowerMax);
		if(p.cds && Read<uint16_t>(base+map::player::Cds).value_or(0)<map::CdsMax) (void)Write<uint16_t>(base+map::player::Cds,map::CdsMax);
	}
	if(c.credits && cmos_.size()>map::CmosCreditsCheck && cmos_[map::CmosCredits]<9) { cmos_[map::CmosCredits]=9; cmos_[map::CmosCreditsCheck]=uint8_t(~9u); }
}
} // namespace rx