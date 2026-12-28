// MemoryBridge.hpp - bounds-checked, endian-correct access to the game's memory.
#pragma once
#include "EngineConfig.hpp"
#include "GameMap.hpp"
#include <bit>
#include <concepts>
#include <cstring>
#include <expected>
#include <span>
#include <type_traits>

namespace rx {
enum class MemError { OutOfRange, Misaligned };

template<class T> concept RamValue = std::is_trivially_copyable_v<T> && std::integral<T> && !std::same_as<T,bool> && (sizeof(T)<=4);

class MemoryBridge {
public:
	MemoryBridge(std::span<uint8_t> ram, std::span<uint8_t> cmos) : ram_(ram), cmos_(cmos) {}

	// addr is a TMS34020 bit address. The CPU itself accepts any bit offset; game variables are
	// always at least byte aligned, so a non-byte address is reported instead of silently masked.
	template<RamValue T> [[nodiscard]] std::expected<T,MemError> Read(map::BitAddr addr) const {
		auto o=Offset(addr,sizeof(T)); if(!o) return std::unexpected(o.error());
		std::array<uint8_t,sizeof(T)> b; std::memcpy(b.data(),ram_.data()+*o,sizeof(T));
		if constexpr(std::endian::native==std::endian::big) std::ranges::reverse(b);   // TMS34020 is little-endian
		return std::bit_cast<T>(b);
	}
	template<RamValue T> std::expected<void,MemError> Write(map::BitAddr addr, T v) {
		auto o=Offset(addr,sizeof(T)); if(!o) return std::unexpected(o.error());
		auto b=std::bit_cast<std::array<uint8_t,sizeof(T)>>(v);
		if constexpr(std::endian::native==std::endian::big) std::ranges::reverse(b);
		std::memcpy(ram_.data()+*o,b.data(),sizeof(T)); return {};
	}
	void ApplyCheats(const CheatState& cheats);          // once per 54.7 Hz tick
	void SetAdjustment(uint32_t index, uint8_t value);     // one of the cabinet's own settings, checksum included
	[[nodiscard]] int  Credits() const { return cmos_.size()>map::CmosCredits ? cmos_[map::CmosCredits] : 0; }
	std::span<const uint8_t> Ram() const { return ram_; }
private:
	[[nodiscard]] std::expected<size_t,MemError> Offset(map::BitAddr a,size_t n) const;
	std::span<uint8_t> ram_; std::span<uint8_t> cmos_;
};
} // namespace rx
