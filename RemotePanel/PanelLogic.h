#pragma once
#include <stdint.h>
#include "Protocol.h"
namespace panel {
// Maintained coolant switch. Reset on every lost/new session; require OFF before rearming.
struct ManualLatch {
 bool active=false, ready=false, previous=false;
 uint32_t started=0;
 void reset(){active=false;ready=false;previous=false;started=0;}
 void update(uint32_t now,bool permitted,bool rawPressed,bool debouncedPressed,bool allReleased,uint32_t maxMs){
  if(!permitted){reset();return;}
  if(!ready){if(allReleased&&!rawPressed){ready=true;previous=false;}return;}
  if(!rawPressed){active=false;previous=false;return;}
  if(debouncedPressed&&!previous){active=true;started=now;previous=true;}
  if(active&&maxMs&&proto::elapsed(now,started,maxMs))active=false;
 }
};
inline bool validRange(int lo,int hi){return lo>=0&&hi<=4095&&hi-lo>=100;}
inline uint16_t scale(int a,int lo,int hi,bool reverse){if(!validRange(lo,hi))return 0;if(a<lo)a=lo;if(a>hi)a=hi;uint16_t p=uint32_t(a-lo)*1000u/(hi-lo);return reverse?1000-p:p;}
}
