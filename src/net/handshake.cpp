#include "arvion/net/handshake.hpp"
namespace arvion::net { namespace {
void put32(std::vector<std::uint8_t>& p,std::uint32_t v){for(unsigned s=0;s<32;s+=8)p.push_back(static_cast<std::uint8_t>((v>>s)&255U));}
void put64(std::vector<std::uint8_t>& p,std::uint64_t v){for(unsigned s=0;s<64;s+=8)p.push_back(static_cast<std::uint8_t>((v>>s)&255U));}
std::uint32_t get32(const std::vector<std::uint8_t>& p){return static_cast<std::uint32_t>(p[0])|(static_cast<std::uint32_t>(p[1])<<8U)|(static_cast<std::uint32_t>(p[2])<<16U)|(static_cast<std::uint32_t>(p[3])<<24U);}
std::uint64_t get64(const std::vector<std::uint8_t>& p){std::uint64_t v=0;for(unsigned i=0;i<8;++i)v|=static_cast<std::uint64_t>(p[i])<<(8U*i);return v;}
}
Message make_version_message(std::uint32_t v){Message m{"version",{}};put32(m.payload,v);return m;}
std::optional<std::uint32_t> parse_version_message(const Message& m){if(m.command!="version"||m.payload.size()!=4)return std::nullopt;return get32(m.payload);}
Message make_ping_message(std::uint64_t n){Message m{"ping",{}};put64(m.payload,n);return m;}
std::optional<std::uint64_t> parse_ping_message(const Message& m){if(m.command!="ping"||m.payload.size()!=8)return std::nullopt;return get64(m.payload);}
Message make_pong_message(std::uint64_t n){Message m{"pong",{}};put64(m.payload,n);return m;}
std::optional<std::uint64_t> parse_pong_message(const Message& m){if(m.command!="pong"||m.payload.size()!=8)return std::nullopt;return get64(m.payload);}
} // namespace arvion::net
