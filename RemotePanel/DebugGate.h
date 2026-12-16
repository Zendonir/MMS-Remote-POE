#pragma once
#include "Protocol.h"
#include "TestPolicy.h"
namespace panel {
struct DebugGate {
 uint8_t action=0;uint32_t id=0,started=0,duration=0;uint16_t flow=0,spit=0;
 void reset(){stop();} void stop(){action=0;id=0;}
 void tick(uint32_t now,bool permit,uint32_t keepId,uint32_t keepAt){if(!permit||(action&&(proto::elapsed(now,started,duration)||keepId!=id||proto::elapsed(now,keepAt,testpolicy::KEEP_MS))))stop();}
 bool start(uint32_t now,bool permit,uint8_t a,uint32_t token,uint16_t f,uint16_t s,bool run=false){if(!permit||action||!token||f>1000||s>1000||(a!=proto::AIR&&a!=proto::FAST&&a!=proto::MANUAL)||(run&&a==proto::FAST))return false;action=a;id=token;started=now;duration=testpolicy::limit(a,run);flow=f;spit=s;return true;}
};
}
