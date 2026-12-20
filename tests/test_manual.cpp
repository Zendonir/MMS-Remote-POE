#include "../PumpController/PumpLogic.h"
#include "../RemotePanel/PanelLogic.h"
#include <cassert>
#include <iostream>
using namespace proto;
unsigned n=0;
#define CHECK(x) do{++n;assert(x);}while(0)
Frame cmd(uint16_t s,uint8_t flags=0,uint16_t spit=0,uint32_t session=123){return {CMD,session,s,1000,spit,flags,0,0};}
int main(){
 CHECK(validCmd(cmd(1,MANUAL)));CHECK(validCmd(cmd(1,FAST|AIR|MANUAL)));CHECK(!validCmd(cmd(1,16)));
 uint8_t bytes[SIZE];Frame f{};encode(cmd(1,MANUAL),bytes);CHECK(decode(bytes,f)&&f.flags==MANUAL);bytes[2]=1;wr16(bytes+18,crc(bytes,18));CHECK(!decode(bytes,f));
 pump::Control c;CHECK(c.accept(cmd(1,MANUAL),0));CHECK(!c.step(0,false,false,false).hz);CHECK(!c.manualReady);
 CHECK(c.accept(cmd(2),50));c.step(50,false,false,false);CHECK(c.manualReady);
 CHECK(c.accept(cmd(3,MANUAL,250),100));CHECK(c.step(100,false,false,false).state==PREAIR);CHECK(c.step(130,false,false,false).state==SPIT);
 CHECK(c.accept(cmd(4,MANUAL,250),150));CHECK(c.step(150,true,false,false).state==SPIT); // auto arrives, no restart
 CHECK(c.accept(cmd(5,0,250),200));CHECK(c.step(200,true,false,false).state==SPIT); // manual off cannot cancel auto
 CHECK(c.step(201,false,false,false).state==IDLE); // both off
 CHECK(c.accept(cmd(6,MANUAL),250));CHECK(c.step(250,false,false,false).state==NORMAL);
 CHECK(c.accept(cmd(7,MANUAL|FAST),300));CHECK(c.step(300,false,false,false).hz==6250);
 CHECK(c.accept(cmd(8,MANUAL),350));CHECK(c.step(350,false,false,false).state==NORMAL);
 CHECK(c.step(700,false,false,false).state==FAULT);CHECK(!c.manualReady);
 CHECK(c.accept(cmd(1,MANUAL,0,456),701));CHECK(!c.step(701,false,false,false).hz); // held after reconnect
 CHECK(c.accept(cmd(2,0,0,456),750));c.step(750,false,false,false);CHECK(c.manualReady);
 CHECK(c.accept(cmd(3,MANUAL,0,456),800));CHECK(c.step(800,false,false,false).state==NORMAL);
 panel::ManualLatch m;m.update(0,false,true,true,false,60000);CHECK(!m.active);m.update(50,true,true,true,false,60000);CHECK(!m.active&&!m.ready);m.update(100,true,false,false,true,60000);CHECK(m.ready&&!m.active);m.update(120,true,true,false,false,60000);CHECK(!m.active);m.update(150,true,true,true,false,60000);CHECK(m.active);m.update(200,true,true,true,false,60000);CHECK(m.active);m.update(250,true,false,false,true,60000);CHECK(!m.active);m.update(300,true,true,true,false,60000);CHECK(m.active);m.update(350,true,false,false,true,60000);m.update(400,true,true,true,false,60000);CHECK(m.active);m.update(60400,true,true,true,false,60000);CHECK(!m.active);m.update(60450,true,true,true,false,60000);CHECK(!m.active);m.update(60500,false,false,false,true,0);CHECK(!m.ready&&!m.active);
 // Both CNC inputs start normal flow and either maintains demand until both OFF.
 pump::Control cnc;CHECK(cnc.accept(cmd(1),0));CHECK(cnc.stepCnc(0,false,false,false).state==IDLE);CHECK(cnc.stepCnc(10,false,true,false).state==NORMAL);CHECK(cnc.stepCnc(20,true,true,false).hz==pump::flowHz(2500));CHECK(cnc.stepCnc(30,true,false,false).state==NORMAL);CHECK(cnc.stepCnc(40,false,false,false).state==IDLE);CHECK(cnc.accept(cmd(2,FAST),50));CHECK(cnc.stepCnc(50,false,false,false).state==FAST_PUMP);
 pump::Control held;CHECK(held.accept(cmd(1),0));CHECK(!held.stepCnc(0,false,true,false).hz);held.stepCnc(10,false,false,false);CHECK(held.stepCnc(20,false,true,false).state==NORMAL);
 CHECK(panel::validRange(0,4095));CHECK(!panel::validRange(4095,4095));CHECK(!panel::validRange(0,99));CHECK(panel::scale(0,100,4000,false)==0);CHECK(panel::scale(4095,100,4000,false)==1000);CHECK(panel::scale(2050,100,4000,true)==500);CHECK(panel::scale(4095,100,4000,true)==0);CHECK(panel::scale(50,4095,4095,false)==0);
 // full combination matrix with manual/automatic transitions; never output without a demand.
 for(unsigned autoBit=0;autoBit<2;autoBit++)for(unsigned flags=0;flags<8;flags++){pump::Control p;CHECK(p.accept(cmd(1),0));p.step(0,false,false,false);CHECK(p.accept(cmd(2,flags),50));auto r=p.step(50,autoBit,false,false);CHECK(bool(r.hz)==bool(autoBit||(flags&(MANUAL|FAST))));CHECK(r.air==bool(autoBit||(flags&(MANUAL|AIR))));CHECK(r.liquid==bool(r.hz));auto off=p.step(400,autoBit,false,false);CHECK(!off.hz&&!off.air&&!off.liquid);}
 std::cout<<n<<" manual / panel checks passed\n";
}
