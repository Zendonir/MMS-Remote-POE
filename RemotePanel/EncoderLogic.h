#pragma once
#include <stdint.h>
namespace panel {
// Full Gray cycle, invalid jumps discarded, bounce reversals cancel.
struct Encoder { uint8_t prev=0; int8_t accum=0;
 void begin(uint8_t ab){prev=ab&3;accum=0;}
 int8_t sample(uint8_t ab,uint8_t edges=4){if(edges!=2&&edges!=4)edges=4;static const int8_t lut[16]={0,1,-1,0,-1,0,0,1,1,0,0,-1,0,-1,1,0};ab&=3;uint8_t old=prev;prev=ab;if((old^ab)==3){accum=0;return 0;}accum+=lut[(old<<2)|ab];if(accum>=edges){accum=0;return 1;}if(accum<=-int8_t(edges)){accum=0;return -1;}return 0;}
};
// A capture is owned by one sampler; the caller serializes ISR/task access.
struct Capture {
 Encoder decoder;uint32_t edges=0,a=0,b=0,invalid=0,steps=0;int32_t pending=0;
 void begin(uint8_t ab){decoder.begin(ab);edges=a=b=invalid=steps=0;pending=0;}
 void sample(uint8_t ab,uint8_t perStep){
  ab&=3;uint8_t changed=decoder.prev^ab;if(!changed)return;
  ++edges;if(changed&2)++a;if(changed&1)++b;if(changed==3)++invalid;
  int8_t d=decoder.sample(ab,perStep);if(d){++steps;if((d>0&&pending<100000)||(d<0&&pending>-100000))pending+=d;}
 }
 int32_t drain(){int32_t d=pending;pending=0;return d;}
};
inline uint16_t adjust(uint16_t v,int32_t delta,uint16_t step,bool reverse){int64_t n=int64_t(v)+(reverse?-int64_t(delta):int64_t(delta))*step;return n<0?0:n>1000?1000:uint16_t(n);}
// Skip the zero-output dead zone when turning upwards from OFF.
inline uint16_t adjustUseful(uint16_t v,int32_t delta,uint16_t step,bool reverse,uint16_t firstActive){
 if(!delta)return v;
 int64_t d=reverse?-int64_t(delta):int64_t(delta);
 if(d>0&&v<firstActive){int64_t n=int64_t(firstActive)+(d-1)*step;return n>1000?1000:uint16_t(n);}
 uint16_t n=adjust(v,delta,step,reverse);return d<0&&n<firstActive?0:n;
}
}
