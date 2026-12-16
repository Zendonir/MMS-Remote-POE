#pragma once
#include <stdint.h>
#include <stddef.h>
namespace proto {
constexpr uint8_t VERSION=3, SIZE=20, ADDR=0x28;
constexpr uint16_t PORT=42111;
constexpr uint32_t PERIOD=50, TIMEOUT=350;
enum Type:uint8_t { CMD=1, STATUS=2 };
enum Flag:uint8_t { FAST=1, AIR=2, MANUAL=4, WEB_COMMAND=8, WEB_RUN=16 };
enum State:uint8_t { IDLE, AIR_ONLY, PREAIR, SPIT, NORMAL, FAST_PUMP, FAULT };
enum StatusFlag:uint8_t { LINK=1, ARMED=2, COOLANT=4, AIR_OUT=8, LIQ_OUT=16, OUTPUTS_ENABLED=32, MANUAL_READY=64, MANUAL_ACTIVE=128 };
constexpr uint16_t AUX_HZ=0x1fff,AUX_LOCAL_FAST=0x2000,AUX_LOCAL_AIR=0x4000,AUX_WEB_COMMAND=0x8000;
// Wire format: magic(2), version, type, session(4), seq(2), value1(2), value2(2), flags, state, aux(2), crc(2).
struct Frame { uint8_t type; uint32_t session; uint16_t seq,v1,v2; uint8_t flags,state; uint16_t aux; };
inline uint16_t crc(const uint8_t* p, size_t n) { uint16_t c=0xffff; while(n--){ c^=*p++; for(uint8_t i=0;i<8;i++) c=(c&1)?(c>>1)^0xa001:c>>1; } return c; }
inline uint16_t rd16(const uint8_t*p){return uint16_t(p[0]) | (uint16_t(p[1])<<8);}
inline uint32_t rd32(const uint8_t*p){return uint32_t(rd16(p)) | (uint32_t(rd16(p+2))<<16);}
inline void wr16(uint8_t*p,uint16_t v){p[0]=uint8_t(v);p[1]=uint8_t(v>>8);}
inline void wr32(uint8_t*p,uint32_t v){wr16(p,uint16_t(v));wr16(p+2,uint16_t(v>>16));}
inline void encode(const Frame& f,uint8_t* p){p[0]=0x50;p[1]=0x42;p[2]=VERSION;p[3]=f.type;wr32(p+4,f.session);wr16(p+8,f.seq);wr16(p+10,f.v1);wr16(p+12,f.v2);p[14]=f.flags;p[15]=f.state;wr16(p+16,f.aux);wr16(p+18,crc(p,18));}
inline bool decode(const uint8_t*p, Frame& f){if(p[0]!=0x50||p[1]!=0x42||p[2]!=VERSION||rd16(p+18)!=crc(p,18))return false;f.type=p[3];f.session=rd32(p+4);f.seq=rd16(p+8);f.v1=rd16(p+10);f.v2=rd16(p+12);f.flags=p[14];f.state=p[15];f.aux=rd16(p+16);return (f.type==CMD||f.type==STATUS)&&f.session!=0;}
inline bool validCmd(const Frame&f){return f.type==CMD&&f.session&&f.v1<=1000&&f.v2<=1000&&!(f.flags&~31)&&(!(f.flags&WEB_COMMAND)||((f.flags&7)==0||(f.flags&7)==FAST||(f.flags&7)==AIR||(f.flags&7)==MANUAL))&&(!(f.flags&WEB_RUN)||((f.flags&WEB_COMMAND)&&!(f.flags&FAST)))&&f.state==0&&f.aux==0;}
inline bool newer(uint16_t a,uint16_t b){uint16_t d=a-b;return d!=0&&d<0x8000;}
inline bool elapsed(uint32_t now,uint32_t then,uint32_t ms){return uint32_t(now-then)>=ms;}
}
