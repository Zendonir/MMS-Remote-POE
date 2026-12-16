#include "../Gateway/NetDiagProtocol.h"
#include <cassert>
#include <iostream>
using namespace netdiag;
int main(){unsigned checks=0;
#define CHECK(x) do{++checks;assert(x);}while(0)
 uint8_t b[SIZE];uint32_t n=0;encode(b,REQUEST,0xdeadbeef);
 CHECK(decode(b,SIZE,REQUEST,n)&&n==0xdeadbeef);
 CHECK(!decode(b,SIZE,REPLY,n));CHECK(!decode(b,SIZE-1,REQUEST,n));
 for(unsigned i=0;i<SIZE;++i){b[i]^=1;CHECK(!decode(b,SIZE,REQUEST,n));b[i]^=1;}
 encode(b,REPLY,0);CHECK(!decode(b,SIZE,REPLY,n));
 Stats st(1,2,3,4,5,0,20,1),decoded;encode(b,REPLY,42,st);CHECK(decode(b,SIZE,REPLY,n,&decoded)&&decoded.ap==1&&decoded.replies==2&&decoded.lastReadBytes==20);b[32]^=1;CHECK(!decode(b,SIZE,REPLY,n));encode(b,REPLY,42,st);b[4]=2;proto::wr16(b+33,proto::crc(b,33));CHECK(!decode(b,SIZE,REPLY,n));
 Heartbeat h;CHECK(!h.live(0));h.sent(123);CHECK(!h.accept(124,50));CHECK(!h.live(50));CHECK(h.accept(123,51));CHECK(h.live(51));CHECK(!h.accept(123,52));CHECK(h.live(1850));CHECK(!h.live(1851));
 h.sent(9);h.sent(10);CHECK(!h.accept(9,1900));CHECK(h.accept(10,1901));CHECK(h.live(1901));h.reset();CHECK(!h.live(1901));CHECK(!h.accept(10,1902));
 h.received(0xffffff00u);CHECK(h.live(0x20));CHECK(!h.live(0x700));h.reset();CHECK(!h.live(0));
 std::cout<<checks<<" network diagnostic checks passed\n";
}
