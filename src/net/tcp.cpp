#include "arvion/net/tcp.hpp"
#include <array>
#include <chrono>
#include <cstdint>
#include <utility>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <cerrno>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif
namespace arvion::net {
namespace {
#ifdef _WIN32
using NativeSocket=SOCKET;
constexpr NativeSocket kInvalidSocket=INVALID_SOCKET;
NativeSocket native(std::intptr_t v){return static_cast<NativeSocket>(v);}
std::intptr_t stored(NativeSocket v){return static_cast<std::intptr_t>(v);}
void close_native(NativeSocket s){if(s!=kInvalidSocket)closesocket(s);}
struct SocketRuntime{SocketRuntime(){WSADATA d{};ok=WSAStartup(MAKEWORD(2,2),&d)==0;}~SocketRuntime(){if(ok)WSACleanup();}bool ok{false};};
bool runtime_ready(){static SocketRuntime r;return r.ok;}
#else
using NativeSocket=int;
constexpr NativeSocket kInvalidSocket=-1;
NativeSocket native(std::intptr_t v){return static_cast<int>(v);}
std::intptr_t stored(NativeSocket v){return static_cast<std::intptr_t>(v);}
void close_native(NativeSocket s){if(s!=kInvalidSocket)::close(s);}
bool runtime_ready(){return true;}
#endif
bool send_all(NativeSocket s,const std::uint8_t* data,std::size_t size){
 std::size_t done=0;while(done<size){
#ifdef _WIN32
 int n=::send(s,reinterpret_cast<const char*>(data+done),static_cast<int>(size-done),0);
#else
 auto n=::send(s,data+done,size-done,MSG_NOSIGNAL);
#endif
 if(n<=0)return false;done+=static_cast<std::size_t>(n);}return true;
}
bool receive_exact(NativeSocket s,std::uint8_t* data,std::size_t size){
 std::size_t done=0;while(done<size){
#ifdef _WIN32
 int n=::recv(s,reinterpret_cast<char*>(data+done),static_cast<int>(size-done),0);
#else
 auto n=::recv(s,data+done,size-done,0);
#endif
 if(n<=0)return false;done+=static_cast<std::size_t>(n);}return true;
}
std::uint32_t payload_length(const std::array<std::uint8_t,kHeaderSize>& h){
 return static_cast<std::uint32_t>(h[16])|(static_cast<std::uint32_t>(h[17])<<8U)|
 (static_cast<std::uint32_t>(h[18])<<16U)|(static_cast<std::uint32_t>(h[19])<<24U);
}
void set_options(NativeSocket s){const int yes=1;
#ifdef _WIN32
 setsockopt(s,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<const char*>(&yes),sizeof(yes));
#else
 setsockopt(s,IPPROTO_TCP,TCP_NODELAY,&yes,sizeof(yes));
#endif
}
}
TcpSocket::TcpSocket(std::intptr_t h)noexcept:handle_(h){}
TcpSocket::~TcpSocket(){close();}
TcpSocket::TcpSocket(TcpSocket&& o)noexcept:handle_(std::exchange(o.handle_,-1)){}
TcpSocket& TcpSocket::operator=(TcpSocket&& o)noexcept{if(this!=&o){close();handle_=std::exchange(o.handle_,-1);}return *this;}
std::optional<TcpSocket> TcpSocket::connect(const std::string& host,std::uint16_t port){
 if(!runtime_ready()||host.empty())return std::nullopt;
 addrinfo hints{};hints.ai_family=AF_UNSPEC;hints.ai_socktype=SOCK_STREAM;hints.ai_protocol=IPPROTO_TCP;
 addrinfo* list=nullptr;const auto service=std::to_string(port);
 if(getaddrinfo(host.c_str(),service.c_str(),&hints,&list)!=0)return std::nullopt;
 NativeSocket result=kInvalidSocket;
 for(auto* a=list;a;a=a->ai_next){auto s=::socket(a->ai_family,a->ai_socktype,a->ai_protocol);if(s==kInvalidSocket)continue;
 if(::connect(s,a->ai_addr,static_cast<int>(a->ai_addrlen))==0){result=s;break;}close_native(s);}
 freeaddrinfo(list);if(result==kInvalidSocket)return std::nullopt;set_options(result);return TcpSocket(stored(result));
}
bool TcpSocket::send(const Message& m){if(!is_open())return false;const auto frame=encode_message(m);return frame&&send_all(native(handle_),frame->data(),frame->size());}
std::optional<Message> TcpSocket::receive(){
 if(!is_open())return std::nullopt;std::array<std::uint8_t,kHeaderSize> h{};
 if(!receive_exact(native(handle_),h.data(),h.size()))return std::nullopt;
 const auto len=payload_length(h);if(len>kMaxPayloadBytes)return std::nullopt;
 std::vector<std::uint8_t> frame(h.begin(),h.end());frame.resize(kHeaderSize+len);
 if(len&&!receive_exact(native(handle_),frame.data()+kHeaderSize,len))return std::nullopt;
 return decode_message(frame);
}
bool TcpSocket::set_io_timeout(std::chrono::milliseconds timeout) noexcept {
 if (!is_open() || timeout.count() < 1 || timeout > std::chrono::hours(24)) return false;
 const auto ms = static_cast<std::uint64_t>(timeout.count());
#ifdef _WIN32
 const DWORD value = static_cast<DWORD>(ms);
 const char* data = reinterpret_cast<const char*>(&value);
 const int length = sizeof(value);
 return setsockopt(native(handle_), SOL_SOCKET, SO_RCVTIMEO, data, length) == 0 &&
        setsockopt(native(handle_), SOL_SOCKET, SO_SNDTIMEO, data, length) == 0;
#else
 timeval value{};
 value.tv_sec = static_cast<time_t>(ms / 1000U);
 value.tv_usec = static_cast<suseconds_t>((ms % 1000U) * 1000U);
 return setsockopt(native(handle_), SOL_SOCKET, SO_RCVTIMEO, &value, sizeof(value)) == 0 &&
        setsockopt(native(handle_), SOL_SOCKET, SO_SNDTIMEO, &value, sizeof(value)) == 0;
#endif
}
bool TcpSocket::is_open()const noexcept{return handle_!=-1;}
void TcpSocket::close()noexcept{if(is_open()){close_native(native(handle_));handle_=-1;}}
TcpListener::TcpListener(std::intptr_t h,std::uint16_t p)noexcept:handle_(h),port_(p){}
TcpListener::~TcpListener(){close();}
TcpListener::TcpListener(TcpListener&& o)noexcept:handle_(std::exchange(o.handle_,-1)),port_(std::exchange(o.port_,0)){}
TcpListener& TcpListener::operator=(TcpListener&& o)noexcept{if(this!=&o){close();handle_=std::exchange(o.handle_,-1);port_=std::exchange(o.port_,0);}return *this;}
std::optional<TcpListener> TcpListener::listen(std::uint16_t port,const std::string& address){
 if(!runtime_ready()||address.empty())return std::nullopt;
 addrinfo hints{};hints.ai_family=AF_UNSPEC;hints.ai_socktype=SOCK_STREAM;hints.ai_protocol=IPPROTO_TCP;hints.ai_flags=AI_PASSIVE;
 addrinfo* list=nullptr;const auto service=std::to_string(port);
 if(getaddrinfo(address.c_str(),service.c_str(),&hints,&list)!=0)return std::nullopt;
 NativeSocket result=kInvalidSocket;
 for(auto* a=list;a;a=a->ai_next){auto s=::socket(a->ai_family,a->ai_socktype,a->ai_protocol);if(s==kInvalidSocket)continue;
 const int yes=1;
#ifdef _WIN32
 setsockopt(s,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&yes),sizeof(yes));
#else
 setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
#endif
 if(::bind(s,a->ai_addr,static_cast<int>(a->ai_addrlen))==0&&::listen(s,16)==0){result=s;break;}close_native(s);}
 freeaddrinfo(list);if(result==kInvalidSocket)return std::nullopt;
 sockaddr_storage local{};
#ifdef _WIN32
 int len=sizeof(local);
#else
 socklen_t len=sizeof(local);
#endif
 if(getsockname(result,reinterpret_cast<sockaddr*>(&local),&len)!=0){close_native(result);return std::nullopt;}
 const auto selected=local.ss_family==AF_INET?ntohs(reinterpret_cast<sockaddr_in*>(&local)->sin_port):ntohs(reinterpret_cast<sockaddr_in6*>(&local)->sin6_port);
 return TcpListener(stored(result),selected);
}
std::optional<TcpSocket> TcpListener::accept(){if(handle_==-1)return std::nullopt;auto s=::accept(native(handle_),nullptr,nullptr);if(s==kInvalidSocket)return std::nullopt;set_options(s);return TcpSocket(stored(s));}
std::uint16_t TcpListener::local_port()const noexcept{return port_;}
void TcpListener::close()noexcept{if(handle_!=-1){close_native(native(handle_));handle_=-1;port_=0;}}
} // namespace arvion::net
