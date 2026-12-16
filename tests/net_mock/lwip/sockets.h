#pragma once
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <deque>
#include <vector>
namespace fakeudp {
struct Packet {uint32_t ip;uint16_t port;std::vector<uint8_t> bytes;};
static std::deque<Packet> inbox;
static std::vector<Packet> outbox;
static unsigned closes=0,opens=0;
inline int sock(int,int,int){return ++opens;}
inline int opt(int,int,int,const void*,socklen_t){return 0;}
inline int bindSock(int,const sockaddr*,socklen_t){return 0;}
inline int closeSock(int){++closes;return 0;}
inline int sendSock(int,const void* b,size_t n,int,const sockaddr* sa,socklen_t){auto a=reinterpret_cast<const sockaddr_in*>(sa);auto p=static_cast<const uint8_t*>(b);outbox.push_back({a->sin_addr.s_addr,ntohs(a->sin_port),std::vector<uint8_t>(p,p+n)});return int(n);}
inline int recvSock(int,void* b,size_t n,int,sockaddr* sa,socklen_t*){if(inbox.empty())return -1;auto p=inbox.front();inbox.pop_front();auto a=reinterpret_cast<sockaddr_in*>(sa);a->sin_family=AF_INET;a->sin_port=htons(p.port);a->sin_addr.s_addr=p.ip;size_t k=n<p.bytes.size()?n:p.bytes.size();std::memcpy(b,p.bytes.data(),k);return int(k);}
}
#define socket fakeudp::sock
#define setsockopt fakeudp::opt
#define bind fakeudp::bindSock
#define close fakeudp::closeSock
#define sendto fakeudp::sendSock
#define recvfrom fakeudp::recvSock
