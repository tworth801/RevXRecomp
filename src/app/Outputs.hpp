// Outputs.hpp - recoil signals for cabinet builders, in the text protocol of MAME's network output: lines "name = value" that end with \r,
// on TCP port 8000. Programs such as Hook of the Reaper and MAMEHooker read it. Only this PC can connect.
#pragma once
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
namespace rx {
class Outputs {
public:
	static constexpr uint16_t Port=8000;
	enum class State { Off, Listening, PortInUse };
	~Outputs(){ Enable(false); }
	void Enable(bool on,uint16_t port=Port);          // off: everything back to 0, "mame_stop = 1" and the connections close
	void SetPulse(int ticks){ pulse_=ticks; }         // how long one shot keeps the signal on, in game ticks of 18 ms
	void Tick(const std::array<bool,3>& recoil);      // simulation thread, once per game tick
	[[nodiscard]] State Current() const { return state_; }
	[[nodiscard]] int Clients() const { return clients_; }
private:
	void Run(std::stop_token st); void Set(size_t player,bool on); void Send(const std::string& s); void Drop();   // the last three: with mx_ held
	std::mutex mx_; std::jthread th_; std::vector<uintptr_t> listen_,socks_; std::atomic<State> state_{State::Off}; std::atomic<int> clients_{0},pulse_{1};
	std::array<bool,3> last_{},on_{}; std::array<int,3> left_{}; std::chrono::steady_clock::time_point tick_{};
};
}
