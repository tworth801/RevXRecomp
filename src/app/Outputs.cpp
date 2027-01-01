#include "Outputs.hpp"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
namespace rx {
using namespace std::chrono;
static SOCKET Listen(int family,uint16_t port){
	SOCKET s=socket(family,SOCK_STREAM,IPPROTO_TCP); if(s==INVALID_SOCKET)return s; BOOL yes=TRUE; u_long nb=1; setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<char*>(&yes),sizeof yes);
	sockaddr_in a4{}; a4.sin_family=AF_INET; a4.sin_port=htons(port); a4.sin_addr.s_addr=htonl(INADDR_LOOPBACK); sockaddr_in6 a6{}; a6.sin6_family=AF_INET6; a6.sin6_port=htons(port); a6.sin6_addr=in6addr_loopback;
	const bool v4=family==AF_INET; if(bind(s,v4?reinterpret_cast<sockaddr*>(&a4):reinterpret_cast<sockaddr*>(&a6),v4?int(sizeof a4):int(sizeof a6))||listen(s,4)||ioctlsocket(s,FIONBIO,&nb)){closesocket(s);return INVALID_SOCKET;} return s;
}
void Outputs::Enable(bool on,uint16_t port){
	if(on==(state_==State::Listening))return;
	if(on){
		WSADATA w; if(WSAStartup(MAKEWORD(2,2),&w)){state_=State::PortInUse;return;}
		const SOCKET v4=Listen(AF_INET,port); if(v4==INVALID_SOCKET){WSACleanup();state_=State::PortInUse;return;}
		listen_={v4}; if(const SOCKET v6=Listen(AF_INET6,port);v6!=INVALID_SOCKET)listen_.push_back(v6);     // programs that ask for "localhost" may try ::1 first
		last_=on_={}; left_={}; state_=State::Listening; th_=std::jthread([this](std::stop_token s){Run(s);}); return; }
	if(state_==State::PortInUse){state_=State::Off;return;}
	state_=State::Off; if(th_.joinable()){th_.request_stop();th_.join();} std::scoped_lock l(mx_);
	for(size_t p=0;p<3;p++)Set(p,false); Send("mame_stop = 1\r"); for(auto s:socks_){shutdown(s,SD_SEND);closesocket(s);} for(auto s:listen_)closesocket(s); socks_.clear(); listen_.clear(); clients_=0; WSACleanup();
}
void Outputs::Send(const std::string& s){ for(auto& c:socks_)if(c!=INVALID_SOCKET&&send(c,s.data(),int(s.size()),0)!=int(s.size())){closesocket(c);c=INVALID_SOCKET;} }   // a program that no longer reads loses its connection; the game never waits
void Outputs::Drop(){ std::erase(socks_,uintptr_t(INVALID_SOCKET)); clients_=int(socks_.size()); }
// Two names for the same thing: the one MAME uses for this game, and the one of DemulShooter that many setups expect.
void Outputs::Set(size_t p,bool on){ if(on_[p]==on)return; on_[p]=on; const std::string n=std::to_string(p+1),v=on?" = 1\r":" = 0\r"; Send("Player"+n+"_Gun_Recoil"+v+"P"+n+"_CtmRecoil"+v); }
void Outputs::Tick(const std::array<bool,3>& recoil){
	if(state_!=State::Listening)return; std::scoped_lock l(mx_); tick_=steady_clock::now();
	for(size_t p=0;p<3;p++){ if(recoil[p]&&!last_[p])left_[p]=pulse_; last_[p]=recoil[p]; Set(p,left_[p]>0); if(left_[p]>0)--left_[p]; }   // counted from the start of a shot, so a coil can never stay on
}
void Outputs::Run(std::stop_token st){
	while(!st.stop_requested()){
		std::vector<WSAPOLLFD> f; { std::scoped_lock l(mx_); Drop(); for(auto s:listen_)f.push_back({SOCKET(s),POLLRDNORM,0}); for(auto s:socks_)f.push_back({SOCKET(s),POLLRDNORM,0}); }
		const int n=WSAPoll(f.data(),ULONG(f.size()),20); std::scoped_lock l(mx_);
		if(steady_clock::now()-tick_>milliseconds(80))for(size_t p=0;p<3;p++){left_[p]=0;Set(p,false);}        // paused, menu or restart in the middle of a pulse
		if(n<=0)continue;
		for(size_t i=0;i<f.size();i++)if(f[i].revents){
			if(i<listen_.size()){ SOCKET c=accept(f[i].fd,nullptr,nullptr); if(c==INVALID_SOCKET)continue; if(socks_.size()>=8){closesocket(c);continue;} u_long nb=1; BOOL yes=TRUE; ioctlsocket(c,FIONBIO,&nb); setsockopt(c,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<char*>(&yes),sizeof yes);
				const std::string hi="mame_start = revx\r"; if(send(c,hi.data(),int(hi.size()),0)==int(hi.size())){socks_.push_back(c);clients_=int(socks_.size());}else closesocket(c); }
			else if(auto at=std::ranges::find(socks_,uintptr_t(f[i].fd));at!=socks_.end()){ char b[256]; const int r=recv(f[i].fd,b,sizeof b,0); if(r==0||(r<0&&WSAGetLastError()!=WSAEWOULDBLOCK)){closesocket(f[i].fd);*at=INVALID_SOCKET;} } } }
}
}
