#pragma once
#include "Protocol.h"
#include "TestPolicy.h"
#include <math.h>
namespace pump {
// Reconstructed nominal flow; position 0..1000 = increasing flow or spit duration.
inline uint16_t flow10(uint16_t pos){if(pos>=1000)return 2500;float q=expf(5.521461f*pos/1000.f);uint16_t v=(q<10.f)?uint16_t(q*10.f):uint16_t(q)*10u;return v<11?0:(v>2500?2500:v);}
inline uint16_t spitMs(uint16_t pos){uint16_t t=pos*8u;return t>1000?t:0;}
inline uint16_t flowHz(uint16_t q10){return uint16_t((uint32_t(q10)*16+5)/10);}
constexpr uint16_t FAST_HZ=6250, PRE_MS=30;
struct Result {uint8_t state; bool air, liquid; uint16_t hz,remaining;};
struct Control {
 bool have=false, manualReady=false, autoReady=false, prevDemand=false, spitDone=false;
 uint32_t session=0, last=0, started=0;uint16_t seq=0, duration=0, selectedFlow=0;uint8_t flags=0, phase=proto::IDLE;
 void disarm(){manualReady=false;autoReady=false;phase=proto::FAULT;spitDone=false;prevDemand=false;testStarted=false;testExpired=false;testAction=0;}
 bool live(uint32_t now) const {return have&&!proto::elapsed(now,last,proto::TIMEOUT);}
 bool accept(const proto::Frame& f,uint32_t now){if(!proto::validCmd(f))return false;if(!live(now))disarm();if(have&&f.session==session&&!proto::newer(f.seq,seq))return false;if(!have||f.session!=session||((flags^f.flags)&(proto::WEB_COMMAND|proto::WEB_RUN)))disarm();have=true;session=f.session;seq=f.seq;last=now;selectedFlow=flow10(f.v1);duration=spitMs(f.v2);flags=f.flags;return true;}
 Result step(uint32_t now,bool coolant,bool localFast,bool localAir){
  Result o{proto::IDLE,false,false,0,0};
  if(!live(now)){disarm();prevDemand=false;o.state=proto::FAULT;return o;}
  const bool webActive=flags&proto::WEB_COMMAND;
  if(webActive){
   autoReady=false;
   if(coolant||localFast||localAir){disarm();o.state=proto::FAULT;return o;}
   if(!(flags&7)){manualReady=true;testStarted=false;testExpired=false;testAction=0;}
   else if(!testStarted){testStarted=true;testAt=now;testAction=flags&7;}
   else if(testAction!=(flags&7))testExpired=true;
   const uint32_t limit=testpolicy::limit(testAction,(flags&proto::WEB_RUN)!=0);
   if(testStarted&&proto::elapsed(now,testAt,limit))testExpired=true;
   if(testExpired){manualReady=false;o.state=proto::FAULT;return o;}
  }else{
   if(!(flags&7)&&!localFast&&!localAir)manualReady=true;
   if(!coolant)autoReady=true;
  }
  const bool autoOn=autoReady&&coolant;
  const bool manualOn=manualReady&&(flags&proto::MANUAL);
  const bool demand=autoOn||manualOn;
  const bool fast=manualReady&&((!webActive&&localFast)||(flags&proto::FAST));
  const bool air=manualReady&&((!webActive&&localAir)||(flags&proto::AIR));
  if(!demand||!prevDemand){spitDone=false;phase=proto::IDLE;}
  prevDemand=demand;
  if(fast){if(demand)spitDone=true;phase=proto::FAST_PUMP;o={proto::FAST_PUMP,demand||air,true,FAST_HZ,0};return o;}
  if(demand){o.air=true;
   if(!selectedFlow){phase=proto::IDLE;spitDone=true;o.state=proto::AIR_ONLY;return o;}
   if(!spitDone&&duration&&phase!=proto::PREAIR&&phase!=proto::SPIT){phase=proto::PREAIR;started=now;}
   if(phase==proto::PREAIR){if(!proto::elapsed(now,started,PRE_MS)){o.state=phase;return o;}phase=proto::SPIT;started=now;activeDuration=duration;}
   if(phase==proto::SPIT){if(!proto::elapsed(now,started,activeDuration)){o={phase,true,true,FAST_HZ,uint16_t(activeDuration-uint32_t(now-started))};return o;}spitDone=true;}
   phase=proto::NORMAL;spitDone=true;return {phase,true,true,flowHz(selectedFlow),0};
  }
  phase=air?proto::AIR_ONLY:proto::IDLE;o.state=phase;o.air=air;return o;
 }
 // D6 and D7 are independent normal coolant demands; neither is a FAST override.
 Result stepCnc(uint32_t now,bool coolant1,bool coolant2,bool localAir){return step(now,coolant1||coolant2,false,localAir);}
 uint16_t activeDuration=0;
 bool testStarted=false,testExpired=false;uint8_t testAction=0;uint32_t testAt=0;
};
}
