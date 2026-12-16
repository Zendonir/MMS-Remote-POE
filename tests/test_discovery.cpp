#include <iostream>
#include <cassert>
#include "../Gateway/NetDiag.h"
using namespace netdiag;
static void input(IPAddress source,uint8_t type,uint32_t nonce,uint16_t port=PORT){uint8_t b[SIZE];encode(b,type,nonce);fakeudp::inbox.push_back({uint32_t(source),port,std::vector<uint8_t>(b,b+SIZE)});}
int main(){unsigned checks=0;
#define CHECK(x) do{++checks;assert(x);}while(0)
 Service panel;ETH.offer(IPAddress(10,20,30,51));IPAddress gw(10,20,30,60),other(10,20,30,61);
 panel.poll(true,false,100);CHECK(fakeudp::outbox.size()==1);CHECK(fakeudp::outbox.back().ip==uint32_t(IPAddress(10,20,30,255)));CHECK(!panel.live(100));
 uint32_t nonce=0;CHECK(decode(fakeudp::outbox.back().bytes.data(),SIZE,REQUEST,nonce));
 input(IPAddress(192,168,4,2),REPLY,nonce);input(gw,REPLY,nonce+1);panel.poll(true,false,110);CHECK(!panel.live(110));
 input(gw,REPLY,nonce);panel.poll(true,false,120);CHECK(panel.live(120));CHECK(panel.peerIP()==gw);
 panel.poll(true,false,600);CHECK(fakeudp::outbox.back().ip==uint32_t(gw));CHECK(decode(fakeudp::outbox.back().bytes.data(),SIZE,REQUEST,nonce));input(other,REPLY,nonce);panel.poll(true,false,610);CHECK(panel.peerIP()==gw);
 panel.poll(true,false,1920);CHECK(!panel.live(1920));CHECK(uint32_t(panel.peerIP())==0);CHECK(fakeudp::outbox.back().ip==uint32_t(IPAddress(10,20,30,255)));CHECK(decode(fakeudp::outbox.back().bytes.data(),SIZE,REQUEST,nonce));input(other,REPLY,nonce);panel.poll(true,false,1921);CHECK(panel.peerIP()==other);
 ETH.offer(IPAddress(192,168,77,11));panel.poll(true,false,1922);CHECK(!panel.live(1922));CHECK(fakeudp::outbox.back().ip==uint32_t(IPAddress(192,168,77,255)));panel.poll(false,false,1923);CHECK(uint32_t(panel.peerIP())==0);
 Service gateway;ETH.offer(IPAddress(192,168,77,10));IPAddress p1(192,168,77,11),p2(192,168,77,12);
 input(p1,REQUEST,42,42113);gateway.poll(true,true,10);CHECK(!gateway.live(10));input(p1,REQUEST,43);gateway.poll(true,true,11);CHECK(gateway.live(11));CHECK(gateway.peerIP()==p1);CHECK(fakeudp::outbox.back().ip==uint32_t(p1));CHECK(decode(fakeudp::outbox.back().bytes.data(),SIZE,REPLY,nonce)&&nonce==43);
 input(p2,REQUEST,44);gateway.poll(true,true,12);CHECK(gateway.peerIP()==p1);input(p2,REQUEST,45);gateway.poll(true,true,1811);CHECK(gateway.peerIP()==p2);gateway.poll(false,true,1812);CHECK(!gateway.live(1812));
 std::cout<<checks<<" discovery checks passed (mock sockets)\n";
}
