#include "../PumpController/PumpLogic.h"
#include "../RemotePanel/DebugGate.h"
#include "../Gateway/NetDiagProtocol.h"
#include <cassert>
#include <iostream>
using namespace proto;
unsigned n=0;
#define CHECK(x) do{++n;assert(x);}while(0)
Frame cmd(uint16_t s,uint8_t flags,uint32_t session=123){return {CMD,session,s,1000,250,flags,0,0};}
int main(){
 CHECK(validCmd(cmd(1,WEB_COMMAND)));CHECK(validCmd(cmd(1,WEB_COMMAND|AIR)));CHECK(validCmd(cmd(1,WEB_COMMAND|MANUAL)));CHECK(validCmd(cmd(1,WEB_COMMAND|FAST)));CHECK(!validCmd(cmd(1,WEB_COMMAND|FAST|AIR)));CHECK(!validCmd(cmd(1,16)));
 pump::Control c;CHECK(c.accept(cmd(1,WEB_COMMAND|FAST),0));CHECK(!c.step(0,false,false,false).hz);CHECK(c.accept(cmd(2,WEB_COMMAND),50));auto r=c.step(50,false,false,false);CHECK(!r.hz&&!r.air&&!c.autoReady&&c.manualReady);
 CHECK(c.accept(cmd(3,WEB_COMMAND|AIR),100));r=c.step(100,false,false,false);CHECK(r.air&&!r.hz);r=c.step(101,true,false,false);CHECK(!r.air&&!r.hz&&!c.manualReady);r=c.step(102,false,false,false);CHECK(!r.air&&!r.hz);
 CHECK(c.accept(cmd(4,WEB_COMMAND),150));c.step(150,false,false,false);CHECK(c.accept(cmd(5,WEB_COMMAND|MANUAL),200));r=c.step(200,false,false,false);CHECK(r.state==PREAIR);r=c.step(230,false,false,false);CHECK(r.state==SPIT&&r.hz==6250);r=c.step(231,false,true,false);CHECK(!r.hz&&!r.air);r=c.step(232,false,false,false);CHECK(!r.hz);
 CHECK(c.accept(cmd(6,WEB_COMMAND),250));c.step(250,false,false,false);CHECK(c.accept(cmd(7,WEB_COMMAND|FAST),300));CHECK(c.step(300,false,false,false).hz==6250);uint16_t seq=7;for(uint32_t t=350;t<2300;t+=50){CHECK(c.accept(cmd(++seq,WEB_COMMAND|FAST),t));CHECK(c.step(t,false,false,false).hz==6250);}CHECK(c.accept(cmd(++seq,WEB_COMMAND|FAST),2300));CHECK(!c.step(2300,false,false,false).hz);CHECK(c.accept(cmd(++seq,WEB_COMMAND|FAST),2350));CHECK(!c.step(2350,false,false,false).hz);
 CHECK(c.accept(cmd(++seq,WEB_COMMAND),2400));c.step(2400,false,false,false);CHECK(c.accept(cmd(++seq,WEB_COMMAND|FAST),2450));CHECK(c.step(2450,false,false,false).hz==6250);CHECK(!c.step(2800,false,false,false).hz);
 CHECK(c.accept(cmd(++seq,0),2900));r=c.step(2900,true,false,false);CHECK(!r.hz&&!c.autoReady);c.step(2901,false,false,false);CHECK(c.autoReady);CHECK(c.step(2902,true,false,false).state==PREAIR);
 pump::Control airControl;CHECK(airControl.accept(cmd(1,WEB_COMMAND),0));airControl.step(0,false,false,false);CHECK(airControl.accept(cmd(2,WEB_COMMAND|AIR),50));CHECK(airControl.step(50,false,false,false).air);CHECK(airControl.accept(cmd(3,WEB_COMMAND|FAST),100));CHECK(!airControl.step(100,false,false,false).hz);CHECK(airControl.accept(cmd(4,WEB_COMMAND|AIR),150));CHECK(!airControl.step(150,false,false,false).air);CHECK(airControl.accept(cmd(5,WEB_COMMAND),200));airControl.step(200,false,false,false);CHECK(airControl.accept(cmd(6,WEB_COMMAND|AIR),250));CHECK(airControl.step(250,false,false,false).air);uint16_t as=6;for(uint32_t t=300;t<3250;t+=50){CHECK(airControl.accept(cmd(++as,WEB_COMMAND|AIR),t));CHECK(airControl.step(t,false,false,false).air);}CHECK(airControl.accept(cmd(++as,WEB_COMMAND|AIR),3250));CHECK(!airControl.step(3250,false,false,false).air);
 panel::DebugGate g;CHECK(!g.start(0,false,AIR,1,500,0));CHECK(!g.start(0,true,0,1,500,0));CHECK(!g.start(0,true,AIR,0,500,0));CHECK(!g.start(0,true,AIR,1,1001,0));CHECK(g.start(20,true,AIR,1,500,0));CHECK(!g.start(21,true,FAST,2,500,0));g.tick(21,true,1,20);CHECK(g.action==AIR);g.tick(1520,true,1,20);CHECK(!g.action);CHECK(g.start(1540,true,FAST,2,500,0));g.tick(1550,false,2,1540);CHECK(!g.action);CHECK(g.start(1560,true,MANUAL,3,500,250));g.tick(1570,true,4,1560);CHECK(!g.action);CHECK(g.start(1710,true,FAST,5,500,0));g.tick(3710,true,5,3709);CHECK(!g.action);CHECK(g.start(3810,true,MANUAL,6,500,250));g.tick(3820,false,6,3810);CHECK(!g.action);CHECK(g.start(0xffffff00u,true,AIR,7,500,0));g.tick(0x20,true,7,0x10);CHECK(g.action==AIR);g.stop();CHECK(!g.action);
 uint8_t bytes[netdiag::SIZE];netdiag::Stats a(100,99,3,1,2,2,20),b;uint32_t nonce=0;netdiag::encode(bytes,netdiag::REPLY,123,a);CHECK(netdiag::decode(bytes,sizeof bytes,netdiag::REPLY,nonce,&b)&&nonce==123);CHECK(b.writes==100&&b.replies==99&&b.errors==3&&b.timeouts==1&&b.invalid==2&&b.lastWriteCode==2&&b.lastReadBytes==20);
 std::cout<<n<<" web command / debug checks passed\n";
}
