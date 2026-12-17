#include "../RemotePanel/PumpLogic.h"
#include "../RemotePanel/DebugGate.h"
#include "../RemotePanel/OtaReply.h"
#include "../RemotePanel/VersionInfo.h"
#include <cassert>
#include <iostream>
#include <cstring>
using namespace proto;
unsigned n=0;
#define CHECK(x) do{++n;assert(x);}while(0)
Frame cmd(uint16_t s,uint8_t f){return {CMD,123,s,1000,250,f,0,0};}
int main(){
 CHECK(validCmd(cmd(1,WEB_COMMAND|WEB_RUN)));
 CHECK(validCmd(cmd(1,WEB_COMMAND|WEB_RUN|AIR)));
 CHECK(validCmd(cmd(1,WEB_COMMAND|WEB_RUN|MANUAL)));
 CHECK(!validCmd(cmd(1,WEB_RUN)));CHECK(!validCmd(cmd(1,WEB_COMMAND|WEB_RUN|FAST)));CHECK(!validCmd(cmd(1,WEB_COMMAND|WEB_RUN|AIR|MANUAL)));
 pump::Control c;uint16_t s=0;uint8_t base=WEB_COMMAND|WEB_RUN;
 CHECK(c.accept(cmd(++s,base|AIR),0));CHECK(!c.step(0,false,false,false).air); // no neutral handshake
 CHECK(c.accept(cmd(++s,base),50));CHECK(!c.step(50,false,false,false).air);
 CHECK(c.accept(cmd(++s,base|AIR),100));CHECK(c.step(100,false,false,false).air);
 for(uint32_t t=150;t<60100;t+=50){CHECK(c.accept(cmd(++s,base|AIR),t));CHECK(c.step(t,false,false,false).air);}
 CHECK(c.accept(cmd(++s,base|AIR),60100));CHECK(!c.step(60100,false,false,false).air); // independent AVR time limit
 CHECK(c.accept(cmd(++s,base),60150));CHECK(!c.step(60150,false,false,false).air);
 CHECK(c.accept(cmd(++s,base|MANUAL),60200));CHECK(c.step(60200,false,false,false).air);
 CHECK(!c.step(60201,true,false,false).air);CHECK(!c.step(60202,false,false,false).air); // CNC conflict latches cancellation
 CHECK(c.accept(cmd(++s,base),60250));CHECK(!c.step(60250,false,false,false).air);
 CHECK(c.accept(cmd(++s,base|MANUAL),60300));CHECK(c.step(60300,false,false,false).air);
 CHECK(!c.step(60650,false,false,false).air); // link timeout
 CHECK(c.accept(cmd(++s,0),60700));CHECK(!c.step(60700,true,true,true).air); // held inputs after re-connect cannot start
 CHECK(!c.step(60701,false,false,false).air);CHECK(c.step(60702,true,false,false).air); // fresh CNC demand allowed
 panel::DebugGate g;CHECK(!g.start(0,true,FAST,1,100,100,true));CHECK(g.start(0,true,AIR,1,100,100,true));g.tick(1499,true,1,0);CHECK(g.action==AIR);g.tick(1500,true,1,0);CHECK(!g.action); // browser loss
 CHECK(g.start(1000,true,MANUAL,2,100,100,true));g.tick(60999,true,2,60998);CHECK(g.action==MANUAL);g.tick(61000,true,2,60999);CHECK(!g.action);
 uint8_t v[SIZE];fwversion::encode(v);CHECK(v[4]==fwversion::MAJOR&&v[5]==fwversion::MINOR&&v[6]==fwversion::PATCH);CHECK(fwversion::decode(v)==((uint32_t(fwversion::MAJOR)<<16)|(uint32_t(fwversion::MINOR)<<8)|fwversion::PATCH)+1);v[5]^=1;CHECK(!fwversion::decode(v));Frame status{STATUS,123,1,1,1,0,0,0};encode(status,v);CHECK(!fwversion::decode(v));
 CHECK(ota::OK==1);CHECK(ota::LEGACY_REJECT==0);for(uint8_t i=0;i<=10;i++)CHECK(std::strlen(ota::message(i))>0);
 std::cout<<n<<" web-run, re-arm, timeout and OTA reply checks passed\n";
}
