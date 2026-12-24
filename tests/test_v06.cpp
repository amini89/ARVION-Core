#include "arvion/net/handshake.hpp"
#include "arvion/net/tcp.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
int main(){
 using namespace arvion::net;
 const auto v=parse_version_message(make_version_message());assert(v&&*v==kProtocolVersion);
 assert(!parse_version_message(Message{"version",{1}}));
 const auto n=parse_ping_message(make_ping_message(0x1020304050607080ULL));assert(n&&*n==0x1020304050607080ULL);
 assert(parse_pong_message(make_pong_message(*n))==n);
 auto listener=TcpListener::listen(0);assert(listener);
 const auto port=listener->local_port();assert(port!=0);
 bool server_ok=false;
 std::thread server([&]{auto peer=listener->accept();if(!peer)return;auto request=peer->receive();if(!request||request->command!="ping")return;auto nonce=parse_ping_message(*request);if(!nonce)return;server_ok=peer->send(make_pong_message(*nonce));});
 auto client=TcpSocket::connect("127.0.0.1",port);assert(client);
 assert(client->send(make_ping_message(987654321ULL)));
 auto response=client->receive();assert(response);auto echoed=parse_pong_message(*response);assert(echoed&&*echoed==987654321ULL);
 server.join();assert(server_ok);std::cout<<"ARVION v0.6 tests passed\n";
}
